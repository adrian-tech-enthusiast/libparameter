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
 * @file impossible_counts_unit_tests.c
 * @brief The tests of counts that no array can have, such as one that went below 0. A function that
 * believes such a count reads behind the list.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <test.h>
#include "../include/parameter.h"
#include "impossible_counts_unit_tests.h"

/**
 * The most blocks and the most values that an array can have.
 */
#define MOST_BLOCKS ((size_t)PTRDIFF_MAX / sizeof(struct parameter_block))
#define MOST_VALUES ((size_t)PTRDIFF_MAX / sizeof(double))

/**
 * How many values the block of these tests really has, and how many numbers with its gradient.
 */
#define VALUE_COUNT 4
#define NUMBER_COUNT 8

/**
 * The values of the block, and its gradient behind them.
 */
static double numbers[NUMBER_COUNT];

/**
 * A function that gets a list, and says how it ended.
 */
struct list_call {

  /**
   * Its name.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The call.
   *
   * @var enum parameter_status (*call)(const struct parameter_block *blocks, size_t block_count).
   */
  enum parameter_status (*call)(const struct parameter_block *blocks, size_t block_count);

  /**
   * Whether it looks at every block, also behind one that is refused. So nobody can try the most
   * blocks with it.
   *
   * @var bool has_to_see_all.
   */
  bool has_to_see_all;
};

/**
 * Give each number its place, counted from 1.
 */
static void fill_numbers(void) {
  for (size_t i = 0; i < NUMBER_COUNT; i++) {
    numbers[i] = (double)(i + 1);
  }
}

/**
 * Tell whether no number has changed since fill_numbers().
 *
 * @return bool
 *   true when they are all as they were.
 */
static bool are_numbers_unchanged(void) {
  for (size_t i = 0; i < NUMBER_COUNT; i++) {
    if (numbers[i] != (double)(i + 1)) {
      return false;
    }
  }
  return true;
}

/**
 * Count the values of a list.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   Its answer, or PARAMETER_OK when it refuses the call and leaves another result than it should.
 */
static enum parameter_status count_values(const struct parameter_block *blocks, size_t block_count) {
  size_t value_count = VALUE_COUNT;
  enum parameter_status status = parameter_count_values(blocks, block_count, &value_count);
  return (value_count == 0) ? status : PARAMETER_OK;
}

/**
 * Copy the values of a list into another one, which is complete.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   Its answer, or PARAMETER_OK when it refuses the call and leaves another result than it should.
 */
static enum parameter_status copy_from_list(const struct parameter_block *blocks, size_t block_count) {
  double places[VALUE_COUNT] = {0.0};
  const struct parameter_block other = {.name = "weight", .values = places, .count = VALUE_COUNT};
  const struct parameter_copy copy = {.from = blocks, .from_count = block_count, .to = &other, .to_count = 1};
  enum parameter_status status = parameter_copy_values(&copy);
  return (places[0] == 0.0) ? status : PARAMETER_OK;
}

/**
 * Copy the values of another list, which is complete, into this one.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   Its answer, or PARAMETER_OK when it refuses the call and leaves another result than it should.
 */
static enum parameter_status copy_to_list(const struct parameter_block *blocks, size_t block_count) {
  double values[VALUE_COUNT] = {0.0};
  const struct parameter_block other = {.name = "weight", .values = values, .count = VALUE_COUNT};
  const struct parameter_copy copy = {.from = &other, .from_count = 1, .to = blocks, .to_count = block_count};
  return parameter_copy_values(&copy);
}

/**
 * Copy the values of a list into an array.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   Its answer, or PARAMETER_OK when it refuses the call and leaves another result than it should.
 */
static enum parameter_status copy_to_array(const struct parameter_block *blocks, size_t block_count) {
  double values[VALUE_COUNT] = {0.0};
  enum parameter_status status = parameter_copy_to_array(blocks, block_count, values, VALUE_COUNT);
  return (values[0] == 0.0) ? status : PARAMETER_OK;
}

/**
 * Copy an array into the values of a list.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   Its answer, or PARAMETER_OK when it refuses the call and leaves another result than it should.
 */
static enum parameter_status copy_from_array(const struct parameter_block *blocks, size_t block_count) {
  const double values[VALUE_COUNT] = {0.0};
  return parameter_copy_from_array(blocks, block_count, values, VALUE_COUNT);
}

/**
 * Measure the gradient of a list.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   Its answer, or PARAMETER_OK when it refuses the call and leaves another result than it should.
 */
static enum parameter_status measure_gradient(const struct parameter_block *blocks, size_t block_count) {
  double length = 1.0;
  enum parameter_status status = parameter_measure_gradient(blocks, block_count, &length);
  return isnan(length) ? status : PARAMETER_OK;
}

/**
 * Shorten the gradient of a list.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   Its answer, or PARAMETER_OK when it refuses the call and leaves another result than it should.
 */
static enum parameter_status limit_gradient(const struct parameter_block *blocks, size_t block_count) {
  double length = 1.0;
  enum parameter_status status = parameter_limit_gradient(blocks, block_count, 0.5, &length);
  return isnan(length) ? status : PARAMETER_OK;
}

/**
 * Shorten the gradient of a list, without a place for its length.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   Its answer.
 */
static enum parameter_status only_limit_gradient(const struct parameter_block *blocks, size_t block_count) {
  return parameter_limit_gradient(blocks, block_count, 0.5, NULL);
}

/**
 * Every function that gets a list and has a status.
 */
static const struct list_call list_calls[] = {
  {"parameter_check()", parameter_check, false},
  {"parameter_count_values()", count_values, false},
  {"parameter_copy_values(), from such a list", copy_from_list, false},
  {"parameter_copy_values(), into such a list", copy_to_list, false},
  {"parameter_copy_to_array()", copy_to_array, false},
  {"parameter_copy_from_array()", copy_from_array, false},
  {"parameter_clear_gradient()", parameter_clear_gradient, false},
  {"parameter_measure_gradient()", measure_gradient, false},
  {"parameter_limit_gradient()", limit_gradient, true},
  {"parameter_limit_gradient(), without a place for the length", only_limit_gradient, false},
};

/**
 * Check a number of blocks that no list can have.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_block_counts(void) {
  const struct parameter_block blocks[] = {
    {.name = "weight", .values = numbers, .gradient = &numbers[VALUE_COUNT], .count = VALUE_COUNT},
    {.name = "the end"},
  };
  const struct parameter_block nothing = {.name = "weight"};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(list_calls) / sizeof(list_calls[0]); i++) {
    const struct list_call *test = &list_calls[i];
    enum parameter_status status = test->call(blocks, (size_t)(3 - 4));
    failure_count += unit_test_report("a number of blocks that went below 0", test->name, status == PARAMETER_TOO_LARGE);
    status = test->call(blocks, MOST_BLOCKS + 1);
    failure_count += unit_test_report("one block more than a list can have", test->name, status == PARAMETER_TOO_LARGE);

    // The first block is refused, so no function looks at the second one.
    if (!test->has_to_see_all) {
      status = test->call(&nothing, MOST_BLOCKS);
      failure_count += unit_test_report("the most blocks that a list can have", test->name, status == PARAMETER_BAD_ARGUMENT);
    }
  }
  bool is_unchanged = are_numbers_unchanged();
  return failure_count + unit_test_report("impossible numbers of blocks", "no number of the model has changed", is_unchanged);
}

/**
 * Check a number of values that no block can have, and a block without its numbers. It is the last
 * one of the list, behind one that is complete.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_value_counts(void) {
  struct parameter_block blocks[] = {
    {.name = "weight", .values = numbers, .gradient = &numbers[VALUE_COUNT], .count = VALUE_COUNT - 1},
    {.name = "bias", .values = &numbers[VALUE_COUNT - 1], .gradient = &numbers[NUMBER_COUNT - 1]},
  };
  const struct parameter_block without_numbers[] = {blocks[0], {.name = "bias", .count = 1}};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(list_calls) / sizeof(list_calls[0]); i++) {
    const struct list_call *test = &list_calls[i];
    blocks[1].count = (size_t)(3 - 4);
    enum parameter_status status = test->call(blocks, 2);
    failure_count += unit_test_report("a number of values that went below 0", test->name, status == PARAMETER_TOO_LARGE);
    blocks[1].count = MOST_VALUES + 1;
    status = test->call(blocks, 2);
    failure_count += unit_test_report("one value more than a block can have", test->name, status == PARAMETER_TOO_LARGE);
    status = test->call(without_numbers, 2);
    failure_count += unit_test_report("a last block without its numbers", test->name, status == PARAMETER_BAD_ARGUMENT);
  }
  bool is_unchanged = are_numbers_unchanged();
  failure_count += unit_test_report("impossible numbers of values", "no number of the model has changed", is_unchanged);
  const struct parameter_block largest = {.name = "weight", .values = numbers, .count = MOST_VALUES};
  size_t value_count = 0;
  enum parameter_status count_status = parameter_count_values(&largest, 1, &value_count);
  failure_count += unit_test_report("the most values that a block can have", "parameter_count_values()", count_status == PARAMETER_OK && value_count == MOST_VALUES);
  enum parameter_status status = parameter_check(&largest, 1);
  return failure_count + unit_test_report("the most values that a block can have", "parameter_check()", status == PARAMETER_OK);
}

/**
 * Check the two questions, which have no status.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_questions(void) {
  const struct parameter_block blocks[] = {
    {.name = "weight", .values = numbers, .count = VALUE_COUNT},
    {.name = "bias", .values = &numbers[VALUE_COUNT], .count = VALUE_COUNT},
  };
  size_t place = 0;
  bool has_bias = parameter_has_block("bias", blocks, (size_t)(3 - 4), &place);
  size_t failure_count = unit_test_report("a number of blocks that went below 0", "parameter_has_block()", !has_bias && place == SIZE_MAX);
  has_bias = parameter_has_block("bias", blocks, MOST_BLOCKS + 1, &place);
  failure_count += unit_test_report("one block more than a list can have", "parameter_has_block()", !has_bias && place == SIZE_MAX);
  has_bias = parameter_has_block("bias", blocks, MOST_BLOCKS, &place);
  failure_count += unit_test_report("the most blocks that a list can have", "parameter_has_block()", has_bias && place == 1);
  bool is_alike = parameter_are_alike(blocks, (size_t)(3 - 4), blocks, (size_t)(3 - 4));
  failure_count += unit_test_report("a number of blocks that went below 0", "parameter_are_alike()", !is_alike);
  const struct parameter_block large = {.name = "weight", .values = numbers, .count = MOST_VALUES + 1};
  is_alike = parameter_are_alike(&large, 1, &large, 1);
  failure_count += unit_test_report("one value more than a block can have", "parameter_are_alike()", !is_alike);
  const struct parameter_block largest = {.name = "weight", .values = numbers, .count = MOST_VALUES};
  is_alike = parameter_are_alike(&largest, 1, &largest, 1);
  return failure_count + unit_test_report("the most values that a block can have", "parameter_are_alike()", is_alike);
}

/**
 * Add a block to a list.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   The block.
 */
static void collect_block(struct parameter_collector *collector, void *context) {
  const struct parameter_block *block = context;
  parameter_collect_block(collector, block);
}

/**
 * Check an array whose room can't be right.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_rooms(void) {
  struct parameter_block block = {.name = "weight", .values = numbers, .count = VALUE_COUNT};
  struct parameter_block place = {.count = 0};
  enum parameter_status status = parameter_check_collection(collect_block, &block, &place, (size_t)(3 - 4));
  size_t failure_count = unit_test_report("a room that went below 0", "parameter_check_collection()", status == PARAMETER_TOO_LARGE && place.count == 0);
  size_t block_count = parameter_fill_list(collect_block, &block, &place, (size_t)(3 - 4));
  failure_count += unit_test_report("a room that went below 0", "parameter_fill_list()", block_count == 0 && place.count == 0);
  status = parameter_check_collection(collect_block, &block, &place, MOST_BLOCKS + 1);
  failure_count += unit_test_report("more room than an array can have", "parameter_check_collection()", status == PARAMETER_TOO_LARGE && place.count == 0);
  status = parameter_check_collection(collect_block, &block, &place, MOST_BLOCKS);
  return failure_count + unit_test_report("the most room that an array can have", "parameter_check_collection()", status == PARAMETER_OK && place.count == VALUE_COUNT);
}

/** {@inheritdoc} */
size_t run_impossible_counts_unit_tests(void) {
  fill_numbers();
  size_t failure_count = check_block_counts();
  failure_count += check_value_counts();
  failure_count += check_questions();
  failure_count += check_rooms();
  return failure_count;
}
