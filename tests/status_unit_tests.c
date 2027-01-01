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
 * @file status_unit_tests.c
 * @brief The tests of the sentences for the statuses.
 */

#include <stddef.h>
#include <stdlib.h>
#include <test.h>
#include "../include/parameter_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status and its sentence.
 */
struct status_test {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum parameter_status status.
   */
  enum parameter_status status;

  /**
   * Its sentence.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Every status, and the numbers right before and behind them, which are none.
 */
static const struct status_test status_tests[] = {
  {"the sentence for PARAMETER_OK", PARAMETER_OK, "It worked."},
  {"the sentence for PARAMETER_BAD_ARGUMENT", PARAMETER_BAD_ARGUMENT, "The call is wrong: something is missing, a limit isn't above 0, or an array belongs to the model."},
  {"the sentence for PARAMETER_NOT_FINITE", PARAMETER_NOT_FINITE, "The gradient has a NaN or an infinite number."},
  {"the sentence for PARAMETER_TOO_LARGE", PARAMETER_TOO_LARGE, "Something is too large: a name, or all values together."},
  {"the sentence for PARAMETER_WRONG_FORM", PARAMETER_WRONG_FORM, "The parts don't belong together: other names, other sizes, or a value in two blocks."},
  {"the sentence for the number behind them", (enum parameter_status)(PARAMETER_WRONG_FORM + 1), "This number is no status of libparameter."},
  {"the sentence for the number before them", (enum parameter_status)-1, "This number is no status of libparameter."},
};

/** {@inheritdoc} */
int run_status_unit_tests(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(status_tests) / sizeof(status_tests[0]); i++) {
    const char *text = parameter_status_text(status_tests[i].status);
    failure_count += unit_test_text(status_tests[i].name, text, status_tests[i].expected);
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
