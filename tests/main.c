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
 * @file main.c
 * @brief Run every unit test of libparameter.
 */

#include <stddef.h>
#include <test.h>
#include "collector_unit_tests.h"
#include "gradient_unit_tests.h"
#include "impossible_counts_unit_tests.h"
#include "list_unit_tests.h"
#include "status_unit_tests.h"
#include "values_unit_tests.h"

/**
 * Run every group of tests.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"how a model makes its list", run_collector_unit_tests, NULL},
    {"the questions about a list", run_list_unit_tests, NULL},
    {"the copies of the values", run_values_unit_tests, NULL},
    {"the gradient and its limit", run_gradient_unit_tests, NULL},
    {"counts that no array can have", run_impossible_counts_unit_tests, NULL},
    {"the sentences for the statuses", run_status_unit_tests, NULL},
  };
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
