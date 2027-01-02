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
 * @file parameter_status_codes.h
 * @brief Everything that a call can answer, and a sentence for each answer.
 */

#ifndef PARAMETER_STATUS_CODES_H
#define PARAMETER_STATUS_CODES_H

/**
 * How a call ended.
 */
enum parameter_status {

  /**
   * It worked.
   */
  PARAMETER_OK = 0,

  /**
   * The call is wrong: a pointer is NULL, a list has no block, a block has no name, no value or no
   * gradient that the call needs, an array shares a part with the model or is too small for a list,
   * the place for the length of a shortened gradient is one of the model's numbers, or a limit is
   * 0, negative or NaN.
   */
  PARAMETER_BAD_ARGUMENT = 1,

  /**
   * A gradient has a NaN or an infinite number, so it has no length.
   */
  PARAMETER_NOT_FINITE = 2,

  /**
   * Something is too large: a name for its place in the block; or a count of blocks or values, or
   * all values together, for any array. A count that went below 0 is such a one.
   */
  PARAMETER_TOO_LARGE = 3,

  /**
   * The parts don't belong together: two lists have other names or other sizes, an array has
   * another length than all values together, or two blocks have the same name or share a value.
   */
  PARAMETER_WRONG_FORM = 4,
};

/**
 * Give the sentence for a status, for a message of the program.
 *
 * @param enum parameter_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English and with its point. It stays as long as the program. A number that
 *   is no status has a sentence too, so the answer is never NULL.
 */
const char* parameter_status_text(enum parameter_status status);

#endif // PARAMETER_STATUS_CODES_H
