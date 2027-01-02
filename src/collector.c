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
 * @file collector.c
 * @brief How a model makes its list: block by block, and part by part with the part's name in
 *   front.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator_size.h>
#include "../include/parameter.h"
#include "list.h"

/**
 * How many characters a number of a part can have, with the space in front of it and the zero.
 */
#define NUMBER_TEXT_SIZE 24

/**
 * Add a text to a name.
 *
 * @param char *name
 *   The name, with room for PARAMETER_NAME_SIZE characters.
 * @param size_t *length
 *   How many characters it has already, without a zero. The ones of the text are added.
 * @param const char *text
 *   The text. Without a zero at its end, it has PARAMETER_NAME_SIZE characters.
 *
 * @return bool
 *   true when the text fits, with a zero behind it.
 */
static bool append_text(char *name, size_t *length, const char *text) {
  size_t room = PARAMETER_NAME_SIZE - *length;
  const char *end = memchr(text, '\0', room);
  if (end == NULL) {
    return false;
  }
  size_t text_length = (size_t)(end - text);
  memcpy(&name[*length], text, text_length + 1);
  *length += text_length;
  return true;
}

/**
 * Tell whether something can still be added to a list.
 *
 * @param const struct parameter_collector *collector
 *   The list that is being filled, or NULL.
 *
 * @return bool
 *   true when nothing went wrong so far.
 */
static bool is_open(const struct parameter_collector *collector) {
  return collector != NULL && collector->status == PARAMETER_OK;
}

/** {@inheritdoc} */
void parameter_collect_block(struct parameter_collector *collector, const struct parameter_block *block) {
  if (!is_open(collector)) {
    return;
  }
  if (block == NULL || !parameter_internal_is_complete(block)) {
    collector->status = PARAMETER_BAD_ARGUMENT;
    return;
  }
  if (collector->blocks != NULL) {
    if (collector->count >= collector->room) {
      collector->status = PARAMETER_WRONG_FORM;
      return;
    }
    collector->blocks[collector->count] = *block;
  }
  collector->count++;
}

/**
 * Write what stands in front of the names of a part.
 *
 * @param const char *name
 *   The name of the part.
 * @param const char *number_text
 *   A space and the number of the part, or an empty text.
 * @param char *prefix_out
 *   Receives the text, PARAMETER_NAME_SIZE characters. It has no zero at its end when it is too
 *   long, so that no name can take it.
 */
static void write_prefix(const char *name, const char *number_text, char *prefix_out) {
  const char *const pieces[] = {name, number_text, ", "};
  size_t length = 0;
  for (size_t i = 0; i < sizeof(pieces) / sizeof(pieces[0]); i++) {
    if (!append_text(prefix_out, &length, pieces[i])) {
      memset(prefix_out, '-', PARAMETER_NAME_SIZE);
      return;
    }
  }
}

/**
 * Begin a part, with a number behind its name or without one.
 *
 * @param const struct parameter_collector *collector
 *   The list that is being filled, or NULL.
 * @param const char *name
 *   The name of the part, or NULL.
 * @param const char *number_text
 *   A space and the number of the part, or an empty text.
 *
 * @return struct parameter_part
 *   The part. Its prefix is empty when it has no name.
 */
static struct parameter_part begin_part(const struct parameter_collector *collector, const char *name, const char *number_text) {
  struct parameter_part part = {.count = 0};
  if (name != NULL && name[0] != '\0') {
    write_prefix(name, number_text, part.prefix);
  }
  if (is_open(collector) && collector->blocks != NULL) {
    part.blocks = &collector->blocks[collector->count];
    part.room = collector->room - collector->count;
  }
  return part;
}

/** {@inheritdoc} */
struct parameter_part parameter_begin_part(const struct parameter_collector *collector, const char *name) {
  return begin_part(collector, name, "");
}

/** {@inheritdoc} */
struct parameter_part parameter_begin_numbered_part(const struct parameter_collector *collector, const char *name, size_t number) {
  char number_text[NUMBER_TEXT_SIZE];
  (void)snprintf(number_text, sizeof(number_text), " %zu", number); // Every number of 64 bits fits.
  return begin_part(collector, name, number_text);
}

/**
 * Put the prefix of a part in front of the names of its blocks.
 *
 * @param const struct parameter_part *part
 *   The part, whose blocks stand in the array already, and whose prefix has its zero.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, or PARAMETER_TOO_LARGE when a name doesn't fit.
 */
static enum parameter_status write_names(const struct parameter_part *part) {
  for (size_t i = 0; i < part->count; i++) {
    char name[PARAMETER_NAME_SIZE];
    memcpy(name, part->prefix, sizeof(name));
    size_t length = strlen(name);
    if (!append_text(name, &length, part->blocks[i].name)) {
      return PARAMETER_TOO_LARGE;
    }
    memcpy(part->blocks[i].name, name, length + 1);
  }
  return PARAMETER_OK;
}

/**
 * Tell whether a part has listed its blocks: with its blocks in the array, or only with their count
 * when there is no array yet.
 *
 * @param const struct parameter_part *part
 *   The part, with its count.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, or what is wrong.
 */
static enum parameter_status check_part(const struct parameter_part *part) {
  if (part->count == 0) {
    return PARAMETER_BAD_ARGUMENT;
  }
  if (part->blocks != NULL && part->count > part->room) {
    return PARAMETER_WRONG_FORM; // Behind the room stands memory of somebody else.
  }
  const char *end = memchr(part->prefix, '\0', sizeof(part->prefix));
  if (end == NULL) {
    return PARAMETER_TOO_LARGE;
  }
  return (end == part->prefix) ? PARAMETER_BAD_ARGUMENT : PARAMETER_OK;
}

/** {@inheritdoc} */
void parameter_end_part(struct parameter_collector *collector, const struct parameter_part *part) {
  if (!is_open(collector)) {
    return;
  }
  if (part == NULL) {
    collector->status = PARAMETER_BAD_ARGUMENT;
    return;
  }
  enum parameter_status status = check_part(part);
  if (status == PARAMETER_OK && part->blocks != NULL) {
    status = write_names(part);
  }
  collector->status = status;
  collector->count += part->count;
}

/** {@inheritdoc} */
void parameter_mark_without_effect(struct parameter_collector *collector, const char *name) {
  if (!is_open(collector) || collector->blocks == NULL) {
    return;
  }
  size_t place;
  if (!parameter_has_block(name, collector->blocks, collector->count, &place)) {
    collector->status = PARAMETER_WRONG_FORM;
    return;
  }
  collector->blocks[place].is_without_effect = true;
}

/**
 * Write the blocks of a model into an array.
 *
 * @param parameter_collect_function collect
 *   The function that lists the parameters of the model.
 * @param void *context
 *   The model.
 * @param struct parameter_block *blocks_out
 *   Receives the blocks.
 * @param size_t block_count
 *   How many there are.
 *
 * @return enum parameter_status
 *   PARAMETER_OK, or what is wrong in the function of the model. Every block is empty then.
 */
static enum parameter_status write_blocks(parameter_collect_function collect, void *context, struct parameter_block *blocks_out, size_t block_count) {
  struct parameter_collector writer = {.blocks = blocks_out, .room = block_count, .status = PARAMETER_OK};
  collect(&writer, context);
  if (writer.status == PARAMETER_OK && writer.count != block_count) {
    writer.status = PARAMETER_WRONG_FORM;
  }
  if (writer.status != PARAMETER_OK) {
    memset(blocks_out, 0, block_count * sizeof(blocks_out[0]));
  }
  return writer.status;
}

/**
 * Fill an array with the list of a model, and say how it ended.
 *
 * @param parameter_collect_function collect
 *   The function that lists the parameters of the model, or NULL.
 * @param void *context
 *   The model, or NULL.
 * @param struct parameter_collector *list
 *   The array and its room. Receives the count of the blocks, which is 0 after a refusal, and the
 *   status.
 */
static void fill_list(parameter_collect_function collect, void *context, struct parameter_collector *list) {
  list->status = PARAMETER_BAD_ARGUMENT;
  bool is_array_missing = (list->blocks == NULL && list->room != 0);
  if (collect == NULL || context == NULL || is_array_missing) {
    return;
  }
  if (!allocator_is_possible(list->room, sizeof(list->blocks[0]))) {
    list->status = PARAMETER_TOO_LARGE;
    return;
  }
  struct parameter_collector counter = {.status = PARAMETER_OK};
  collect(&counter, context);
  if (counter.status != PARAMETER_OK) {
    list->status = counter.status;
    return;
  }
  if (counter.count == 0 || (list->blocks != NULL && counter.count > list->room)) {
    return;
  }
  list->status = (list->blocks == NULL) ? PARAMETER_OK : write_blocks(collect, context, list->blocks, counter.count);
  list->count = (list->status == PARAMETER_OK) ? counter.count : 0;
}

/** {@inheritdoc} */
size_t parameter_fill_list(parameter_collect_function collect, void *context, struct parameter_block *blocks_out, size_t room) {
  struct parameter_collector list = {.blocks = blocks_out, .room = room};
  fill_list(collect, context, &list);
  return list.count;
}

/** {@inheritdoc} */
enum parameter_status parameter_check_collection(parameter_collect_function collect, void *context, struct parameter_block *blocks_out, size_t room) {
  if (blocks_out == NULL) {
    return PARAMETER_BAD_ARGUMENT;
  }
  struct parameter_collector list = {.blocks = blocks_out, .room = room};
  fill_list(collect, context, &list);
  return list.status;
}
