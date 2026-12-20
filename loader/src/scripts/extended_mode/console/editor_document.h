//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_EDITOR_DOCUMENT_H
#define SIMPLEOS_EDITOR_DOCUMENT_H

#include "text_file.h"
#include <shared/types.h>

#define EDITOR_DOCUMENT_CAPACITY TEXT_FILE_CAPACITY

typedef struct {
    char content[EDITOR_DOCUMENT_CAPACITY];
    uint64_t length;
} editor_document;

void editor_document_init(editor_document *this);
bool editor_document_assign(editor_document *this, const void *data, uint64_t size);
bool editor_document_insert_char(editor_document *this, uint64_t offset, char c);
bool editor_document_delete_char(editor_document *this, uint64_t offset);
bool editor_document_line_bounds(const editor_document *this, uint64_t offset, uint64_t *start, uint64_t *end);

#endif //SIMPLEOS_EDITOR_DOCUMENT_H
