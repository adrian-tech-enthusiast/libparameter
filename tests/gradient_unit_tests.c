/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file gradient_unit_tests.c
 * @brief The tests of the length of a gradient, and of its limit.
 */

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <num_bits.h>
#include <test.h>
#include "../include/parameter.h"
#include "gradient_unit_tests.h"
#include "test_model.h"

/**
 * What a length holds before each call.
 */
#define UNTOUCHED_LENGTH (-7.0)

/**
 * The sizes of the gradients that are drawn: up to six blocks with up to ten numbers.
 */
#define LARGEST_BLOCK_COUNT 6
#define LARGEST_BLOCK_SIZE 10
#define LARGEST_GRADIENT_SIZE 60

/**
 * How many gradients are drawn, and how far a length may be from the reference, as a part of it.
 */
#define ROUND_COUNT 5000
#define LENGTH_TOLERANCE 1e-14

/**
 * A gradient with two numbers that aren't 0, in two layers of the model.
 */
struct length_test {

  /**
   * What the test is for.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number in the weights of the first layer.
   *
   * @var double first.
   */
  double first;

  /**
   * The number in the biases of the second layer.
   *
   * @var double second.
   */
  double second;

  /**
   * The length.
   *
   * @var double length.
   */
  double length;
};

/**
 * Lengths that are known: 3 and 4 give 5.
 */
static const struct length_test length_tests[] = {
  {"3 and 4 in two layers", 3.0, 4.0, 5.0},
  {"numbers below 0", -3.0, -4.0, 5.0},
  {"only one number", 0.0, -2.5, 2.5},
  {"no number at all", 0.0, -0.0, 0.0},
  {"numbers whose squares are infinite", 0x3p+1000, 0x4p+1000, 0x5p+1000},
  {"numbers whose squares are 0", 0x3p-1000, 0x4p-1000, 0x5p-1000},
  {"the smallest numbers of all", 0x3p-1074, 0x4p-1074, 0x5p-1074},
  {"a length above the largest double", DBL_MAX, DBL_MAX, (double)INFINITY},
};

/**
 * Set up the model with a gradient of two numbers.
 *
 * @param struct test_model *model
 *   The model.
 * @param double first
 *   The number in the weights of the first layer.
 * @param double second
 *   The number in the biases of the second layer.
 *
 * @return bool
 *   true when the model has its list.
 */
static bool start_with_gradient(struct test_model *model, double first, double second) {
  enum parameter_status status = test_model_start(model, 1.0);
  model->layers[0].weight_gradient[2] = first;
  model->layers[1].bias_gradient[1] = second;
  return status == PARAMETER_OK;
}

/**
 * Count the numbers that aren't 0.
 *
 * @param const double *numbers
 *   The numbers.
 * @param size_t count
 *   How many there are.
 *
 * @return size_t
 *   How many of them aren't 0. A NaN isn't.
 */
static size_t count_others(const double *numbers, size_t count) {
  size_t other_count = 0;
  for (size_t i = 0; i < count; i++) {
    other_count += (numbers[i] == 0.0) ? 0 : 1;
  }
  return other_count;
}

/**
 * Tell whether the gradient of the model has two numbers, and 0 everywhere else.
 *
 * @param const struct test_model *model
 *   The model.
 * @param double first
 *   The number in the weights of the first layer.
 * @param double second
 *   The number in the biases of the second layer.
 *
 * @return bool
 *   true when it has.
 */
static bool has_gradient(const struct test_model *model, double first, double second) {
  size_t other_count = 0;
  for (size_t i = 0; i < TEST_LAYER_COUNT; i++) {
    other_count += count_others(model->layers[i].weight_gradient, TEST_WEIGHT_COUNT);
    other_count += count_others(model->layers[i].bias_gradient, TEST_BIAS_COUNT);
  }
  other_count -= (first != 0.0) ? 1 : 0;
  other_count -= (second != 0.0) ? 1 : 0;
  bool is_first = unit_test_is_same_number(model->layers[0].weight_gradient[2], first);
  bool is_second = unit_test_is_same_number(model->layers[1].bias_gradient[1], second);
  return other_count == 0 && is_first && is_second;
}

/**
 * Measure gradients whose length is known.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_lengths(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(length_tests) / sizeof(length_tests[0]); i++) {
    const struct length_test *test = &length_tests[i];
    struct test_model model;
    bool has_started = start_with_gradient(&model, test->first, test->second);
    double length = UNTOUCHED_LENGTH;
    enum parameter_status status = parameter_measure_gradient(model.blocks, model.block_count, &length);
    bool is_unchanged = has_gradient(&model, test->first, test->second);
    bool is_right = (status == PARAMETER_OK && length == test->length);
    failure_count += unit_test_report("parameter_measure_gradient()", test->name, has_started && is_right && is_unchanged);
  }
  return failure_count;
}

/**
 * Limit a gradient of the length 5.
 *
 * @param double limit
 *   The limit.
 * @param double scale
 *   What each number is multiplied with.
 * @param const char *name
 *   What the test is for.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_limit(double limit, double scale, const char *name) {
  struct test_model model;
  bool has_started = start_with_gradient(&model, 3.0, -4.0);
  double length = UNTOUCHED_LENGTH;
  enum parameter_status status = parameter_limit_gradient(model.blocks, model.block_count, limit, &length);
  bool is_right = has_gradient(&model, 3.0 * scale, -4.0 * scale);
  size_t change_count = test_model_count_changes(&model, 1.0);
  bool has_answer = (has_started && status == PARAMETER_OK && length == 5.0);
  return unit_test_report("parameter_limit_gradient()", name, has_answer && is_right && change_count == 0);
}

/**
 * Limit a gradient to the length that it has. Its numbers would change in their last digits if they
 * were divided and multiplied again.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_exact_limit(void) {
  struct test_model model;
  bool has_started = start_with_gradient(&model, 0.5, 0.9);
  double length = UNTOUCHED_LENGTH;
  enum parameter_status measure_status = parameter_measure_gradient(model.blocks, model.block_count, &length);
  enum parameter_status limit_status = parameter_limit_gradient(model.blocks, model.block_count, length, NULL);
  bool is_unchanged = has_gradient(&model, 0.5, 0.9);
  bool has_answers = (measure_status == PARAMETER_OK && limit_status == PARAMETER_OK);
  return unit_test_report("parameter_limit_gradient()", "a length that is the limit leaves each digit", has_started && has_answers && is_unchanged);
}

/**
 * Limit gradients that are too long, and ones that aren't.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_limits(void) {
  size_t failure_count = check_limit(2.5, 0.5, "half of the length");
  failure_count += check_limit(5.0, 1.0, "a limit that is the length");
  failure_count += check_limit(100.0, 1.0, "a limit far above the length");
  failure_count += check_limit(PARAMETER_NO_LIMIT, 1.0, "no limit");
  failure_count += check_exact_limit();
  struct test_model model;
  bool has_started = start_with_gradient(&model, DBL_MAX, DBL_MAX);
  enum parameter_status status = parameter_limit_gradient(model.blocks, model.block_count, 1.0, NULL);
  double expected = 1.0 / sqrt(2.0);
  bool is_right = has_gradient(&model, expected, expected);
  return failure_count + unit_test_report("parameter_limit_gradient()", "a length above the largest double, without a place for it", has_started && status == PARAMETER_OK && is_right);
}

/**
 * Limit a gradient in a way that is refused, and see that it stays.
 *
 * @param double number
 *   A number of the gradient.
 * @param double limit
 *   The limit.
 * @param enum parameter_status expected
 *   What the function has to say.
 * @param const char *name
 *   What the test is for.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refused_limit(double number, double limit, enum parameter_status expected, const char *name) {
  struct test_model model;
  bool has_started = start_with_gradient(&model, 3.0, number);
  double length = UNTOUCHED_LENGTH;
  enum parameter_status status = parameter_limit_gradient(model.blocks, model.block_count, limit, &length);
  bool is_unchanged = has_gradient(&model, 3.0, number);
  bool is_refused = (status == expected && isnan(length));
  return unit_test_report("parameter_limit_gradient()", name, has_started && is_refused && is_unchanged);
}

/**
 * Limit gradients that have no length, and give limits that are none.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refused_limits(void) {
  size_t failure_count = check_refused_limit((double)NAN, 1.0, PARAMETER_NOT_FINITE, "a NaN in the gradient");
  failure_count += check_refused_limit((double)INFINITY, 1.0, PARAMETER_NOT_FINITE, "an infinite number in the gradient");
  failure_count += check_refused_limit((double)-INFINITY, 1.0, PARAMETER_NOT_FINITE, "a negative infinite number in the gradient");
  failure_count += check_refused_limit(4.0, 0.0, PARAMETER_BAD_ARGUMENT, "the limit 0");
  failure_count += check_refused_limit(4.0, -1.0, PARAMETER_BAD_ARGUMENT, "a negative limit");
  return failure_count + check_refused_limit(4.0, (double)NAN, PARAMETER_BAD_ARGUMENT, "a limit that is NaN");
}

/**
 * Give lists without a gradient.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_missing_gradients(void) {
  struct test_model model;
  bool has_started = start_with_gradient(&model, 3.0, 4.0);
  double length = UNTOUCHED_LENGTH;
  enum parameter_status status = parameter_measure_gradient(NULL, TEST_BLOCK_COUNT, &length);
  bool is_refused = (status == PARAMETER_BAD_ARGUMENT && isnan(length));
  size_t failure_count = unit_test_report("parameter_measure_gradient()", "a NULL list", is_refused);
  status = parameter_measure_gradient(model.blocks, model.block_count, NULL);
  failure_count += unit_test_report("parameter_measure_gradient()", "a NULL result", has_started && status == PARAMETER_BAD_ARGUMENT);
  status = parameter_clear_gradient(model.blocks, 0);
  failure_count += unit_test_report("parameter_clear_gradient()", "a list without a block", status == PARAMETER_BAD_ARGUMENT);
  model.blocks[3].count = 0;
  status = parameter_clear_gradient(model.blocks, model.block_count);
  bool is_unchanged = has_gradient(&model, 3.0, 4.0);
  failure_count += unit_test_report("parameter_clear_gradient()", "a last block with the count 0", status == PARAMETER_BAD_ARGUMENT && is_unchanged);
  model.blocks[3].count = TEST_BIAS_COUNT;
  model.blocks[3].gradient = NULL;
  length = UNTOUCHED_LENGTH;
  status = parameter_measure_gradient(model.blocks, model.block_count, &length);
  is_refused = (status == PARAMETER_BAD_ARGUMENT && isnan(length));
  failure_count += unit_test_report("parameter_measure_gradient()", "a last block without a gradient", is_refused);
  status = parameter_clear_gradient(model.blocks, model.block_count);
  is_unchanged = has_gradient(&model, 3.0, 4.0);
  return failure_count + unit_test_report("parameter_clear_gradient()", "a last block without a gradient, and nothing is cleared", status == PARAMETER_BAD_ARGUMENT && is_unchanged);
}

/**
 * Set a gradient to 0.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_clearing(void) {
  struct test_model model;
  bool has_started = start_with_gradient(&model, (double)NAN, 4.0);
  enum parameter_status status = parameter_clear_gradient(model.blocks, model.block_count);
  bool is_clear = has_gradient(&model, 0.0, 0.0);
  size_t change_count = test_model_count_changes(&model, 1.0);
  bool is_right = (has_started && status == PARAMETER_OK && is_clear);
  return unit_test_report("parameter_clear_gradient()", "every number, also a NaN, and no value", is_right && change_count == 0);
}

/**
 * Draw a gradient in several blocks.
 *
 * @param uint64_t *state
 *   The state of the random numbers.
 * @param struct parameter_block *blocks
 *   Room for LARGEST_BLOCK_COUNT blocks.
 * @param double *gradient
 *   Room for LARGEST_GRADIENT_SIZE numbers.
 *
 * @return size_t
 *   How many blocks were made.
 */
static size_t draw_gradient(uint64_t *state, struct parameter_block *blocks, double *gradient) {
  size_t block_count = 1 + (size_t)(num_next_splitmix64(state) % LARGEST_BLOCK_COUNT);

  // From 2^-600 to 2^600: many squares are 0 or infinite.
  int exponent = (int)(num_next_splitmix64(state) % 1201) - 600;
  size_t place = 0;
  for (size_t i = 0; i < block_count; i++) {
    size_t count = 1 + (size_t)(num_next_splitmix64(state) % LARGEST_BLOCK_SIZE);
    blocks[i] = (struct parameter_block){.name = "block", .values = &gradient[place], .gradient = &gradient[place], .count = count};
    for (size_t j = 0; j < count; j++) {
      double part = (double)(num_next_splitmix64(state) >> 11) * 0x1p-53;
      bool is_zero = (num_next_splitmix64(state) % 8 == 0);
      gradient[place + j] = is_zero ? 0.0 : ldexp(part - 0.5, exponent);
    }
    place += count;
  }
  return block_count;
}

/**
 * Compute the length of a gradient in another way: its numbers are brought near 1 with a power of
 * 2, which rounds nothing, and their squares are added up.
 *
 * @param const double *gradient
 *   The numbers.
 * @param size_t count
 *   How many there are.
 *
 * @return double
 *   The length.
 */
static double compute_reference(const double *gradient, size_t count) {
  int largest_exponent = -2000;
  for (size_t i = 0; i < count; i++) {
    int exponent = (gradient[i] == 0.0) ? largest_exponent : ilogb(gradient[i]);
    largest_exponent = (exponent > largest_exponent) ? exponent : largest_exponent;
  }
  double square_sum = 0.0;
  for (size_t i = 0; i < count; i++) {
    double near_one = ldexp(gradient[i], -largest_exponent);
    square_sum = fma(near_one, near_one, square_sum);
  }
  double length = sqrt(square_sum);
  return ldexp(length, largest_exponent);
}

/**
 * Tell whether each number of a gradient was multiplied with the same scale.
 *
 * @param const double *gradient
 *   The numbers after the call.
 * @param const double *before
 *   The numbers before it.
 * @param size_t count
 *   How many there are.
 * @param double scale
 *   The scale.
 *
 * @return bool
 *   true when they are.
 */
static bool are_scaled(const double *gradient, const double *before, size_t count, double scale) {
  for (size_t i = 0; i < count; i++) {
    double expected = before[i] * scale;
    if (fabs(gradient[i] - expected) > LENGTH_TOLERANCE * fabs(expected)) {
      return false;
    }
  }
  return true;
}

/**
 * Compare the length and the limit with another way of computing them, for gradients of all sizes.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_drawn_gradients(void) {
  uint64_t state = 7;
  size_t wrong_length_count = 0;
  size_t wrong_limit_count = 0;
  size_t shortened_count = 0;
  for (int round = 0; round < ROUND_COUNT; round++) {
    struct parameter_block blocks[LARGEST_BLOCK_COUNT];
    double gradient[LARGEST_GRADIENT_SIZE] = {0.0};
    size_t block_count = draw_gradient(&state, blocks, gradient);
    double before[LARGEST_GRADIENT_SIZE];
    memcpy(before, gradient, sizeof(before));
    double reference = compute_reference(before, LARGEST_GRADIENT_SIZE);
    double limit = (round % 2 == 0) ? reference * 0.25 : reference * 1.5;
    limit = (reference == 0.0) ? 1.0 : limit;
    double length = UNTOUCHED_LENGTH;
    enum parameter_status status = parameter_limit_gradient(blocks, block_count, limit, &length);
    bool is_close = (fabs(length - reference) <= LENGTH_TOLERANCE * reference);
    wrong_length_count += (status == PARAMETER_OK && is_close) ? 0 : 1;
    double scale = (reference > limit) ? 0.25 : 1.0;
    shortened_count += (scale < 1.0) ? 1 : 0;
    wrong_limit_count += are_scaled(gradient, before, LARGEST_GRADIENT_SIZE, scale) ? 0 : 1;
  }
  size_t failure_count = unit_test_report("parameter_limit_gradient()", "5,000 lengths are those of another way", wrong_length_count == 0);
  return failure_count + unit_test_report("parameter_limit_gradient()", "too long ones are shortened, and the others stay", wrong_limit_count == 0 && shortened_count > ROUND_COUNT / 3);
}

/**
 * Limit a gradient, and give one of the model's numbers as the place for the length.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_shared_lengths(void) {
  struct test_model model;
  bool has_started = start_with_gradient(&model, 3.0, -4.0);
  size_t refused_count = 0;
  for (size_t i = 0; i < model.block_count; i++) {
    const struct parameter_block *block = &model.blocks[i];
    double *const places[] = {&block->values[0], &block->values[block->count - 1], &block->gradient[0], &block->gradient[block->count - 1]};
    for (size_t j = 0; j < sizeof(places) / sizeof(places[0]); j++) {
      enum parameter_status status = parameter_limit_gradient(model.blocks, model.block_count, 1.0, places[j]);
      refused_count += (status == PARAMETER_BAD_ARGUMENT) ? 1 : 0;
    }
  }
  bool has_old_gradient = has_gradient(&model, 3.0, -4.0);
  size_t change_count = test_model_count_changes(&model, 1.0);
  size_t failure_count = unit_test_size("the lengths in the place of a number of the model that are refused", refused_count, 4 * TEST_BLOCK_COUNT);
  failure_count += unit_test_report("parameter_limit_gradient()", "such a length leaves the model as it is", has_started && has_old_gradient && change_count == 0);

  // Right before and right behind a gradient there is no number of the model any more.
  double room[] = {UNTOUCHED_LENGTH, 3.0, 4.0, UNTOUCHED_LENGTH};
  double weights[] = {1.0, 1.0};
  const struct parameter_block block = {.name = "weight", .values = weights, .gradient = &room[1], .count = 2};
  enum parameter_status before = parameter_limit_gradient(&block, 1, 100.0, &room[0]);
  enum parameter_status behind = parameter_limit_gradient(&block, 1, 100.0, &room[3]);
  const double expected[] = {5.0, 3.0, 4.0, 5.0};
  bool is_right = unit_test_are_same_numbers(room, expected, 4);
  failure_count += unit_test_report("parameter_limit_gradient()", "a length right before or right behind a gradient", before == PARAMETER_OK && behind == PARAMETER_OK && is_right);
  enum parameter_status missing = parameter_limit_gradient(NULL, 1, 100.0, &room[0]);
  bool has_no_length = isnan(room[0]);
  return failure_count + unit_test_report("parameter_limit_gradient()", "no list has no length", missing == PARAMETER_BAD_ARGUMENT && has_no_length);
}

/** {@inheritdoc} */
size_t run_gradient_unit_tests(void) {
  size_t failure_count = check_lengths();
  failure_count += check_limits();
  failure_count += check_refused_limits();
  failure_count += check_shared_lengths();
  failure_count += check_missing_gradients();
  failure_count += check_clearing();
  failure_count += check_drawn_gradients();
  return failure_count;
}
