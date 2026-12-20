//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_EDITOR_DOCUMENT_H
#define SIMPLEOS_EDITOR_DOCUMENT_H

#include <shared/types.h>

#define EDITOR_DOCUMENT_CAPACITY (64 * 1024)

typedef struct {
    char content[EDITOR_DOCUMENT_CAPACITY];
    uint64_t length;
} editor_document;

void editor_document_init(editor_document *this);
bool editor_document_assign(editor_document *this, const void *data, uint64_t size);
uint64_t editor_document_lines_num(const editor_document *this);
bool editor_document_get_line(const editor_document *this, uint64_t line_number, const char **line, uint64_t *size);
bool editor_document_set(editor_document *this, uint64_t line_number, const char *text);
bool editor_document_insert(editor_document *this, uint64_t line_number, const char *text);
bool editor_document_delete(editor_document *this, uint64_t line_number);

#endif //SIMPLEOS_EDITOR_DOCUMENT_H
