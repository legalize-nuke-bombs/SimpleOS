//
// Created by nikita on 20.12.2026.
//

#pragma once

#include "modules/memory.h"
#include <shared/types.h>
#include <stdint.h>

#define EDITOR_DOCUMENT_CAPACITY (64 * 1024)
#define EDITOR_DOCUMENT_MAX_SIZE (EDITOR_DOCUMENT_CAPACITY - 1)
#define EDITOR_DOCUMENT_INVALID_OFFSET UINT64_MAX

typedef struct editor_document editor_document;

typedef enum editor_document_load_result {
    EDITOR_DOCUMENT_LOAD_OK,
    EDITOR_DOCUMENT_LOAD_INVALID_ARGUMENT,
    EDITOR_DOCUMENT_LOAD_TOO_LARGE,
    EDITOR_DOCUMENT_LOAD_INVALID_CHARACTER,
} editor_document_load_result;

typedef struct editor_line_span {
    uint64_t start;
    uint64_t end;
} editor_line_span;

editor_document* editor_document_create(memory_scope *scope);
bool editor_document_destroy(editor_document *this);

editor_document_load_result editor_document_load(editor_document *this, const void *data, uint64_t size);
const char* editor_document_content(const editor_document *this);
uint64_t editor_document_length(const editor_document *this);

bool editor_document_insert_char(editor_document *this, uint64_t offset, char c);
bool editor_document_delete_char(editor_document *this, uint64_t offset);

editor_line_span editor_document_line_span(const editor_document *this, uint64_t offset);
uint64_t editor_document_line_index(const editor_document *this, uint64_t offset);
uint64_t editor_document_line_start(const editor_document *this, uint64_t line);
