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
 * @file list_unit_tests.c
 * @brief The tests of the questions about a list.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <test.h>
#include "../include/parameter.h"
#include "list_unit_tests.h"
#include "test_model.h"

/**
 * What a count or a place holds before each call.
 */
#define UNTOUCHED_COUNT 77

/**
 * The number of blocks in a damaged list.
 */
#define PAIR_COUNT 2

/**
 * Two blocks that aren't a complete list.
 */
struct wrong_pair {

  /**
   * What is wrong with them.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The blocks.
   *
   * @var struct parameter_block blocks[PAIR_COUNT].
   */
  struct parameter_block blocks[PAIR_COUNT];

  /**
   * What the function has to say.
   *
   * @var enum parameter_status expected.
   */
  enum parameter_status expected;
};

/**
 * The memory that the damaged lists point to.
 */
static double numbers[16];

/**
 * Lists of two blocks with one mistake each.
 */
static const struct wrong_pair wrong_pairs[] = {
  {"a block without a name", {{.name = "weight", .values = numbers, .count = 4}, {.name = "", .values = numbers + 4, .count = 4}}, PARAMETER_BAD_ARGUMENT},
  {"a block without values", {{.name = "weight", .values = numbers, .count = 4}, {.name = "bias", .count = 4}}, PARAMETER_BAD_ARGUMENT},
  {"a block with the count 0", {{.name = "weight", .values = numbers, .count = 4}, {.name = "bias", .values = numbers + 4}}, PARAMETER_BAD_ARGUMENT},
  {"two blocks with the same name", {{.name = "weight", .values = numbers, .count = 4}, {.name = "weight", .values = numbers + 4, .count = 4}}, PARAMETER_WRONG_FORM},
  {"two blocks with the same values", {{.name = "weight", .values = numbers, .count = 4}, {.name = "bias", .values = numbers, .count = 4}}, PARAMETER_WRONG_FORM},
  {"the last value of a block is the first one of the next", {{.name = "weight", .values = numbers, .count = 4}, {.name = "bias", .values = numbers + 3, .count = 4}}, PARAMETER_WRONG_FORM},
  {"two blocks with the same gradient", {{.name = "weight", .values = numbers, .gradient = numbers + 8, .count = 4}, {.name = "bias", .values = numbers + 4, .gradient = numbers + 8, .count = 4}}, PARAMETER_WRONG_FORM},
  {"a gradient in the values of the block", {{.name = "weight", .values = numbers, .gradient = numbers + 3, .count = 4}, {.name = "bias", .values = numbers + 8, .gradient = numbers + 12, .count = 4}}, PARAMETER_WRONG_FORM},
  {"a gradient in the values of the block before", {{.name = "weight", .values = numbers, .gradient = numbers + 4, .count = 4}, {.name = "bias", .values = numbers + 8, .gradient = numbers, .count = 4}}, PARAMETER_WRONG_FORM},
  {"a gradient in the values of the block behind", {{.name = "weight", .values = numbers, .gradient = numbers + 8, .count = 4}, {.name = "bias", .values = numbers + 8, .gradient = numbers + 12, .count = 4}}, PARAMETER_WRONG_FORM},
  {"only the first block has a gradient", {{.name = "weight", .values = numbers, .gradient = numbers + 8, .count = 4}, {.name = "bias", .values = numbers + 4, .count = 4}}, PARAMETER_WRONG_FORM},
  {"only the second block has a gradient", {{.name = "weight", .values = numbers, .count = 4}, {.name = "bias", .values = numbers + 4, .gradient = numbers + 8, .count = 4}}, PARAMETER_WRONG_FORM},
  {"more values than any array has", {{.name = "weight", .values = numbers, .count = (size_t)PTRDIFF_MAX / sizeof(double)}, {.name = "bias", .values = numbers + 4, .count = 1}}, PARAMETER_TOO_LARGE},
  {"a count that is no count", {{.name = "weight", .values = numbers, .count = SIZE_MAX}, {.name = "bias", .values = numbers + 4, .count = 1}}, PARAMETER_TOO_LARGE},
};

/**
 * Check lists that aren't complete.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_wrong_pairs(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(wrong_pairs) / sizeof(wrong_pairs[0]); i++) {
    enum parameter_status status = parameter_check(wrong_pairs[i].blocks, PAIR_COUNT);
    failure_count += unit_test_report("parameter_check()", wrong_pairs[i].name, status == wrong_pairs[i].expected);
  }
  struct parameter_block endless = {.values = numbers, .count = 4};
  memset(endless.name, 'x', PARAMETER_NAME_SIZE);
  enum parameter_status status = parameter_check(&endless, 1);
  return failure_count + unit_test_report("parameter_check()", "a name without its zero", status == PARAMETER_BAD_ARGUMENT);
}

/**
 * Check lists that are complete, and ones that aren't there.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_lists(void) {
  struct test_model model;
  enum parameter_status start_status = test_model_start(&model, 1.0);
  enum parameter_status status = parameter_check(model.blocks, model.block_count);
  size_t failure_count = unit_test_report("parameter_check()", "the list of a model", start_status == PARAMETER_OK && status == PARAMETER_OK);
  memcpy(model.blocks[3].name, model.blocks[0].name, PARAMETER_NAME_SIZE);
  status = parameter_check(model.blocks, model.block_count);
  failure_count += unit_test_report("parameter_check()", "the first and the last of four blocks with the same name", status == PARAMETER_WRONG_FORM);
  const struct parameter_block neighbors[PAIR_COUNT] = {{.name = "weight", .values = numbers, .count = 4}, {.name = "bias", .values = numbers + 4, .count = 4}};
  status = parameter_check(neighbors, PAIR_COUNT);
  failure_count += unit_test_report("parameter_check()", "two blocks side by side in one array, without a gradient", status == PARAMETER_OK);
  status = parameter_check(NULL, PAIR_COUNT);
  failure_count += unit_test_report("parameter_check()", "a NULL list", status == PARAMETER_BAD_ARGUMENT);
  status = parameter_check(neighbors, 0);
  return failure_count + unit_test_report("parameter_check()", "a list without a block", status == PARAMETER_BAD_ARGUMENT);
}

/**
 * Count the values.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_counts(void) {
  struct test_model model;
  enum parameter_status start_status = test_model_start(&model, 1.0);
  size_t value_count = UNTOUCHED_COUNT;
  enum parameter_status status = parameter_count_values(model.blocks, model.block_count, &value_count);
  bool is_right = (status == PARAMETER_OK && value_count == TEST_VALUE_COUNT);
  size_t failure_count = unit_test_report("parameter_count_values()", "the values of a model", start_status == PARAMETER_OK && is_right);
  status = parameter_count_values(model.blocks, model.block_count, NULL);
  failure_count += unit_test_report("parameter_count_values()", "a NULL result", status == PARAMETER_BAD_ARGUMENT);
  value_count = UNTOUCHED_COUNT;
  status = parameter_count_values(NULL, TEST_BLOCK_COUNT, &value_count);
  failure_count += unit_test_report("parameter_count_values()", "a NULL list", status == PARAMETER_BAD_ARGUMENT && value_count == 0);
  const struct parameter_block large = {.name = "weight", .values = numbers, .count = (size_t)PTRDIFF_MAX / sizeof(double) + 1};
  value_count = UNTOUCHED_COUNT;
  status = parameter_count_values(&large, 1, &value_count);
  return failure_count + unit_test_report("parameter_count_values()", "one value more than any array has", status == PARAMETER_TOO_LARGE && value_count == 0);
}

/**
 * Count the values into the place of a count that the sum needs.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_shared_counts(void) {
  struct test_model model;
  size_t right_count = 0;
  for (size_t i = 0; i < TEST_BLOCK_COUNT; i++) {
    enum parameter_status start_status = test_model_start(&model, 1.0);
    enum parameter_status status = parameter_count_values(model.blocks, model.block_count, &model.blocks[i].count);
    bool is_right = (start_status == PARAMETER_OK && status == PARAMETER_OK && model.blocks[i].count == TEST_VALUE_COUNT);
    right_count += is_right ? 1 : 0;
  }
  size_t failure_count = unit_test_size("the sums in the place of a count", right_count, TEST_BLOCK_COUNT);

  // The first block alone isn't too large, and its part of the sum isn't left behind.
  struct parameter_block large[] = {
    {.name = "bias", .values = numbers, .count = 1},
    {.name = "weight", .values = numbers, .count = (size_t)PTRDIFF_MAX / sizeof(double)},
  };
  enum parameter_status status = parameter_count_values(large, 2, &large[1].count);
  return failure_count + unit_test_report("parameter_count_values()", "one value too many, in the place of a count", status == PARAMETER_TOO_LARGE && large[1].count == 0);
}

/**
 * Look for a block in a list of four, and see that the place is the right one.
 *
 * @param const struct parameter_block *blocks
 *   The list, or NULL.
 * @param const char *name
 *   The name, or NULL.
 * @param size_t expected
 *   The place, or SIZE_MAX when there is no such block.
 * @param const char *label
 *   What the test is for.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_place(const struct parameter_block *blocks, const char *name, size_t expected, const char *label) {
  size_t place = UNTOUCHED_COUNT;
  bool is_there = parameter_has_block(name, blocks, TEST_BLOCK_COUNT, &place);
  bool is_expected = (expected != SIZE_MAX);
  return unit_test_report("parameter_has_block()", label, is_there == is_expected && place == expected);
}

/**
 * Look for blocks that are there, and for others.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_places(void) {
  struct test_model model;
  enum parameter_status status = test_model_start(&model, 1.0);
  size_t failure_count = unit_test_report("parameter_has_block()", "the model for the search", status == PARAMETER_OK);
  failure_count += check_place(model.blocks, "layer 0, weight", 0, "the first block");
  failure_count += check_place(model.blocks, "layer 1, bias", 3, "the last block");
  failure_count += check_place(model.blocks, "layer 1", SIZE_MAX, "only the beginning of a name");
  failure_count += check_place(model.blocks, "layer 1, bias, bias", SIZE_MAX, "more than a name");
  failure_count += check_place(model.blocks, "", SIZE_MAX, "an empty name");
  failure_count += check_place(model.blocks, NULL, SIZE_MAX, "a NULL name");
  failure_count += check_place(NULL, "layer 1, bias", SIZE_MAX, "a NULL list");
  bool is_behind = parameter_has_block("layer 1, bias", model.blocks, model.block_count - 1, NULL);
  failure_count += unit_test_report("parameter_has_block()", "a block behind the end of the list", !is_behind);
  bool is_there = parameter_has_block("layer 1, bias", model.blocks, model.block_count, NULL);
  bool is_other_there = parameter_has_block("layer 2, bias", model.blocks, model.block_count, NULL);
  return failure_count + unit_test_report("parameter_has_block()", "without a place for the answer", is_there && !is_other_there);
}

/**
 * Compare the forms of two lists.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_forms(void) {
  struct test_model first;
  struct test_model second;
  enum parameter_status first_status = test_model_start(&first, 1.0);
  enum parameter_status second_status = test_model_start(&second, 100.0);
  bool are_alike = parameter_are_alike(first.blocks, first.block_count, second.blocks, second.block_count);
  size_t failure_count = unit_test_report("parameter_are_alike()", "two models with other values", first_status == PARAMETER_OK && second_status == PARAMETER_OK && are_alike);
  are_alike = parameter_are_alike(first.blocks, first.block_count, second.blocks, second.block_count - 1);
  failure_count += unit_test_report("parameter_are_alike()", "another number of blocks", !are_alike);
  second.blocks[3].count--;
  are_alike = parameter_are_alike(first.blocks, first.block_count, second.blocks, second.block_count);
  failure_count += unit_test_report("parameter_are_alike()", "another size of the last block", !are_alike);
  second.blocks[3].count++;
  second.blocks[2].name[6] = '0';
  are_alike = parameter_are_alike(first.blocks, first.block_count, second.blocks, second.block_count);
  failure_count += unit_test_report("parameter_are_alike()", "another name of a block", !are_alike);
  are_alike = parameter_are_alike(first.blocks, first.block_count, NULL, first.block_count);
  failure_count += unit_test_report("parameter_are_alike()", "a NULL second list", !are_alike);
  are_alike = parameter_are_alike(NULL, first.block_count, first.blocks, first.block_count);
  return failure_count + unit_test_report("parameter_are_alike()", "a NULL first list", !are_alike);
}

/** {@inheritdoc} */
size_t run_list_unit_tests(void) {
  size_t failure_count = check_lists();
  failure_count += check_wrong_pairs();
  failure_count += check_counts();
  failure_count += check_shared_counts();
  failure_count += check_places();
  failure_count += check_forms();
  return failure_count;
}
