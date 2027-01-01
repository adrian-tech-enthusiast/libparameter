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
#include <stdlib.h>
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
 * @return int
 *   The number of checks that failed.
 */
static int check_two_models(void) {
  struct test_model first;
  struct test_model second;
  enum parameter_status first_status = test_model_start(&first, FIRST_START);
  enum parameter_status second_status = test_model_start(&second, SECOND_START);
  int failure_count = unit_test_report("parameter_copy_values()", first_status == PARAMETER_OK && second_status == PARAMETER_OK, "the two models");
  second.layers[1].bias_gradient[1] = 5.0;
  const struct parameter_copy copy = {.from = first.blocks, .from_count = first.block_count, .to = second.blocks, .to_count = second.block_count};
  enum parameter_status status = parameter_copy_values(&copy);
  size_t change_count = test_model_count_changes(&first, FIRST_START) + test_model_count_changes(&second, FIRST_START);
  failure_count += unit_test_report("parameter_copy_values()", status == PARAMETER_OK && change_count == 0, "every value goes to the other model");
  failure_count += unit_test_report("parameter_copy_values()", second.layers[1].bias_gradient[1] == 5.0, "the gradient stays");
  const struct parameter_copy same = {.from = first.blocks, .from_count = first.block_count, .to = first.blocks, .to_count = first.block_count};
  status = parameter_copy_values(&same);
  change_count = test_model_count_changes(&first, FIRST_START);
  return failure_count + unit_test_report("parameter_copy_values()", status == PARAMETER_OK && change_count == 0, "a model to itself");
}

/**
 * Copy between lists that don't fit together.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refused_copies(void) {
  struct test_model first;
  struct test_model second;
  enum parameter_status first_status = test_model_start(&first, FIRST_START);
  enum parameter_status second_status = test_model_start(&second, SECOND_START);
  int failure_count = unit_test_report("parameter_copy_values()", first_status == PARAMETER_OK && second_status == PARAMETER_OK, "the two models for the refusals");
  second.blocks[3].count--;
  const struct parameter_copy unlike = {.from = first.blocks, .from_count = first.block_count, .to = second.blocks, .to_count = second.block_count};
  enum parameter_status status = parameter_copy_values(&unlike);
  size_t change_count = test_model_count_changes(&second, SECOND_START);
  failure_count += unit_test_report("parameter_copy_values()", status == PARAMETER_WRONG_FORM && change_count == 0, "another size of the last block, and nothing is copied");
  const struct parameter_copy no_source = {.to = first.blocks, .to_count = first.block_count};
  status = parameter_copy_values(&no_source);
  failure_count += unit_test_report("parameter_copy_values()", status == PARAMETER_BAD_ARGUMENT, "no list to copy from");
  const struct parameter_copy no_target = {.from = first.blocks, .from_count = first.block_count};
  status = parameter_copy_values(&no_target);
  failure_count += unit_test_report("parameter_copy_values()", status == PARAMETER_BAD_ARGUMENT, "no list to copy to");
  status = parameter_copy_values(NULL);
  return failure_count + unit_test_report("parameter_copy_values()", status == PARAMETER_BAD_ARGUMENT, "no lists at all");
}

/**
 * Write a model into an array, change the model, and read it back.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_there_and_back(void) {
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
  int failure_count = unit_test_report("parameter_copy_to_array()", start_status == PARAMETER_OK && is_right, "block after block, and nothing behind them");
  for (size_t i = 0; i < TEST_VALUE_COUNT; i++) {
    values[i] = SECOND_START + (double)i;
  }
  status = parameter_copy_from_array(model.blocks, model.block_count, values, TEST_VALUE_COUNT);
  size_t change_count = test_model_count_changes(&model, SECOND_START);
  failure_count += unit_test_report("parameter_copy_from_array()", status == PARAMETER_OK && change_count == 0, "every value goes to its place");
  values[TEST_WEIGHT_COUNT] = (double)NAN;
  status = parameter_copy_from_array(model.blocks, model.block_count, values, TEST_VALUE_COUNT);
  bool is_nan = isnan(model.layers[0].biases[0]);
  return failure_count + unit_test_report("parameter_copy_from_array()", status == PARAMETER_OK && is_nan, "a NaN is a value like the others");
}

/**
 * Give an array of the wrong size, none, or one of the model itself.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_wrong_arrays(void) {
  struct test_model model;
  enum parameter_status status = test_model_start(&model, FIRST_START);
  int failure_count = unit_test_report("parameter_copy_to_array()", status == PARAMETER_OK, "the model for the refusals");
  double values[TEST_VALUE_COUNT + 1];
  num_fill(UNTOUCHED_VALUE, values, TEST_VALUE_COUNT + 1);
  status = parameter_copy_to_array(model.blocks, model.block_count, values, TEST_VALUE_COUNT + 1);
  failure_count += unit_test_report("parameter_copy_to_array()", status == PARAMETER_WRONG_FORM && values[0] == UNTOUCHED_VALUE, "one value too many");
  status = parameter_copy_to_array(model.blocks, model.block_count, NULL, TEST_VALUE_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", status == PARAMETER_BAD_ARGUMENT, "a NULL array");
  status = parameter_copy_to_array(NULL, TEST_BLOCK_COUNT, values, TEST_VALUE_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", status == PARAMETER_BAD_ARGUMENT, "a NULL list");
  status = parameter_copy_to_array(&model.blocks[2], 2, model.layers[1].weights, TEST_WEIGHT_COUNT + TEST_BIAS_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", status == PARAMETER_BAD_ARGUMENT, "an array that is a part of the model");
  status = parameter_copy_from_array(model.blocks, model.block_count, values, TEST_VALUE_COUNT - 1);
  failure_count += unit_test_report("parameter_copy_from_array()", status == PARAMETER_WRONG_FORM, "one value too few");
  status = parameter_copy_from_array(model.blocks, model.block_count, NULL, TEST_VALUE_COUNT);
  failure_count += unit_test_report("parameter_copy_from_array()", status == PARAMETER_BAD_ARGUMENT, "a NULL array");
  status = parameter_copy_from_array(&model.blocks[2], 2, model.layers[1].weights, TEST_WEIGHT_COUNT + TEST_BIAS_COUNT);
  failure_count += unit_test_report("parameter_copy_from_array()", status == PARAMETER_BAD_ARGUMENT, "an array that is a part of the model");
  size_t change_count = test_model_count_changes(&model, FIRST_START);
  return failure_count + unit_test_report("parameter_copy_from_array()", change_count == 0, "no refused call has changed a value");
}

/**
 * Give an array that begins in the middle of a block, and one that ends there.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_shared_places(void) {
  double numbers[TEST_WEIGHT_COUNT + 2];
  num_fill(UNTOUCHED_VALUE, numbers, TEST_WEIGHT_COUNT + 2);
  double *later = &numbers[2];
  struct test_model model;
  enum parameter_status status = test_model_start(&model, FIRST_START);
  int failure_count = unit_test_report("parameter_copy_to_array()", status == PARAMETER_OK, "the model for the shared places");
  struct parameter_block block = model.blocks[0];
  block.values = numbers;
  enum parameter_status to_status = parameter_copy_to_array(&block, 1, later, TEST_WEIGHT_COUNT);
  enum parameter_status from_status = parameter_copy_from_array(&block, 1, later, TEST_WEIGHT_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", to_status == PARAMETER_BAD_ARGUMENT, "an array that begins inside of a block");
  failure_count += unit_test_report("parameter_copy_from_array()", from_status == PARAMETER_BAD_ARGUMENT, "an array that begins inside of a block");
  block.values = later;
  to_status = parameter_copy_to_array(&block, 1, numbers, TEST_WEIGHT_COUNT);
  from_status = parameter_copy_from_array(&block, 1, numbers, TEST_WEIGHT_COUNT);
  failure_count += unit_test_report("parameter_copy_to_array()", to_status == PARAMETER_BAD_ARGUMENT, "an array that ends inside of a block");
  return failure_count + unit_test_report("parameter_copy_from_array()", from_status == PARAMETER_BAD_ARGUMENT, "an array that ends inside of a block");
}

/** {@inheritdoc} */
int run_values_unit_tests(void) {
  int failure_count = check_two_models();
  failure_count += check_refused_copies();
  failure_count += check_there_and_back();
  failure_count += check_wrong_arrays();
  failure_count += check_shared_places();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
