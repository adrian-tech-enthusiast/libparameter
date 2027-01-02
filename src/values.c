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
 * @file values.c
 * @brief Copies of the values: from one model to another one, into one array, and back.
 */

#include <stddef.h>
#include <string.h>
#include <allocator_overlap.h>
#include "../include/parameter.h"
#include "list.h"

/** {@inheritdoc} */
enum parameter_status parameter_copy_values(const struct parameter_copy *copy) {
  if (copy == NULL) {
    return PARAMETER_BAD_ARGUMENT;
  }
  enum parameter_status from_status = parameter_internal_check_values(copy->from, copy->from_count);
  enum parameter_status to_status = parameter_internal_check_values(copy->to, copy->to_count);
  if (from_status != PARAMETER_OK || to_status != PARAMETER_OK) {
    return (from_status != PARAMETER_OK) ? from_status : to_status;
  }
  if (!parameter_are_alike(copy->from, copy->from_count, copy->to, copy->to_count)) {
    return PARAMETER_WRONG_FORM;
  }
  for (size_t i = 0; i < copy->from_count; i++) {
    const struct parameter_block *from = &copy->from[i];
    memmove(copy->to[i].values, from->values, from->count * sizeof(from->values[0]));
  }
  return PARAMETER_OK;
}

/**
 * Tell whether an array has as many values as the list, and shares none with it.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 * @param const double *values
 *   The array.
 * @param size_t value_count
 *   How many values it has.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, or why it can't be used.
 */
static enum parameter_status check_array(const struct parameter_block *blocks, size_t block_count, const double *values, size_t value_count) {
  size_t needed_count;
  enum parameter_status status = parameter_count_values(blocks, block_count, &needed_count);
  if (status != PARAMETER_OK) {
    return status;
  }
  if (values == NULL) {
    return PARAMETER_BAD_ARGUMENT;
  }
  if (value_count != needed_count) {
    return PARAMETER_WRONG_FORM;
  }
  for (size_t i = 0; i < block_count; i++) {
    const struct parameter_block *block = &blocks[i];
    if (allocator_are_overlapping(values, value_count * sizeof(values[0]), block->values, block->count * sizeof(values[0]))) {
      return PARAMETER_BAD_ARGUMENT;
    }
  }
  return PARAMETER_OK;
}

/** {@inheritdoc} */
enum parameter_status parameter_copy_to_array(const struct parameter_block *blocks, size_t block_count, double *values_out, size_t value_count) {
  enum parameter_status status = check_array(blocks, block_count, values_out, value_count);
  if (status != PARAMETER_OK) {
    return status;
  }
  double *place = values_out;
  for (size_t i = 0; i < block_count; i++) {
    const struct parameter_block *block = &blocks[i];
    memcpy(place, block->values, block->count * sizeof(place[0]));
    place += block->count;
  }
  return PARAMETER_OK;
}

/** {@inheritdoc} */
enum parameter_status parameter_copy_from_array(const struct parameter_block *blocks, size_t block_count, const double *values, size_t value_count) {
  enum parameter_status status = check_array(blocks, block_count, values, value_count);
  if (status != PARAMETER_OK) {
    return status;
  }
  const double *place = values;
  for (size_t i = 0; i < block_count; i++) {
    const struct parameter_block *block = &blocks[i];
    memcpy(block->values, place, block->count * sizeof(place[0]));
    place += block->count;
  }
  return PARAMETER_OK;
}
