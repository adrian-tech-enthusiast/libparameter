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
 * @file list.c
 * @brief The questions about a list: whether it is complete, how many values it has, whether it has
 *   a block, and whether two lists have the same form.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <allocator_overlap.h>
#include <allocator_size.h>
#include "../include/parameter.h"
#include "list.h"

/**
 * Tell whether the blocks of a list can be read.
 *
 * @param const struct parameter_block *blocks
 *   The list, or NULL.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, or why they can't be read.
 */
static enum parameter_status check_blocks(const struct parameter_block *blocks, size_t block_count) {
  if (blocks == NULL || block_count == 0) {
    return PARAMETER_BAD_ARGUMENT;
  }
  return allocator_is_possible(block_count, sizeof(*blocks)) ? PARAMETER_OK : PARAMETER_TOO_LARGE;
}

/**
 * Tell whether the numbers of a block can be read: its values, or its gradient.
 *
 * @param const double *numbers
 *   The numbers, or NULL.
 * @param size_t count
 *   How many there are.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, or why they can't be read.
 */
static enum parameter_status check_numbers(const double *numbers, size_t count) {
  if (numbers == NULL || count == 0) {
    return PARAMETER_BAD_ARGUMENT;
  }
  return allocator_is_possible(count, sizeof(*numbers)) ? PARAMETER_OK : PARAMETER_TOO_LARGE;
}

/** {@inheritdoc} */
enum parameter_status parameter_internal_check_values(const struct parameter_block *blocks, size_t block_count) {
  enum parameter_status status = check_blocks(blocks, block_count);
  for (size_t i = 0; status == PARAMETER_OK && i < block_count; i++) {
    status = check_numbers(blocks[i].values, blocks[i].count);
  }
  return status;
}

/** {@inheritdoc} */
enum parameter_status parameter_internal_check_gradient(const struct parameter_block *blocks, size_t block_count) {
  enum parameter_status status = check_blocks(blocks, block_count);
  for (size_t i = 0; status == PARAMETER_OK && i < block_count; i++) {
    status = check_numbers(blocks[i].gradient, blocks[i].count);
  }
  return status;
}

/** {@inheritdoc} */
bool parameter_internal_is_complete(const struct parameter_block *block) {
  const char *end = memchr(block->name, '\0', sizeof(block->name));
  bool has_name = (end != NULL && end != block->name);
  return has_name && block->values != NULL && block->count != 0;
}

/**
 * Tell whether two arrays share a value.
 *
 * @param const double *first
 *   One array, or NULL.
 * @param size_t first_count
 *   Its values.
 * @param const double *second
 *   The other one, or NULL.
 * @param size_t second_count
 *   Its values.
 *
 * @return bool
 *   true when they do.
 */
static bool are_overlapping(const double *first, size_t first_count, const double *second, size_t second_count) {
  size_t first_size = allocator_size_multiply(first_count, sizeof(double));
  size_t second_size = allocator_size_multiply(second_count, sizeof(double));
  return allocator_are_overlapping(first, first_size, second, second_size);
}

/**
 * Tell whether two blocks of a list are apart: another name, and no value in common.
 *
 * @param const struct parameter_block *first
 *   One block.
 * @param const struct parameter_block *second
 *   The other one.
 *
 * @return bool
 *   true when they are.
 */
static bool are_apart(const struct parameter_block *first, const struct parameter_block *second) {
  if (strcmp(first->name, second->name) == 0) {
    return false;
  }
  bool is_value_shared = are_overlapping(first->values, first->count, second->values, second->count);
  bool is_gradient_shared = are_overlapping(first->gradient, first->count, second->gradient, second->count);
  bool is_same_shared = (is_value_shared || is_gradient_shared);
  bool is_first_mixed = are_overlapping(first->values, first->count, second->gradient, second->count);
  bool is_second_mixed = are_overlapping(first->gradient, first->count, second->values, second->count);
  return !is_same_shared && !is_first_mixed && !is_second_mixed;
}

/**
 * Tell whether the arrays of a block are its own: its gradient isn't a part of its values, and no
 * block before it has its name or one of its values.
 *
 * @param size_t place
 *   The place of the block.
 * @param const struct parameter_block *blocks
 *   The list.
 *
 * @return bool
 *   true when they are.
 */
static bool has_own_arrays(size_t place, const struct parameter_block *blocks) {
  const struct parameter_block *block = &blocks[place];
  if (are_overlapping(block->values, block->count, block->gradient, block->count)) {
    return false;
  }
  for (size_t i = 0; i < place; i++) {
    if (!are_apart(&blocks[i], block)) {
      return false;
    }
  }
  return true;
}

/** {@inheritdoc} */
bool parameter_internal_has_number(const double *place, const struct parameter_block *blocks, size_t block_count) {
  if (place == NULL || check_blocks(blocks, block_count) != PARAMETER_OK) {
    return false;
  }
  for (size_t i = 0; i < block_count; i++) {
    const struct parameter_block *block = &blocks[i];

    // A block with an impossible count would reach over every place.
    bool can_have_place = allocator_is_possible(block->count, sizeof(*place));
    if (can_have_place && (are_overlapping(place, 1, block->values, block->count) || are_overlapping(place, 1, block->gradient, block->count))) {
      return true;
    }
  }
  return false;
}

/**
 * Add the numbers of values of all blocks.
 *
 * @param const struct parameter_block *blocks
 *   The list, or NULL.
 * @param size_t block_count
 *   How many blocks it has.
 * @param size_t *value_count
 *   The sum, which begins at 0. It is whole when the answer is PARAMETER_OK.
 *
 * @return enum parameter_status
 *   What parameter_count_values() says.
 */
static enum parameter_status add_counts(const struct parameter_block *blocks, size_t block_count, size_t *value_count) {
  enum parameter_status status = parameter_internal_check_values(blocks, block_count);
  for (size_t i = 0; status == PARAMETER_OK && i < block_count; i++) {
    // Neither number is above PTRDIFF_MAX, so their sum fits into a size_t.
    *value_count += blocks[i].count;
    status = allocator_is_possible(*value_count, sizeof(double)) ? PARAMETER_OK : PARAMETER_TOO_LARGE;
  }
  return status;
}

/** {@inheritdoc} */
enum parameter_status parameter_check(const struct parameter_block *blocks, size_t block_count) {
  size_t value_count;
  enum parameter_status status = parameter_count_values(blocks, block_count, &value_count);
  if (status != PARAMETER_OK) {
    return status;
  }
  for (size_t i = 0; i < block_count; i++) {
    if (!parameter_internal_is_complete(&blocks[i])) {
      return PARAMETER_BAD_ARGUMENT;
    }
  }
  bool has_gradient = (blocks[0].gradient != NULL);
  for (size_t i = 0; i < block_count; i++) {
    bool is_like_first = ((blocks[i].gradient != NULL) == has_gradient);
    if (!is_like_first || !has_own_arrays(i, blocks)) {
      return PARAMETER_WRONG_FORM;
    }
  }
  return PARAMETER_OK;
}

/** {@inheritdoc} */
enum parameter_status parameter_count_values(const struct parameter_block *blocks, size_t block_count, size_t *value_count_out) {
  if (value_count_out == NULL) {
    return PARAMETER_BAD_ARGUMENT;
  }
  size_t value_count = 0;
  enum parameter_status status = add_counts(blocks, block_count, &value_count);

  // The place may be one of the counts, so nothing is written before they are read.
  *value_count_out = (status == PARAMETER_OK) ? value_count : 0;
  return status;
}

/**
 * Find the block with a name.
 *
 * @param const char *name
 *   The whole name, or NULL.
 * @param const struct parameter_block *blocks
 *   The list, or NULL.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return size_t
 *   The place of the block, or SIZE_MAX when there is none.
 */
static size_t find_block(const char *name, const struct parameter_block *blocks, size_t block_count) {
  if (name == NULL || check_blocks(blocks, block_count) != PARAMETER_OK) {
    return SIZE_MAX;
  }
  for (size_t i = 0; i < block_count; i++) {
    if (strncmp(blocks[i].name, name, PARAMETER_NAME_SIZE) == 0) {
      return i;
    }
  }
  return SIZE_MAX;
}

/** {@inheritdoc} */
bool parameter_has_block(const char *name, const struct parameter_block *blocks, size_t block_count, size_t *place_out) {
  size_t place = find_block(name, blocks, block_count);
  if (place_out != NULL) {
    *place_out = place;
  }
  return place != SIZE_MAX;
}

/** {@inheritdoc} */
bool parameter_are_alike(const struct parameter_block *first, size_t first_count, const struct parameter_block *second, size_t second_count) {
  enum parameter_status first_status = parameter_internal_check_values(first, first_count);
  enum parameter_status second_status = parameter_internal_check_values(second, second_count);
  bool have_values = (first_status == PARAMETER_OK && second_status == PARAMETER_OK);
  if (!have_values || first_count != second_count) {
    return false;
  }
  for (size_t i = 0; i < first_count; i++) {
    int difference = strncmp(first[i].name, second[i].name, PARAMETER_NAME_SIZE);
    if (difference != 0 || first[i].count != second[i].count) {
      return false;
    }
  }
  return true;
}
