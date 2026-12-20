//
// Created by nikita on 20.12.2026.
//

#include "editor_document.h"
#include <shared/memory.h>


void editor_document_init(editor_document *this) {
    if (this == NULL) {
        return;
    }
    this->length = 0;
    this->content[0] = '\0';
}


bool editor_document_assign(editor_document *this, const void *data, const uint64_t size) {
    if (this == NULL || (data == NULL && size != 0) || size >= EDITOR_DOCUMENT_CAPACITY) {
        return false;
    }

    const uint8_t *bytes = data;
    editor_document_init(this);
    for (uint64_t i = 0; i < size; i++) {
        if (bytes[i] == 0) {
            editor_document_init(this);
            return false;
        }
        if (bytes[i] == '\r' && i + 1 < size && bytes[i + 1] == '\n') {
            continue;
        }
        this->content[this->length++] = (char)bytes[i];
    }
    this->content[this->length] = '\0';
    return true;
}


bool editor_document_insert_char(editor_document *this, const uint64_t offset, const char c) {
    if (this == NULL || offset > this->length || c == '\0' ||
        this->length + 1 >= EDITOR_DOCUMENT_CAPACITY) {
        return false;
    }

    memmove(this->content + offset + 1, this->content + offset, this->length - offset);
    this->content[offset] = c;
    this->length++;
    this->content[this->length] = '\0';
    return true;
}


bool editor_document_delete_char(editor_document *this, const uint64_t offset) {
    if (this == NULL || offset >= this->length) {
        return false;
    }

    memmove(this->content + offset, this->content + offset + 1, this->length - offset - 1);
    this->length--;
    this->content[this->length] = '\0';
    return true;
}


bool editor_document_line_bounds(const editor_document *this, const uint64_t offset, uint64_t *start, uint64_t *end) {
    if (this == NULL || start == NULL || end == NULL || offset > this->length) {
        return false;
    }

    *start = offset;
    while (*start > 0 && this->content[*start - 1] != '\n') {
        (*start)--;
    }

    *end = offset;
    while (*end < this->length && this->content[*end] != '\n') {
        (*end)++;
    }
    return true;
}
