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
 * @file status_codes.c
 * @brief The sentences for the answers of the library.
 */

#include "../include/parameter_status_codes.h"

/** {@inheritdoc} */
const char* parameter_status_text(enum parameter_status status) {
  switch (status) {
    case PARAMETER_OK:
      return "It worked.";
    case PARAMETER_BAD_ARGUMENT:
      return "The call is wrong: something is missing, a limit isn't above 0, or an array or the place for a number belongs to the model.";
    case PARAMETER_NOT_FINITE:
      return "The gradient has a NaN or an infinite number.";
    case PARAMETER_TOO_LARGE:
      return "Something is too large: a name, a count, or all values together.";
    case PARAMETER_WRONG_FORM:
      return "The parts don't belong together: other names, other sizes, or a value in two blocks.";
    default:
      return "This number is no status of libparameter.";
  }
}
