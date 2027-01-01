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
 * @file test_model.c
 * @brief A small model for the tests: two layers, each with weights and biases.
 */

#include <stdbool.h>
#include <stddef.h>
#include "../include/parameter.h"
#include "test_model.h"

/**
 * Add the arrays of a layer to a list.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   The layer.
 */
static void collect_layer(struct parameter_collector *collector, void *context) {
  struct test_layer *layer = context;
  const struct parameter_block weight = {.name = "weight", .values = &layer->weights[0], .gradient = &layer->weight_gradient[0], .count = TEST_WEIGHT_COUNT, .takes_decay = true};
  const struct parameter_block bias = {.name = "bias", .values = &layer->biases[0], .gradient = &layer->bias_gradient[0], .count = TEST_BIAS_COUNT};
  parameter_collect_block(collector, &weight);
  parameter_collect_block(collector, &bias);
}

/** {@inheritdoc} */
size_t test_layer_list_parameters(struct test_layer *layer, struct parameter_block *blocks_out, size_t room) {
  return parameter_fill_list(collect_layer, layer, blocks_out, room);
}

/**
 * Add the layers of a model to a list.
 *
 * @param struct parameter_collector *collector
 *   The list.
 * @param void *context
 *   The model.
 */
static void collect_model(struct parameter_collector *collector, void *context) {
  struct test_model *model = context;
  for (size_t i = 0; i < TEST_LAYER_COUNT; i++) {
    struct parameter_part part = parameter_begin_numbered_part(collector, "layer", i);
    part.count = test_layer_list_parameters(&model->layers[i], part.blocks, part.room);
    parameter_end_part(collector, &part);
  }
}

/** {@inheritdoc} */
size_t test_model_list_parameters(struct test_model *model, struct parameter_block *blocks_out, size_t room) {
  return parameter_fill_list(collect_model, model, blocks_out, room);
}

/** {@inheritdoc} */
enum parameter_status test_model_start(struct test_model *model, double first_value) {
  *model = (struct test_model){.block_count = 0};
  double value = first_value;
  for (size_t i = 0; i < TEST_LAYER_COUNT; i++) {
    struct test_layer *layer = &model->layers[i];
    for (size_t j = 0; j < TEST_WEIGHT_COUNT; j++) {
      layer->weights[j] = value;
      value += 1.0;
    }
    for (size_t j = 0; j < TEST_BIAS_COUNT; j++) {
      layer->biases[j] = value;
      value += 1.0;
    }
  }
  model->block_count = test_model_list_parameters(model, model->blocks, TEST_BLOCK_COUNT);
  return parameter_check_collection(collect_model, model, model->blocks, TEST_BLOCK_COUNT);
}

/** {@inheritdoc} */
size_t test_model_count_changes(const struct test_model *model, double first_value) {
  size_t change_count = 0;
  double value = first_value;
  for (size_t i = 0; i < TEST_LAYER_COUNT; i++) {
    for (size_t j = 0; j < TEST_WEIGHT_COUNT; j++) {
      change_count += (model->layers[i].weights[j] == value) ? 0 : 1;
      value += 1.0;
    }
    for (size_t j = 0; j < TEST_BIAS_COUNT; j++) {
      change_count += (model->layers[i].biases[j] == value) ? 0 : 1;
      value += 1.0;
    }
  }
  return change_count;
}
