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
 * @file values_unit_tests.c
 * @brief The tests of the copies of a model's values.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <num_array.h>
#include <test.h>
#include "../include/parameter.h"
#include "test_model.h"
#include "values_unit_tests.h"

/**
 * The first value of each model.
 */
#define FIRST_START 1.0
#define SECOND_START 100.0

/**
 * What an array holds before each call.
 */
#define UNTOUCHED_VALUE (-7.0)

/**
 * Copy the values of one model into another one.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_two_models(void) {
  struct test_model first;
  struct test_model second;
  enum parameter_status first_status = test_model_start(&first, FIRST_START);
  enum parameter_status second_status = test_model_start(&second, SECOND_START);
  size_t failure_count = unit_test_report("parameter_copy_values()", "the two models", first_status == PARAMETER_OK && second_status == PARAMETER_OK);
  second.layers[1].bias_gradient[1] = 5.0;
  const struct parameter_copy copy = {.from = first.blocks, .from_count = first.block_count, .to = second.blocks, .to_count = second.block_count};
  enum parameter_status status = parameter_copy_values(&copy);
  size_t change_count = test_model_count_changes(&first, FIRST_START) + test_model_count_changes(&second, FIRST_START);
  failure_count += unit_test_report("parameter_copy_values()", "every value goes to the other model", status == PARAMETER_OK && change_count == 0);
  failure_count += unit_test_report("parameter_copy_values()", "the gradient stays", second.layers[1].bias_gradient[1] == 5.0);
  const struct parameter_copy same = {.from = first.blocks, .from_count = first.block_count, .to = first.blocks, .to_count = first.block_count};
  status = parameter_copy_values(&same);
  change_count = test_model_count_changes(&first, FIRST_START);
  return failure_count + unit_test_report("parameter_copy_values()", "a model to itself", status == PARAMETER_OK && change_count == 0);
}

/**
 * Copy between lists that don't fit together.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refused_copies(void) {
  struct test_model first;
  struct test_model second;
  enum parameter_status first_status = test_model_start(&first, FIRST_START);
  enum parameter_status second_status = test_model_start(&second, SECOND_START);
  size_t failure_count = unit_test_report("parameter_copy_values()", "the two models for the refusals", first_status == PARAMETER_OK && second_status == PARAMETER_OK);
  second.blocks[3].count--;
  const struct parameter_copy unlike = {.from = first.blocks, .from_count = first.block_count, .to = second.blocks, .to_count = second.block_count};
  enum parameter_status status = parameter_copy_values(&unlike);
  size_t change_count = test_model_count_changes(&second, SECOND_START);
  failure_count += unit_test_report("parameter_copy_values()", "another size of the last block, and nothing is copied", status == PARAMETER_WRONG_FORM && change_count == 0);
  const struct parameter_copy no_source = {.to = first.blocks, .to_count = first.block_count};
  status = parameter_copy_values(&no_source);
  failure_count += unit_test_report("parameter_copy_values()", "no list to copy from", status == PARAMETER_BAD_ARGUMENT);
  const struct parameter_copy no_target = {.from = first.blocks, .from_count = first.block_count};
  status = parameter_copy_values(&no_target);
  failure_count += unit_test_report("parameter_copy_values()", "no list to copy to", status == PARAMETER_BAD_ARGUMENT);
  status = parameter_copy_values(NULL);
  return failure_count + unit_test_report("parameter_copy_values()", "no lists at all", status == PARAMETER_BAD_ARGUMENT);
}

/**
 * Write a model into an array, change the model, and read it back.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_there_and_back(void) {
  struct test_model model;
  enum parameter_status start_status = test_model_start(&model, FIRST_START);
  double values[TEST_VALUE_COUNT + 1];
  num_fill(UNTOUCHED_VALUE, values, TEST_VALUE_COUNT + 1);
  enum parameter_status status = parameter_copy_to_array(model.blocks, model.block_count, values, TEST_VALUE_COUNT);
  size_t wrong_count = 0;
  for (size_t i = 0; i < TEST_VALUE_COUNT; i++) {
    wrong_count += (values[i] == FIRST_START + (double)i) ? 0 : 1;
  }
  bool is_right = (status == PARAMETER_OK && wrong_count == 0 && values[TEST_VALUE_COUNT] == UNTOUCHED_VALUE);
  size_t failure_count = unit_test_report("parameter_copy_to_array()", "block after block, and nothing behind them", start_status == PARAMETER_OK && is_right);
  for (size_t i = 0; i < TEST_VALUE_COUNT; i++) {
    values[i] = SECOND_START + (double)i;
  }
  status = parameter_copy_from_array(model.blocks, model.block_count, values, TEST_VALUE_COUNT);
  size_t change_count = test_model_count_changes(&model, SECOND_START);
  failure_count += unit_test_report("parameter_copy_from_array()", "every value goes to its place", status == PARAMETER_OK && change_count == 0);
  values[TEST_WEIGHT_COUNT] = (double)NAN;
  status = parameter_copy_from_array(model.blocks, model.block_count, values, TEST_VALUE_COUNT);
  bool is_nan = isnan(model.layers[0].biases[0]);
  return failure_count + unit_test_report("parameter_copy_from_array()", "a NaN is a value like the others", status == PARAMETER_OK && is_nan);
}

/**
 * Give an array of the wrong size, none, or one of the model itself.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_wrong_arrays(void) {
  struct test_model model;
  enum parameter_status status = test_model_start(&model, FIRST_START);
  size_t failure_count = unit_test_report("parameter_copy_to_array()", "the model for the refusals", status == PARAMETER_OK);
  double values[TEST_VALUE_COUNT + 1];
  num_fill(UNTOUCHED_VALUE, values, TEST_VALUE_COUNT + 1);
  status = parameter_copy_to_array(model.blocks, model.block_count, values, TEST_VALUE_COUNT + 1);
  failure_count += unit_test_report("parameter_copy_to_array()", "one value too many", status == PARAMETER_WRONG_FORM && values[0] == UNTOUCHED_VALUE);
  status = parameter_copy_to_array(model.blocks, model.block_count, NULL, TEST_VALUE_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", "a NULL array", status == PARAMETER_BAD_ARGUMENT);
  status = parameter_copy_to_array(NULL, TEST_BLOCK_COUNT, values, TEST_VALUE_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", "a NULL list", status == PARAMETER_BAD_ARGUMENT);
  status = parameter_copy_to_array(&model.blocks[2], 2, model.layers[1].weights, TEST_WEIGHT_COUNT + TEST_BIAS_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", "an array that is a part of the model", status == PARAMETER_BAD_ARGUMENT);
  status = parameter_copy_from_array(model.blocks, model.block_count, values, TEST_VALUE_COUNT - 1);
  failure_count += unit_test_report("parameter_copy_from_array()", "one value too few", status == PARAMETER_WRONG_FORM);
  status = parameter_copy_from_array(model.blocks, model.block_count, NULL, TEST_VALUE_COUNT);
  failure_count += unit_test_report("parameter_copy_from_array()", "a NULL array", status == PARAMETER_BAD_ARGUMENT);
  status = parameter_copy_from_array(&model.blocks[2], 2, model.layers[1].weights, TEST_WEIGHT_COUNT + TEST_BIAS_COUNT);
  failure_count += unit_test_report("parameter_copy_from_array()", "an array that is a part of the model", status == PARAMETER_BAD_ARGUMENT);
  size_t change_count = test_model_count_changes(&model, FIRST_START);
  return failure_count + unit_test_report("parameter_copy_from_array()", "no refused call has changed a value", change_count == 0);
}

/**
 * Give an array that begins in the middle of a block, and one that ends there.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_shared_places(void) {
  double numbers[TEST_WEIGHT_COUNT + 2];
  num_fill(UNTOUCHED_VALUE, numbers, TEST_WEIGHT_COUNT + 2);
  double *later = &numbers[2];
  struct test_model model;
  enum parameter_status status = test_model_start(&model, FIRST_START);
  size_t failure_count = unit_test_report("parameter_copy_to_array()", "the model for the shared places", status == PARAMETER_OK);
  struct parameter_block block = model.blocks[0];
  block.values = numbers;
  enum parameter_status to_status = parameter_copy_to_array(&block, 1, later, TEST_WEIGHT_COUNT);
  enum parameter_status from_status = parameter_copy_from_array(&block, 1, later, TEST_WEIGHT_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", "an array that begins inside of a block", to_status == PARAMETER_BAD_ARGUMENT);
  failure_count += unit_test_report("parameter_copy_from_array()", "an array that begins inside of a block", from_status == PARAMETER_BAD_ARGUMENT);
  block.values = later;
  to_status = parameter_copy_to_array(&block, 1, numbers, TEST_WEIGHT_COUNT);
  from_status = parameter_copy_from_array(&block, 1, numbers, TEST_WEIGHT_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", "an array that ends inside of a block", to_status == PARAMETER_BAD_ARGUMENT);
  return failure_count + unit_test_report("parameter_copy_from_array()", "an array that ends inside of a block", from_status == PARAMETER_BAD_ARGUMENT);
}

/** {@inheritdoc} */
size_t run_values_unit_tests(void) {
  size_t failure_count = check_two_models();
  failure_count += check_refused_copies();
  failure_count += check_there_and_back();
  failure_count += check_wrong_arrays();
  failure_count += check_shared_places();
  return failure_count;
}
