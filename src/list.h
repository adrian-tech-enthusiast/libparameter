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
 * @file list.h
 * @brief What each function of the library asks about a list before it starts.
 */

#ifndef LIST_H
#define LIST_H

#include <stdbool.h>
#include "../include/parameter.h"

/**
 * Tell whether a list has blocks, each one with its values, and no more than an array can have.
 *
 * @param const struct parameter_block *blocks
 *   The list, or NULL.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   PARAMETER_OK; PARAMETER_BAD_ARGUMENT when something is missing; or PARAMETER_TOO_LARGE.
 */
enum parameter_status parameter_internal_check_values(const struct parameter_block *blocks, size_t block_count);

/**
 * Tell whether a list has blocks, each one with its gradient, and no more than an array can have.
 *
 * @param const struct parameter_block *blocks
 *   The list, or NULL.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum parameter_status
 *   PARAMETER_OK; PARAMETER_BAD_ARGUMENT when something is missing; or PARAMETER_TOO_LARGE.
 */
enum parameter_status parameter_internal_check_gradient(const struct parameter_block *blocks, size_t block_count);

/**
 * Tell whether a place is that of one of the model's numbers: of a value or of a gradient.
 *
 * @param const double *place
 *   The place, or NULL, which is none.
 * @param const struct parameter_block *blocks
 *   The list, or NULL.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return bool
 *   true when it is; false also for a list that can't be read.
 */
bool parameter_internal_has_number(const double *place, const struct parameter_block *blocks, size_t block_count);

/**
 * Tell whether a block has a name with an end, and values.
 *
 * @param const struct parameter_block *block
 *   The block.
 *
 * @return bool
 *   true when nothing is missing.
 */
bool parameter_internal_is_complete(const struct parameter_block *block);

#endif // LIST_H
