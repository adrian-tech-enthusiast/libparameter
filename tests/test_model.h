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
 * @file test_model.h
 * @brief A small model for the tests: two layers, each with weights and biases.
 */

#ifndef TEST_MODEL_H
#define TEST_MODEL_H

#include <stddef.h>
#include "../include/parameter.h"

/**
 * The layers of the model, and the numbers of each one.
 */
#define TEST_LAYER_COUNT 2
#define TEST_WEIGHT_COUNT 6
#define TEST_BIAS_COUNT 2

/**
 * The blocks and the values of the whole model.
 */
#define TEST_BLOCK_COUNT 4
#define TEST_VALUE_COUNT 16

/**
 * A layer, which lists its own arrays.
 */
struct test_layer {

  /**
   * The weights.
   *
   * @var double weights[TEST_WEIGHT_COUNT].
   */
  double weights[TEST_WEIGHT_COUNT];

  /**
   * The gradient of the weights.
   *
   * @var double weight_gradient[TEST_WEIGHT_COUNT].
   */
  double weight_gradient[TEST_WEIGHT_COUNT];

  /**
   * The biases.
   *
   * @var double biases[TEST_BIAS_COUNT].
   */
  double biases[TEST_BIAS_COUNT];

  /**
   * The gradient of the biases.
   *
   * @var double bias_gradient[TEST_BIAS_COUNT].
   */
  double bias_gradient[TEST_BIAS_COUNT];
};

/**
 * The model, which lists its layers. Its list stands beside them here, so that each test has both.
 * It points into the model, so nobody copies one.
 */
struct test_model {

  /**
   * The layers.
   *
   * @var struct test_layer layers[TEST_LAYER_COUNT].
   */
  struct test_layer layers[TEST_LAYER_COUNT];

  /**
   * The list: "layer 0, weight" to "layer 1, bias".
   *
   * @var struct parameter_block blocks[TEST_BLOCK_COUNT].
   */
  struct parameter_block blocks[TEST_BLOCK_COUNT];

  /**
   * How many blocks it has.
   *
   * @var size_t block_count.
   */
  size_t block_count;
};

/**
 * List the parameters of a layer: "weight" and "bias".
 *
 * @param struct test_layer *layer
 *   The layer, or NULL.
 * @param struct parameter_block *blocks_out
 *   Receives the blocks.
 * @param size_t room
 *   How many blocks the array has room for.
 *
 * @return size_t
 *   What parameter_fill_list() gives.
 */
size_t test_layer_list_parameters(struct test_layer *layer, struct parameter_block *blocks_out, size_t room);

/**
 * List the parameters of a model: "layer 0, weight" to "layer 1, bias".
 *
 * @param struct test_model *model
 *   The model, or NULL.
 * @param struct parameter_block *blocks_out
 *   Receives the blocks.
 * @param size_t room
 *   How many blocks the array has room for.
 *
 * @return size_t
 *   What parameter_fill_list() gives.
 */
size_t test_model_list_parameters(struct test_model *model, struct parameter_block *blocks_out, size_t room);

/**
 * Set up a model whose values count up from a number, with the gradient 0, and make its list.
 *
 * @param struct test_model *model
 *   The model.
 * @param double first_value
 *   The first weight of the first layer. Each value after it is 1 larger.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, or what the library says about the list.
 */
enum parameter_status test_model_start(struct test_model *model, double first_value);

/**
 * Count the values of a model that don't count up from a number any more.
 *
 * @param const struct test_model *model
 *   The model.
 * @param double first_value
 *   The number.
 *
 * @return size_t
 *   How many there are: 0 when no value has changed since test_model_start().
 */
size_t test_model_count_changes(const struct test_model *model, double first_value);

#endif // TEST_MODEL_H
