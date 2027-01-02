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
 * @file gradient.c
 * @brief The gradient of a whole model: its length, and a limit for it.
 *
 * Every number is divided by the largest one before it is squared, so that no square overflows.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <num_array.h>
#include "../include/parameter.h"
#include "list.h"

/**
 * The length of a gradient in two parts, whose product is the length. The product can be infinite
 * when both parts are finite.
 */
struct gradient_size {

  /**
   * How far the number that is the furthest from 0 is away from it.
   *
   * @var double largest.
   */
  double largest;

  /**
   * The length in units of that number: at least 1, or 0 when every number is 0.
   *
   * @var double relative_length.
   */
  double relative_length;
};

/**
 * Find how far the number of a gradient that is the furthest from 0 is away from it.
 *
 * @param const struct parameter_block *blocks
 *   The list, with a gradient in each block.
 * @param size_t block_count
 *   How many blocks it has.
 * @param double *largest_out
 *   Receives the size of that number.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, or PARAMETER_NOT_FINITE.
 */
static enum parameter_status find_largest_size(const struct parameter_block *blocks, size_t block_count, double *largest_out) {
  double largest = 0.0;
  for (size_t i = 0; i < block_count; i++) {
    const struct parameter_block *block = &blocks[i];
    double size = num_largest_magnitude(block->gradient, block->count);
    if (!isfinite(size)) {
      return PARAMETER_NOT_FINITE;
    }
    largest = (size > largest) ? size : largest;
  }
  *largest_out = largest;
  return PARAMETER_OK;
}

/**
 * Compute the length of a gradient, in units of its largest number.
 *
 * @param const struct parameter_block *blocks
 *   The list, with a gradient in each block.
 * @param size_t block_count
 *   How many blocks it has.
 * @param double largest
 *   The size of the largest number, not 0.
 *
 * @return double
 *   The length, at least 1.
 */
static double compute_relative_length(const struct parameter_block *blocks, size_t block_count, double largest) {
  double square_sum = 0.0;
  for (size_t i = 0; i < block_count; i++) {
    const struct parameter_block *block = &blocks[i];
    for (size_t j = 0; j < block->count; j++) {
      double share = block->gradient[j] / largest;
      square_sum += share * share;
    }
  }
  return sqrt(square_sum);
}

/**
 * Measure a gradient: its largest number, and its length in units of that one.
 *
 * @param const struct parameter_block *blocks
 *   The list, or NULL.
 * @param size_t block_count
 *   How many blocks it has.
 * @param struct gradient_size *size_out
 *   Receives the two numbers, on success only.
 *
 * @return enum parameter_status
 *   PARAMETER_OK; PARAMETER_BAD_ARGUMENT for a list without a gradient; PARAMETER_TOO_LARGE; or
 *   PARAMETER_NOT_FINITE.
 */
static enum parameter_status measure(const struct parameter_block *blocks, size_t block_count, struct gradient_size *size_out) {
  enum parameter_status status = parameter_internal_check_gradient(blocks, block_count);
  if (status != PARAMETER_OK) {
    return status;
  }
  double largest;
  status = find_largest_size(blocks, block_count, &largest);
  if (status != PARAMETER_OK) {
    return status;
  }

  // Nothing can be divided by 0, and a gradient of zeros has the length 0.
  size_out->relative_length = (largest == 0.0) ? 0.0 : compute_relative_length(blocks, block_count, largest);
  size_out->largest = largest;
  return PARAMETER_OK;
}

/**
 * Give each number of a gradient its share of the limit.
 *
 * @param const struct parameter_block *blocks
 *   The list, with a gradient in each block.
 * @param size_t block_count
 *   How many blocks it has.
 * @param double largest
 *   The size of the largest number.
 * @param double scale
 *   The new size of that number.
 */
static void shorten(const struct parameter_block *blocks, size_t block_count, double largest, double scale) {
  for (size_t i = 0; i < block_count; i++) {
    const struct parameter_block *block = &blocks[i];
    num_divide(largest, block->gradient, block->gradient, block->count);
    num_scale(scale, block->gradient, block->gradient, block->count);
  }
}

/** {@inheritdoc} */
enum parameter_status parameter_clear_gradient(const struct parameter_block *blocks, size_t block_count) {
  enum parameter_status status = parameter_internal_check_gradient(blocks, block_count);
  if (status != PARAMETER_OK) {
    return status;
  }
  for (size_t i = 0; i < block_count; i++) {
    const struct parameter_block *block = &blocks[i];
    num_clear(block->gradient, block->count);
  }
  return PARAMETER_OK;
}

/** {@inheritdoc} */
enum parameter_status parameter_measure_gradient(const struct parameter_block *blocks, size_t block_count, double *length_out) {
  if (length_out == NULL) {
    return PARAMETER_BAD_ARGUMENT;
  }
  struct gradient_size size;
  enum parameter_status status = measure(blocks, block_count, &size);
  *length_out = (status == PARAMETER_OK) ? size.largest * size.relative_length : (double)NAN;
  return status;
}

/**
 * Make a gradient shorter when it is longer than a limit.
 *
 * @param const struct parameter_block *blocks
 *   The list, with a gradient in each block.
 * @param size_t block_count
 *   How many blocks it has.
 * @param double limit
 *   The largest length.
 * @param double *length_out
 *   Receives the length from before. After a refusal it is as it was.
 *
 * @return enum parameter_status
 *   What parameter_limit_gradient() says.
 */
static enum parameter_status limit_gradient(const struct parameter_block *blocks, size_t block_count, double limit, double *length_out) {
  // A NaN isn't above 0 either.
  bool is_limit = (limit > 0.0);
  if (!is_limit) {
    return PARAMETER_BAD_ARGUMENT;
  }
  struct gradient_size size;
  enum parameter_status status = measure(blocks, block_count, &size);
  if (status != PARAMETER_OK) {
    return status;
  }
  double length = size.largest * size.relative_length;
  if (length > limit) {
    shorten(blocks, block_count, size.largest, limit / size.relative_length);
  }
  *length_out = length;
  return PARAMETER_OK;
}

/** {@inheritdoc} */
enum parameter_status parameter_limit_gradient(const struct parameter_block *blocks, size_t block_count, double limit, double *length_out) {
  if (parameter_internal_has_number(length_out, blocks, block_count)) {
    return PARAMETER_BAD_ARGUMENT;
  }
  double length = (double)NAN;
  enum parameter_status status = limit_gradient(blocks, block_count, limit, &length);
  if (length_out != NULL) {
    *length_out = length;
  }
  return status;
}
