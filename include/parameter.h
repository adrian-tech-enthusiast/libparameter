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
 * @file parameter.h
 * @brief The parameters of a model as a list: each array of weights with its name, its size and its
 * gradient.
 *
 * A list is an array of the program, and a model fills it: a layer lists its own arrays, and a
 * model lists its layers. So a program that trains, saves, copies or compares a model needs one
 * loop, and never the names of the parts:
 *
 *   struct parameter_block blocks[40];
 *   size_t block_count = model_list_parameters(model, blocks, 40);
 *   enum parameter_status status = parameter_check(blocks, block_count);
 *   if (status != PARAMETER_OK) {
 *     return status;
 *   }
 *   for (size_t i = 0; i < block_count; i++) {
 *     printf("%s: %zu values\n", blocks[i].name, blocks[i].count);
 *   }
 *
 * Every model has this function, with the same parameters and the same answer.
 * parameter_fill_list() describes them. The answer is how many blocks were written, and 0 when the
 * call is refused, as for an array that is too small. Every function here refuses a list without a
 * block, so nobody goes on with one by mistake. With NULL and the room 0, the answer is how many
 * blocks the array needs.
 *
 * What holds for all functions:
 *
 * - They allocate no memory, keep nothing and print nothing. The list belongs to the program, and
 *   the values and gradients behind it belong to the model. When the model is destroyed, the list
 *   points nowhere.
 * - Several threads can use them at the same time, each with a model of its own.
 * - A list is two arguments, the array and the number of its blocks. That is the number that the
 *   model gave, and not the room of the array.
 * - A function that can fail because of the numbers or the sizes says how it ended:
 *   parameter_status_codes.h has every answer.
 * - When a call is refused, no array of the caller has changed. A single number becomes NaN, a
 *   count 0 and a place SIZE_MAX, so that no program goes on with the number from before.
 * - They look at each pointer and each size of a list. parameter_check() looks at the names and at
 *   shared values too, once for each new list.
 * - A count is at most as large as an array can be: PTRDIFF_MAX bytes. One that went below 0, as in
 *   part_count - skipped_count, is above that. The answer is PARAMETER_TOO_LARGE then, before the
 *   first block is read.
 * - A block is const for a function that only reads the list, and the numbers behind it aren't:
 *   whoever has the list can change every weight. So a model lists its parameters for nobody who
 *   may only read the model.
 *
 * A program that uses a model needs the first part of this file. The second part, from
 * struct parameter_collector on, is for a library whose model lists its parameters.
 */

#ifndef PARAMETER_H
#define PARAMETER_H

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include "parameter_status_codes.h"

/**
 * The size of a name, with the zero at its end.
 */
#define PARAMETER_NAME_SIZE 64

/**
 * The limit of a gradient that has none.
 */
#define PARAMETER_NO_LIMIT ((double)INFINITY)

/**
 * One array of parameters: the weights of a layer, for example, or its biases.
 */
struct parameter_block {

  /**
   * What it is, from the outer part to the inner one: "layer 0, attention, query, weight". No two
   * blocks of a list have the same name.
   *
   * @var char name[PARAMETER_NAME_SIZE].
   */
  char name[PARAMETER_NAME_SIZE];

  /**
   * The parameters. They belong to the model.
   *
   * @var double *values.
   */
  double *values;

  /**
   * The gradient of the loss, one number for each parameter, or NULL when the model has none. It
   * belongs to the model, whose backward pass writes it.
   *
   * @var double *gradient.
   */
  double *gradient;

  /**
   * How many parameters there are, and not how many bytes.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * True when the weight decay is for this block: for the weights of a dense layer, and not for
   * biases, gains and shifts.
   *
   * @var bool takes_decay.
   */
  bool takes_decay;

  /**
   * True when no loss depends on this block, so that its exact gradient is 0. The biases of an
   * attention's key are like that: they move every key alike, and the softmax gives the same
   * weights then. A comparison of gradients can't take such a block as its own measure.
   *
   * @var bool is_without_effect.
   */
  bool is_without_effect;
};

/**
 * Two lists: one whose values are copied, and one that receives them.
 */
struct parameter_copy {

  /**
   * Where the values come from.
   *
   * @var const struct parameter_block *from.
   */
  const struct parameter_block *from;

  /**
   * How many blocks this list has.
   *
   * @var size_t from_count.
   */
  size_t from_count;

  /**
   * Where the values go to.
   *
   * @var const struct parameter_block *to.
   */
  const struct parameter_block *to;

  /**
   * How many blocks that list has.
   *
   * @var size_t to_count.
   */
  size_t to_count;
};

/**
 * Tell whether a list is complete, before a program trusts it: once, when it gets the list.
 *
 * The time grows with the square of the number of blocks.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, or what is wrong:
 *   - PARAMETER_BAD_ARGUMENT for no list, no blocks, or a block without a name, without values or
 *     with the count 0. An array that nobody has filled is refused so, when it began with {0}.
 *   - PARAMETER_WRONG_FORM for two blocks with the same name or with a value in common, and for a
 *     list in which some blocks have a gradient and others have none
 *   - PARAMETER_TOO_LARGE when no array can have so many blocks or values
 */
enum parameter_status parameter_check(const struct parameter_block *blocks, size_t block_count);

/**
 * Count the values of all blocks.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 * @param size_t *value_count_out
 *   Receives the number of parameters, or 0 after a refusal. It may be the count of a block,
 *   because it is written last.
 *
 * @return enum parameter_status
 *   PARAMETER_OK; PARAMETER_TOO_LARGE when no array can have so many blocks or values; or
 *   PARAMETER_BAD_ARGUMENT.
 */
enum parameter_status parameter_count_values(const struct parameter_block *blocks, size_t block_count, size_t *value_count_out);

/**
 * Tell whether a list has a block with this name, and where it is.
 *
 * @param const char *name
 *   The whole name, as "layer 0, attention, query, weight".
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 * @param size_t *place_out
 *   Receives the place of the block, counted from 0, or SIZE_MAX when there is none. It may be
 *   NULL.
 *
 * @return bool
 *   true when there is one; false also when something is missing in the call, and for more blocks
 *   than an array can have.
 */
bool parameter_has_block(const char *name, const struct parameter_block *blocks, size_t block_count, size_t *place_out);

/**
 * Tell whether two lists have the same form: the same names and the same sizes in the same order.
 * The values may differ.
 *
 * Two models that were made with the same settings are alike.
 *
 * @param const struct parameter_block *first
 *   One list.
 * @param size_t first_count
 *   How many blocks it has.
 * @param const struct parameter_block *second
 *   The other one.
 * @param size_t second_count
 *   How many blocks that one has.
 *
 * @return bool
 *   true when they are alike; false also when one of them is missing or incomplete, or has more
 *   blocks or values than an array can have.
 */
bool parameter_are_alike(const struct parameter_block *first, size_t first_count, const struct parameter_block *second, size_t second_count);

/**
 * Copy the values of one model into another one. The gradients stay as they are.
 *
 * So each thread can calculate with a model of its own:
 *
 *   const struct parameter_copy copy = {
 *     .from = trained_blocks,
 *     .from_count = trained_count,
 *     .to = other_blocks,
 *     .to_count = other_count,
 *   };
 *   enum parameter_status status = parameter_copy_values(&copy);
 *
 * @param const struct parameter_copy *copy
 *   The two lists. They may be the same one. Two different lists share no value: nobody finds such
 *   a call, and some values may be copied twice then.
 *
 * @return enum parameter_status
 *   PARAMETER_OK; PARAMETER_WRONG_FORM when the lists aren't alike; PARAMETER_TOO_LARGE; or
 *   PARAMETER_BAD_ARGUMENT. Nothing is copied then.
 */
enum parameter_status parameter_copy_values(const struct parameter_copy *copy);

/**
 * Copy all values into one array, block after block, to save them or to keep the best ones.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 * @param double *values_out
 *   Receives the values. An array that shares a part with the model's values is refused.
 * @param size_t value_count
 *   How many values the array has: the number of parameter_count_values().
 *
 * @return enum parameter_status
 *   PARAMETER_OK; PARAMETER_WRONG_FORM for another number of values; PARAMETER_TOO_LARGE; or
 *   PARAMETER_BAD_ARGUMENT.
 */
enum parameter_status parameter_copy_to_array(const struct parameter_block *blocks, size_t block_count, double *values_out, size_t value_count);

/**
 * Copy one array into the values of all blocks: the way back from parameter_copy_to_array().
 *
 * The values are taken as they are, also a NaN.
 *
 * @param const struct parameter_block *blocks
 *   The list, whose values are written.
 * @param size_t block_count
 *   How many blocks it has.
 * @param const double *values
 *   The values, block after block. An array that shares a part with the model's values is refused.
 * @param size_t value_count
 *   How many values the array has: the number of parameter_count_values().
 *
 * @return enum parameter_status
 *   PARAMETER_OK; PARAMETER_WRONG_FORM for another number of values; PARAMETER_TOO_LARGE; or
 *   PARAMETER_BAD_ARGUMENT. No value has changed then.
 */
enum parameter_status parameter_copy_from_array(const struct parameter_block *blocks, size_t block_count, const double *values, size_t value_count);

/**
 * Set every number of the gradient to 0.
 *
 * @param const struct parameter_block *blocks
 *   The list, with a gradient in each block.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, PARAMETER_TOO_LARGE or PARAMETER_BAD_ARGUMENT. No number has changed then.
 */
enum parameter_status parameter_clear_gradient(const struct parameter_block *blocks, size_t block_count);

/**
 * Give the length of the gradient: the square root of the sum of all its squares, over all blocks
 * together.
 *
 * Each number is divided by the largest one before it is squared, so that no square becomes
 * infinite, and none of a tiny gradient becomes 0.
 *
 * @param const struct parameter_block *blocks
 *   The list, with a gradient in each block.
 * @param size_t block_count
 *   How many blocks it has.
 * @param double *length_out
 *   Receives the length. It is infinite when it is above the largest double, although each number
 *   is finite.
 *
 * @return enum parameter_status
 *   PARAMETER_OK; PARAMETER_NOT_FINITE for a NaN or an infinite number in the gradient;
 *   PARAMETER_TOO_LARGE; or PARAMETER_BAD_ARGUMENT.
 */
enum parameter_status parameter_measure_gradient(const struct parameter_block *blocks, size_t block_count, double *length_out);

/**
 * Make a gradient shorter when it is longer than a limit. It keeps its direction.
 *
 * So one unlucky example can't undo a training. The length is that of parameter_measure_gradient():
 * of all blocks together. A gradient that isn't too long stays as it is, bit for bit.
 *
 * @param const struct parameter_block *blocks
 *   The list, with a gradient in each block.
 * @param size_t block_count
 *   How many blocks it has.
 * @param double limit
 *   The largest length, above 0, or PARAMETER_NO_LIMIT. 0 is refused.
 * @param double *length_out
 *   Receives the length from before, so that a program can tell how often the limit counts, or NaN
 *   after a refusal. It may be NULL. It is none of the model's numbers: such a call is refused, and
 *   nothing is written.
 *
 * @return enum parameter_status
 *   PARAMETER_OK; PARAMETER_NOT_FINITE for a NaN or an infinite number in the gradient, which stays
 *   as it is; PARAMETER_TOO_LARGE; or PARAMETER_BAD_ARGUMENT.
 *
 * @see https://arxiv.org/abs/1211.5063
 *   Pascanu, Mikolov and Bengio, 2013, algorithm 1.
 */
enum parameter_status parameter_limit_gradient(const struct parameter_block *blocks, size_t block_count, double limit, double *length_out);

/**
 * A list that a model is filling. parameter_fill_list() makes it, and only the functions below look
 * into it.
 *
 * A model with a layer, for example, has these two functions. The second one is the public one:
 *
 *   static void collect_parameters(struct parameter_collector *collector, void *context) {
 *     struct model *model = context;
 *     struct parameter_part part = parameter_begin_part(collector, "layer");
 *     part.count = dense_layer_list_parameters(model->layer, part.blocks, part.room);
 *     parameter_end_part(collector, &part);
 *     struct parameter_block scale = {
 *       .name = "scale",
 *       .values = model->scale,
 *       .gradient = model->scale_gradient,
 *       .count = model->scale_count,
 *     };
 *     parameter_collect_block(collector, &scale);
 *   }
 *
 *   size_t model_list_parameters(struct model *model, struct parameter_block *blocks_out,
 *       size_t room) {
 *     return parameter_fill_list(collect_parameters, model, blocks_out, room);
 *   }
 *
 * The test of the model calls parameter_check_collection() once. It tells what is wrong with the
 * first function, for which the second one only gives 0.
 */
struct parameter_collector {

  /**
   * The array of the program, or NULL while the blocks are only counted.
   *
   * @var struct parameter_block *blocks.
   */
  struct parameter_block *blocks;

  /**
   * How many blocks the array has room for.
   *
   * @var size_t room.
   */
  size_t room;

  /**
   * How many there are already.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * PARAMETER_OK, or the first thing that went wrong. Nothing is added after that.
   *
   * @var enum parameter_status status.
   */
  enum parameter_status status;
};

/**
 * Lists the parameters of one kind of model: a library writes one such function for each kind, and
 * parameter_fill_list() calls it.
 *
 * It adds each array and each part to the collector, always in the same order. It is called twice
 * for one list: once to count the blocks, and once to write them. It doesn't look at any status,
 * because the collector remembers the first thing that went wrong.
 *
 * @param struct parameter_collector *collector
 *   Receives the blocks and the parts.
 * @param void *context
 *   The model.
 */
typedef void (*parameter_collect_function)(struct parameter_collector *collector, void *context);

/**
 * A part of a model that lists its own blocks, such as a layer: the rest of the array, for the
 * function of the part.
 */
struct parameter_part {

  /**
   * Where the part writes its blocks, or NULL while they are only counted.
   *
   * @var struct parameter_block *blocks.
   */
  struct parameter_block *blocks;

  /**
   * How many blocks fit there.
   *
   * @var size_t room.
   */
  size_t room;

  /**
   * Receives the answer of the part's function: how many blocks it has. It begins with 0, which is
   * refused, and so is a part that nobody has asked.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * What stands in front of the names of its blocks: "query, " or "layer 0, ".
   *
   * @var char prefix[PARAMETER_NAME_SIZE].
   */
  char prefix[PARAMETER_NAME_SIZE];
};

/**
 * Fill an array of the program with the list of a model. Each model has a public function that
 * calls this one, and has its last two parameters and its answer.
 *
 * @param parameter_collect_function collect
 *   The function that lists the parameters of this kind of model.
 * @param void *context
 *   The model.
 * @param struct parameter_block *blocks_out
 *   Receives the blocks. NULL, with the room 0, asks only how many there are.
 * @param size_t room
 *   How many blocks the array has room for. More than needed is fine: the blocks behind the last
 *   one stay as they are.
 *
 * @return size_t
 *   How many blocks the list has: all of them were written, or none for NULL. 0 when the call is
 *   refused: without a model, without an array for the room, for an array that is too small, for
 *   more room than an array can have, and for a mistake in the function of the model. An array that
 *   is too small stays as it is. After a mistake that is only found in the names, every block that
 *   was written is empty.
 */
size_t parameter_fill_list(parameter_collect_function collect, void *context, struct parameter_block *blocks_out, size_t room);

/**
 * Do what parameter_fill_list() does, and say why it is refused: for the test of a library whose
 * model lists its parameters. A mistake in a collecting function is there in each call, so one call
 * in one test finds it.
 *
 * It needs an array, because the names of a part are only known when they are written.
 *
 * @param parameter_collect_function collect
 *   The function that lists the parameters of this kind of model.
 * @param void *context
 *   The model.
 * @param struct parameter_block *blocks_out
 *   Receives the blocks, as in parameter_fill_list().
 * @param size_t room
 *   How many blocks the array has room for.
 *
 * @return enum parameter_status
 *   - PARAMETER_OK when the list is there. parameter_check() then looks for two blocks with the
 *     same name, and for shared values
 *   - PARAMETER_BAD_ARGUMENT for a missing function, model or array, and for an array that is too
 *     small; for a model without a block; for a block without a name, without values or with the
 *     count 0; and for a part without a name, one that nobody has asked, and one that is refused.
 *     The function of that part has its own test
 *   - PARAMETER_TOO_LARGE for a name that is too long, and for more room than an array can have
 *   - PARAMETER_WRONG_FORM for a mark without its block, for a part that says it has more blocks
 *     than there is room for, and for another number of blocks in the second call
 */
enum parameter_status parameter_check_collection(parameter_collect_function collect, void *context, struct parameter_block *blocks_out, size_t room);

/**
 * Add one array of parameters to the list.
 *
 * @param struct parameter_collector *collector
 *   The list that is being filled.
 * @param const struct parameter_block *block
 *   The block, which is copied. Its gradient may be NULL.
 */
void parameter_collect_block(struct parameter_collector *collector, const struct parameter_block *block);

/**
 * Begin a part that lists its own blocks. The next line asks the part, and parameter_end_part()
 * adds its blocks.
 *
 * @param const struct parameter_collector *collector
 *   The list that is being filled.
 * @param const char *name
 *   The name of the part, not empty: "weight" of the part "query" becomes "query, weight".
 *
 * @return struct parameter_part
 *   The rest of the array, for the function of the part.
 */
struct parameter_part parameter_begin_part(const struct parameter_collector *collector, const char *name);

/**
 * Begin one of several equal parts.
 *
 * @param const struct parameter_collector *collector
 *   The list that is being filled.
 * @param const char *name
 *   The name that the parts have in common, not empty: "weight" of the part "layer" with the number
 *   0 becomes "layer 0, weight".
 * @param size_t number
 *   Which one of them it is, counted from 0.
 *
 * @return struct parameter_part
 *   As parameter_begin_part().
 */
struct parameter_part parameter_begin_numbered_part(const struct parameter_collector *collector, const char *name, size_t number);

/**
 * Add the blocks of a part to the list, with the name of the part in front of each name.
 *
 * @param struct parameter_collector *collector
 *   The list that is being filled.
 * @param const struct parameter_part *part
 *   The part, with its count. Nothing was added to the list since it began.
 */
void parameter_end_part(struct parameter_collector *collector, const struct parameter_part *part);

/**
 * Say that no loss depends on a block that was added before.
 *
 * @param struct parameter_collector *collector
 *   The list that is being filled.
 * @param const char *name
 *   The whole name that the block has in this list, as "key, bias".
 */
void parameter_mark_without_effect(struct parameter_collector *collector, const char *name);

#endif // PARAMETER_H
