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
 * @file collector_unit_tests.c
 * @brief The tests of how a model makes its list.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <test.h>
#include "../include/parameter.h"
#include "collector_unit_tests.h"
#include "test_model.h"

/**
 * The longest name that fits, without its zero.
 */
#define LONGEST_NAME (PARAMETER_NAME_SIZE - 1)

/**
 * The room of the arrays here: one block more than the model has.
 */
#define ROOM (TEST_BLOCK_COUNT + 1)

/**
 * What the arrays are full of before a call.
 */
#define OLD_BYTE '#'

/**
 * A list that is refused.
 */
struct refusal {

  /**
   * What is wrong with it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function that lists the parameters.
   *
   * @var parameter_collect_function collect.
   */
  parameter_collect_function collect;

  /**
   * What it lists.
   *
   * @var void *context.
   */
  void *context;

  /**
   * Why it is refused.
   *
   * @var enum parameter_status expected.
   */
  enum parameter_status expected;

  /**
   * How many blocks are empty after it. They had been counted without a mistake.
   *
   * @var size_t empty_count.
   */
  size_t empty_count;
};

/**
 * A part with one block, and what its function answers.
 */
struct part_case {

  /**
   * The name of the part.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Its block.
   *
   * @var struct parameter_block block.
   */
  struct parameter_block block;

  /**
   * How many blocks it says while they are counted.
   *
   * @var size_t counted.
   */
  size_t counted;

  /**
   * How many blocks it says while they are written.
   *
   * @var size_t written.
   */
  size_t written;
};

/**
 * A model inside of another one, and the name of the block that gets the mark.
 */
struct marked_model {

  /**
   * The model.
   *
   * @var struct test_model *model.
   */
  struct test_model *model;

  /**
   * The name.
   *
   * @var const char *marked.
   */
  const char *marked;
};

/**
 * Some values for the blocks.
 */
static double some_values[4] = {1.0, 2.0, 3.0, 4.0};

/**
 * Add one block.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   The block, or NULL.
 */
static void collect_one(struct parameter_collector *collector, void *context) {
  const struct parameter_block *block = context;
  parameter_collect_block(collector, block);
}

/**
 * Add one block that doesn't come from the model.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   Not used.
 */
static void collect_without_model(struct parameter_collector *collector, void *context) {
  (void)context; // So only parameter_fill_list() can see that there is no model.
  const struct parameter_block block = {.name = "weight", .values = some_values, .count = 4};
  parameter_collect_block(collector, &block);
}

/**
 * Add nothing.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   Not used.
 */
static void collect_nothing(struct parameter_collector *collector, void *context) {
  (void)collector; // The list stays empty, whatever the context is.
  (void)context;
}

/**
 * Add no block and no part: NULL stands in their place.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   true for a part, and false for a block.
 */
static void collect_null(struct parameter_collector *collector, void *context) {
  const bool *is_part = context;
  if (*is_part) {
    parameter_end_part(collector, NULL);
  } else {
    parameter_collect_block(collector, NULL);
  }
}

/**
 * Add a part with one block.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   The struct part_case.
 */
static void collect_part(struct parameter_collector *collector, void *context) {
  const struct part_case *test = context;
  struct parameter_part part = parameter_begin_part(collector, test->name);
  part.count = test->counted;
  if (part.blocks != NULL) {
    part.blocks[0] = test->block;
    part.count = test->written;
  }
  parameter_end_part(collector, &part);
}

/**
 * Add a part whose function nobody asks.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   Not used.
 */
static void collect_silent_part(struct parameter_collector *collector, void *context) {
  (void)context; // The part has nothing to list.
  struct parameter_part part = parameter_begin_part(collector, "query");
  parameter_end_part(collector, &part);
}

/**
 * Add another number of blocks when they are written than when they are counted.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   The struct part_case, for its block and the two numbers.
 */
static void collect_unevenly(struct parameter_collector *collector, void *context) {
  const struct part_case *test = context;
  size_t count = (collector->blocks == NULL) ? test->counted : test->written;
  for (size_t i = 0; i < count; i++) {
    parameter_collect_block(collector, &test->block);
  }
}

/**
 * Add a model as a part, and mark one of its blocks. The list goes on after the mark.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   The struct marked_model.
 */
static void collect_marked(struct parameter_collector *collector, void *context) {
  const struct marked_model *test = context;
  struct parameter_part part = parameter_begin_part(collector, "encoder");
  part.count = test_model_list_parameters(test->model, part.blocks, part.room);
  parameter_end_part(collector, &part);
  parameter_mark_without_effect(collector, test->marked);
  const struct parameter_block scale = {.name = "scale", .values = some_values, .count = 4};
  parameter_collect_block(collector, &scale);
}

/**
 * Make a mistake, and go on with a block, a part and a mark that are right.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param const struct marked_model *test
 *   The model. Its mark is the mistake.
 */
static void collect_after_mistake(struct parameter_collector *collector, const struct marked_model *test) {
  const struct parameter_block scale = {.name = "scale", .values = some_values, .count = 4};
  parameter_collect_block(collector, &scale);
  parameter_mark_without_effect(collector, test->marked);
  parameter_collect_block(collector, NULL);
  struct parameter_part part = parameter_begin_numbered_part(collector, "layer", 0);
  part.count = test_layer_list_parameters(&test->model->layers[0], part.blocks, part.room);
  parameter_end_part(collector, &part);
  parameter_mark_without_effect(collector, "scale");
}

/**
 * Tell whether blocks are as they were before the call.
 *
 * @param const struct parameter_block *blocks
 *   The blocks.
 * @param size_t count
 *   How many there are.
 *
 * @return bool
 *   true when no byte has changed.
 */
static bool are_untouched(const struct parameter_block *blocks, size_t count) {
  const unsigned char *bytes = (const unsigned char *)blocks;
  size_t changed_count = 0;
  for (size_t i = 0; i < count * sizeof(blocks[0]); i++) {
    changed_count += (bytes[i] == OLD_BYTE) ? 0 : 1;
  }
  return changed_count == 0;
}

/**
 * Tell whether blocks are empty.
 *
 * @param const struct parameter_block *blocks
 *   The blocks.
 * @param size_t count
 *   How many there are.
 *
 * @return bool
 *   true when none has a name, values or a count.
 */
static bool are_empty(const struct parameter_block *blocks, size_t count) {
  size_t filled_count = 0;
  for (size_t i = 0; i < count; i++) {
    bool is_empty = (blocks[i].name[0] == '\0' && blocks[i].values == NULL && blocks[i].count == 0);
    filled_count += is_empty ? 0 : 1;
  }
  return filled_count == 0;
}

/**
 * Make lists that are refused, with both functions, and look at the array afterwards.
 *
 * @param const struct refusal *tests
 *   The lists.
 * @param size_t test_count
 *   How many there are.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refusals(const struct refusal *tests, size_t test_count) {
  size_t failure_count = 0;
  for (size_t i = 0; i < test_count; i++) {
    const struct refusal *test = &tests[i];
    struct parameter_block blocks[ROOM];
    memset(blocks, OLD_BYTE, sizeof(blocks));
    enum parameter_status status = parameter_check_collection(test->collect, test->context, blocks, ROOM);
    failure_count += unit_test_report("parameter_check_collection()", test->name, status == test->expected);
    size_t count = parameter_fill_list(test->collect, test->context, blocks, ROOM);
    failure_count += unit_test_report("parameter_fill_list() gives 0", test->name, count == 0);
    bool is_right = are_empty(blocks, test->empty_count) && are_untouched(&blocks[test->empty_count], ROOM - test->empty_count);
    failure_count += unit_test_report("no wrong block stays", test->name, is_right);
  }
  return failure_count;
}

/**
 * Compare a block with the one that it has to be.
 *
 * @param const struct parameter_block *block
 *   The block.
 * @param const char *name
 *   Its name.
 * @param const struct parameter_block *source
 *   The block of the part, which has everything else.
 *
 * @return bool
 *   true when they are the same.
 */
static bool is_block_of(const struct parameter_block *block, const char *name, const struct parameter_block *source) {
  if (strcmp(block->name, name) != 0 || block->count != source->count) {
    return false;
  }
  bool has_same_arrays = (block->values == source->values && block->gradient == source->gradient);
  return has_same_arrays && block->takes_decay == source->takes_decay && !block->is_without_effect;
}

/**
 * Look at the list of the model with two layers.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_model(void) {
  static const char *const names[TEST_BLOCK_COUNT] = {"layer 0, weight", "layer 0, bias", "layer 1, weight", "layer 1, bias"};
  struct test_model model;
  enum parameter_status status = test_model_start(&model, 1.0);
  struct parameter_block blocks[ROOM];
  memset(blocks, OLD_BYTE, sizeof(blocks));
  size_t count = test_model_list_parameters(&model, blocks, ROOM);
  size_t failure_count = unit_test_report("parameter_fill_list()", "two layers with two blocks each", status == PARAMETER_OK && count == TEST_BLOCK_COUNT);
  for (size_t i = 0; i < TEST_BLOCK_COUNT; i++) {
    struct parameter_block sources[2];
    size_t source_count = test_layer_list_parameters(&model.layers[i / 2], sources, 2);
    bool is_right = (source_count == 2 && is_block_of(&blocks[i], names[i], &sources[i % 2]));
    failure_count += unit_test_report("parameter_fill_list()", names[i], is_right);
  }
  bool is_untouched = are_untouched(&blocks[TEST_BLOCK_COUNT], 1);
  return failure_count + unit_test_report("parameter_fill_list()", "the block behind the list stays", is_untouched);
}

/**
 * Ask for the number of blocks, and give arrays that are missing or too small.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_room(void) {
  struct test_model model;
  enum parameter_status status = test_model_start(&model, 1.0);
  size_t count = test_model_list_parameters(&model, NULL, 0);
  size_t failure_count = unit_test_report("parameter_fill_list()", "NULL and the room 0 ask for the number", status == PARAMETER_OK && count == TEST_BLOCK_COUNT);
  count = test_model_list_parameters(&model, NULL, TEST_BLOCK_COUNT);
  failure_count += unit_test_report("parameter_fill_list()", "NULL with room for the blocks", count == 0);
  struct parameter_block blocks[ROOM];
  memset(blocks, OLD_BYTE, sizeof(blocks));
  count = test_model_list_parameters(&model, blocks, TEST_BLOCK_COUNT - 1);
  bool is_right = (count == 0 && are_untouched(blocks, ROOM));
  failure_count += unit_test_report("parameter_fill_list()", "room for one block too few", is_right);
  count = test_model_list_parameters(&model, blocks, 0);
  is_right = (count == 0 && are_untouched(blocks, ROOM));
  failure_count += unit_test_report("parameter_fill_list()", "an array with the room 0", is_right);
  count = test_model_list_parameters(&model, blocks, TEST_BLOCK_COUNT);
  return failure_count + unit_test_report("parameter_fill_list()", "room for exactly the blocks", count == TEST_BLOCK_COUNT);
}

/**
 * Call both functions without what they need.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_missing_arguments(void) {
  struct parameter_block block = {.name = "weight", .values = some_values, .count = 4};
  const struct refusal tests[] = {
    {"a missing function", NULL, &block, PARAMETER_BAD_ARGUMENT, 0},
    {"a missing model", collect_without_model, NULL, PARAMETER_BAD_ARGUMENT, 0},
  };
  size_t failure_count = check_refusals(tests, sizeof(tests) / sizeof(tests[0]));
  enum parameter_status status = parameter_check_collection(collect_one, &block, NULL, 0);
  failure_count += unit_test_report("parameter_check_collection()", "a missing array", status == PARAMETER_BAD_ARGUMENT);
  struct parameter_block blocks[1];
  status = parameter_check_collection(collect_one, &block, blocks, 0);
  failure_count += unit_test_report("parameter_check_collection()", "an array without room", status == PARAMETER_BAD_ARGUMENT);
  status = parameter_check_collection(collect_one, &block, blocks, 1);
  bool is_right = (status == PARAMETER_OK && is_block_of(&blocks[0], "weight", &block));
  return failure_count + unit_test_report("parameter_check_collection()", "one block without a gradient", is_right);
}

/**
 * Add blocks that are refused.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_wrong_blocks(void) {
  struct parameter_block empty = {.count = 0};
  struct parameter_block without_name = {.name = "", .values = some_values, .count = 4};
  struct parameter_block without_values = {.name = "weight", .count = 4};
  struct parameter_block without_count = {.name = "weight", .values = some_values};
  struct parameter_block without_zero = without_name;
  memset(without_zero.name, 'x', PARAMETER_NAME_SIZE);
  bool is_part = false;
  const struct refusal tests[] = {
    {"a block that nobody has filled", collect_one, &empty, PARAMETER_BAD_ARGUMENT, 0},
    {"a block without a name", collect_one, &without_name, PARAMETER_BAD_ARGUMENT, 0},
    {"a block without values", collect_one, &without_values, PARAMETER_BAD_ARGUMENT, 0},
    {"a block with the count 0", collect_one, &without_count, PARAMETER_BAD_ARGUMENT, 0},
    {"a name without its zero", collect_one, &without_zero, PARAMETER_BAD_ARGUMENT, 0},
    {"a NULL block", collect_null, &is_part, PARAMETER_BAD_ARGUMENT, 0},
    {"no block at all", collect_nothing, &empty, PARAMETER_BAD_ARGUMENT, 0},
  };
  return check_refusals(tests, sizeof(tests) / sizeof(tests[0]));
}

/**
 * Add parts that are refused.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_wrong_parts(void) {
  const struct parameter_block block = {.name = "weight", .values = some_values, .count = 4};
  struct part_case without_name = {.block = block, .counted = 1, .written = 1};
  struct part_case empty_name = {.name = "", .block = block, .counted = 1, .written = 1};
  struct part_case refused = {.name = "query", .block = block};
  struct part_case refused_later = {.name = "query", .block = block, .counted = 1};
  struct part_case too_many = {.name = "query", .block = block, .counted = 1, .written = 2};
  struct part_case without_zero = {.name = "query", .block = block, .counted = 1, .written = 1};
  memset(without_zero.block.name, 'x', PARAMETER_NAME_SIZE);
  bool is_part = true;
  const struct refusal tests[] = {
    {"a part without a name", collect_part, &without_name, PARAMETER_BAD_ARGUMENT, 0},
    {"a part with an empty name", collect_part, &empty_name, PARAMETER_BAD_ARGUMENT, 0},
    {"a part that is refused", collect_part, &refused, PARAMETER_BAD_ARGUMENT, 0},
    {"a part that is refused when it writes", collect_part, &refused_later, PARAMETER_BAD_ARGUMENT, 1},
    {"a part that nobody has asked", collect_silent_part, &refused, PARAMETER_BAD_ARGUMENT, 0},
    {"a NULL part", collect_null, &is_part, PARAMETER_BAD_ARGUMENT, 0},
    {"a part with more blocks than its room", collect_part, &too_many, PARAMETER_WRONG_FORM, 1},
    {"a part whose block has a name without its zero", collect_part, &without_zero, PARAMETER_TOO_LARGE, 1},
  };
  return check_refusals(tests, sizeof(tests) / sizeof(tests[0]));
}

/**
 * Give another number of blocks in the second call.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_uneven_calls(void) {
  const struct parameter_block block = {.name = "weight", .values = some_values, .count = 4};
  struct part_case fewer = {.block = block, .counted = 2, .written = 1};
  struct part_case more = {.block = block, .counted = 2, .written = 3};
  const struct refusal tests[] = {
    {"fewer blocks in the second call", collect_unevenly, &fewer, PARAMETER_WRONG_FORM, 2},
    {"more blocks in the second call", collect_unevenly, &more, PARAMETER_WRONG_FORM, 2},
  };
  return check_refusals(tests, sizeof(tests) / sizeof(tests[0]));
}

/**
 * Add parts with names at the limit, and one behind it.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_long_names(void) {
  char part_name[PARAMETER_NAME_SIZE + 1] = "";
  size_t part_length = LONGEST_NAME - (sizeof(", bias") - 1);
  memset(part_name, 'x', part_length);
  struct part_case test = {.name = part_name, .block = {.name = "bias", .values = some_values, .count = 4}, .counted = 1, .written = 1};
  struct parameter_block blocks[1];
  memset(blocks, OLD_BYTE, sizeof(blocks));
  size_t count = parameter_fill_list(collect_part, &test, blocks, 1);
  const char *end = memchr(blocks[0].name, '\0', PARAMETER_NAME_SIZE);
  size_t failure_count = unit_test_report("parameter_end_part()", "the longest name that fits", count == 1 && end == &blocks[0].name[LONGEST_NAME]);
  part_name[part_length] = 'x';
  const struct refusal longer = {"a name that is one character too long", collect_part, &test, PARAMETER_TOO_LARGE, 1};
  failure_count += check_refusals(&longer, 1);
  memset(part_name, 'x', LONGEST_NAME);
  const struct refusal no_comma = {"a part without room for its comma", collect_part, &test, PARAMETER_TOO_LARGE, 0};
  failure_count += check_refusals(&no_comma, 1);
  memset(part_name, 'x', PARAMETER_NAME_SIZE);
  const struct refusal no_end = {"a part whose own name is too long", collect_part, &test, PARAMETER_TOO_LARGE, 0};
  return failure_count + check_refusals(&no_end, 1);
}

/**
 * Look at what a part gets: the rest of the array, and its prefix.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_begun_parts(void) {
  struct parameter_block blocks[ROOM];
  struct parameter_collector collector = {.blocks = blocks, .room = ROOM, .count = 2, .status = PARAMETER_OK};
  struct parameter_part part = parameter_begin_part(&collector, "query");
  int difference = strcmp(part.prefix, "query, ");
  bool is_right = (part.blocks == &blocks[2] && part.room == ROOM - 2 && part.count == 0);
  size_t failure_count = unit_test_report("parameter_begin_part()", "the rest of the array", is_right && difference == 0);
  part = parameter_begin_numbered_part(&collector, "layer", SIZE_MAX);
  difference = (SIZE_MAX == UINT64_MAX) ? strcmp(part.prefix, "layer 18446744073709551615, ") : 0;
  return failure_count + unit_test_report("parameter_begin_numbered_part()", "the largest number", difference == 0);
}

/**
 * Mark a block that no loss depends on, in a part of parts.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_marks(void) {
  struct test_model model;
  enum parameter_status status = test_model_start(&model, 1.0);
  struct marked_model test = {&model, "encoder, layer 1, bias"};
  struct parameter_block blocks[ROOM];
  size_t count = parameter_fill_list(collect_marked, &test, blocks, ROOM);
  size_t failure_count = unit_test_report("parameter_end_part()", "a part of parts, and a block behind it", status == PARAMETER_OK && count == ROOM);
  size_t marked_count = 0;
  for (size_t i = 0; i < count; i++) {
    marked_count += blocks[i].is_without_effect ? 1 : 0;
  }
  int difference = strcmp(blocks[3].name, "encoder, layer 1, bias");
  bool is_right = (marked_count == 1 && blocks[3].is_without_effect);
  failure_count += unit_test_report("parameter_mark_without_effect()", "only the block with the name", is_right && difference == 0);
  struct marked_model short_name = {&model, "layer 1, bias"};
  struct marked_model later_block = {&model, "scale"};
  struct marked_model no_name = {&model, NULL};
  const struct refusal tests[] = {
    {"a name that no block has", collect_marked, &short_name, PARAMETER_WRONG_FORM, ROOM},
    {"a block that is added after its mark", collect_marked, &later_block, PARAMETER_WRONG_FORM, ROOM},
    {"a mark without a name", collect_marked, &no_name, PARAMETER_WRONG_FORM, ROOM},
  };
  return failure_count + check_refusals(tests, sizeof(tests) / sizeof(tests[0]));
}

/**
 * Go on after a mistake: the first one counts, and nothing is added after it.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_after_mistake(void) {
  struct test_model model;
  enum parameter_status status = test_model_start(&model, 1.0);
  struct marked_model test = {&model, "no such block"};
  struct parameter_block blocks[ROOM];
  struct parameter_collector collector = {.blocks = blocks, .room = ROOM, .status = PARAMETER_OK};
  collect_after_mistake(&collector, &test);
  bool is_right = (status == PARAMETER_OK && collector.status == PARAMETER_WRONG_FORM && collector.count == 1);
  return unit_test_report("the collector", "nothing is added after the first mistake", is_right);
}

/**
 * Call the functions for a collector without one.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_missing_collector(void) {
  const struct parameter_block block = {.name = "weight", .values = some_values, .count = 4};
  parameter_collect_block(NULL, &block);
  struct parameter_part part = parameter_begin_part(NULL, "query");
  bool is_right = (part.blocks == NULL && part.room == 0 && part.count == 0);
  size_t failure_count = unit_test_report("parameter_begin_part()", "a NULL collector", is_right);
  part.count = 1;
  parameter_end_part(NULL, &part);
  parameter_mark_without_effect(NULL, "weight");
  return failure_count + unit_test_report("the collector", "nothing happens without one", part.count == 1);
}

/** {@inheritdoc} */
size_t run_collector_unit_tests(void) {
  size_t failure_count = check_model();
  failure_count += check_room();
  failure_count += check_missing_arguments();
  failure_count += check_wrong_blocks();
  failure_count += check_wrong_parts();
  failure_count += check_uneven_calls();
  failure_count += check_long_names();
  failure_count += check_begun_parts();
  failure_count += check_marks();
  failure_count += check_after_mistake();
  failure_count += check_missing_collector();
  return failure_count;
}
