//
// Created by nikita on 20.12.2026.
//

#include "editor_document.h"
#include <shared/memory.h>


typedef struct editor_document {
    memory_scope *scope;
    char content[EDITOR_DOCUMENT_CAPACITY];
    uint64_t length;
} editor_document;


editor_document* editor_document_create(memory_scope *scope) {
    editor_document *this = memory_allocate_heaped(scope, sizeof(editor_document));
    if (this == nullptr) {
        return nullptr;
    }

    this->scope = scope;
    this->length = 0;
    this->content[0] = '\0';
    return this;
}
bool editor_document_destroy(editor_document *this) {
    if (this == nullptr) {
        return true;
    }

    memory_scope *scope = this->scope;
    return memory_free_heaped(scope, this);
}


editor_document_load_result editor_document_load(editor_document *this, const void *data, const uint64_t size) {
    if (this == nullptr || (data == nullptr && size > 0)) {
        return EDITOR_DOCUMENT_LOAD_INVALID_ARGUMENT;
    }

    const uint8_t *bytes = data;
    uint64_t normalized_size = 0;
    for (uint64_t i = 0; i < size; i++) {
        const uint8_t c = bytes[i];
        if (c == '\r') {
            if (i + 1 >= size || bytes[i + 1] != '\n') {
                return EDITOR_DOCUMENT_LOAD_INVALID_CHARACTER;
            }
            continue;
        }
        if (c != '\n' && (c < ' ' || c > '~')) {
            return EDITOR_DOCUMENT_LOAD_INVALID_CHARACTER;
        }
        if (normalized_size >= EDITOR_DOCUMENT_MAX_SIZE) {
            return EDITOR_DOCUMENT_LOAD_TOO_LARGE;
        }
        normalized_size++;
    }

    uint64_t output = 0;
    for (uint64_t i = 0; i < size; i++) {
        if (bytes[i] == '\r') {
            continue;
        }
        this->content[output++] = (char)bytes[i];
    }
    this->length = output;
    this->content[output] = '\0';
    return EDITOR_DOCUMENT_LOAD_OK;
}
const char* editor_document_content(const editor_document *this) {
    if (this == nullptr) {
        return nullptr;
    }
    return this->content;
}
uint64_t editor_document_length(const editor_document *this) {
    if (this == nullptr) {
        return 0;
    }
    return this->length;
}


bool editor_document_insert_char(editor_document *this, const uint64_t offset, const char c) {
    if (this == nullptr || offset > this->length || (c != '\n' && (c < ' ' || c > '~')) ||
        this->length >= EDITOR_DOCUMENT_MAX_SIZE) {
        return false;
    }

    memmove(this->content + offset + 1, this->content + offset, this->length - offset);
    this->content[offset] = c;
    this->length++;
    this->content[this->length] = '\0';
    return true;
}
bool editor_document_delete_char(editor_document *this, const uint64_t offset) {
    if (this == nullptr || offset >= this->length) {
        return false;
    }

    memmove(this->content + offset, this->content + offset + 1, this->length - offset - 1);
    this->length--;
    this->content[this->length] = '\0';
    return true;
}


editor_line_span editor_document_line_span(const editor_document *this, uint64_t offset) {
    if (this == nullptr) {
        return (editor_line_span){0};
    }
    if (offset > this->length) {
        offset = this->length;
    }

    editor_line_span span = {.start = offset, .end = offset};
    while (span.start > 0 && this->content[span.start - 1] != '\n') {
        span.start--;
    }
    while (span.end < this->length && this->content[span.end] != '\n') {
        span.end++;
    }
    return span;
}
uint64_t editor_document_line_index(const editor_document *this, uint64_t offset) {
    if (this == nullptr) {
        return 0;
    }
    if (offset > this->length) {
        offset = this->length;
    }

    uint64_t line = 0;
    for (uint64_t i = 0; i < offset; i++) {
        if (this->content[i] == '\n') {
            line++;
        }
    }
    return line;
}
uint64_t editor_document_line_start(const editor_document *this, const uint64_t line) {
    if (this == nullptr) {
        return EDITOR_DOCUMENT_INVALID_OFFSET;
    }
    if (line == 0) {
        return 0;
    }

    uint64_t current_line = 0;
    for (uint64_t i = 0; i < this->length; i++) {
        if (this->content[i] != '\n') {
            continue;
        }
        current_line++;
        if (current_line == line) {
            return i + 1;
        }
    }
    return EDITOR_DOCUMENT_INVALID_OFFSET;
}
