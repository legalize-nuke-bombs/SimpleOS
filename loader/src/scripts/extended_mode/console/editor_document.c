//
// Created by nikita on 20.12.2026.
//

#include "editor_document.h"
#include <shared/memory.h>
#include <shared/string.h>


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


uint64_t editor_document_lines_num(const editor_document *this) {
    if (this == NULL || this->length == 0) {
        return 0;
    }

    uint64_t lines = 0;
    for (uint64_t i = 0; i < this->length; i++) {
        if (this->content[i] == '\n') {
            lines++;
        }
    }
    if (this->content[this->length - 1] != '\n') {
        lines++;
    }
    return lines;
}


static bool editor_document_line_start(const editor_document *this, const uint64_t line_number, uint64_t *start) {
    if (this == NULL || start == NULL || line_number == 0 || this->length == 0) {
        return false;
    }

    uint64_t current_line = 1;
    uint64_t offset = 0;
    while (current_line < line_number) {
        while (offset < this->length && this->content[offset] != '\n') {
            offset++;
        }
        if (offset == this->length) {
            return false;
        }
        offset++;
        if (offset == this->length) {
            return false;
        }
        current_line++;
    }
    *start = offset;
    return true;
}


bool editor_document_get_line(const editor_document *this, const uint64_t line_number, const char **line, uint64_t *size) {
    if (line == NULL || size == NULL) {
        return false;
    }

    uint64_t start;
    if (!editor_document_line_start(this, line_number, &start)) {
        return false;
    }

    uint64_t end = start;
    while (end < this->length && this->content[end] != '\n') {
        end++;
    }
    *line = this->content + start;
    *size = end - start;
    return true;
}


bool editor_document_set(editor_document *this, const uint64_t line_number, const char *text) {
    if (this == NULL || text == NULL) {
        return false;
    }

    const char *old_line;
    uint64_t old_size;
    if (!editor_document_get_line(this, line_number, &old_line, &old_size)) {
        return false;
    }

    const uint64_t start = (uint64_t)(old_line - this->content);
    const uint64_t text_size = strlen(text);
    if (text_size > EDITOR_DOCUMENT_CAPACITY) {
        return false;
    }
    const uint64_t new_length = this->length - old_size + text_size;
    if (new_length >= EDITOR_DOCUMENT_CAPACITY) {
        return false;
    }

    memmove(this->content + start + text_size, this->content + start + old_size,
            this->length - start - old_size);
    memcpy(this->content + start, text, text_size);
    this->length = new_length;
    this->content[this->length] = '\0';
    return true;
}


bool editor_document_insert(editor_document *this, const uint64_t line_number, const char *text) {
    if (this == NULL || text == NULL) {
        return false;
    }

    const uint64_t lines = editor_document_lines_num(this);
    uint64_t start;
    const char *line;
    uint64_t line_size;
    if (line_number > 0 && line_number <= lines) {
        if (!editor_document_get_line(this, line_number, &line, &line_size)) {
            return false;
        }
        start = (uint64_t)(line - this->content);
    } else if (line_number == lines + 1) {
        start = this->length;
    } else {
        return false;
    }

    const uint64_t prefix_size = start == this->length && this->length > 0 &&
        this->content[this->length - 1] != '\n' ? 1 : 0;
    const uint64_t text_size = strlen(text);
    if (text_size > EDITOR_DOCUMENT_CAPACITY) {
        return false;
    }
    const uint64_t addition = prefix_size + text_size + 1;
    if (this->length + addition >= EDITOR_DOCUMENT_CAPACITY) {
        return false;
    }

    memmove(this->content + start + addition, this->content + start, this->length - start);
    if (prefix_size != 0) {
        this->content[start] = '\n';
    }
    memcpy(this->content + start + prefix_size, text, text_size);
    this->content[start + prefix_size + text_size] = '\n';
    this->length += addition;
    this->content[this->length] = '\0';
    return true;
}


bool editor_document_delete(editor_document *this, const uint64_t line_number) {
    if (this == NULL) {
        return false;
    }

    const char *line;
    uint64_t line_size;
    if (!editor_document_get_line(this, line_number, &line, &line_size)) {
        return false;
    }

    const uint64_t start = (uint64_t)(line - this->content);
    uint64_t end = start + line_size;
    if (end < this->length && this->content[end] == '\n') {
        end++;
    }

    memmove(this->content + start, this->content + end, this->length - end);
    this->length -= end - start;
    this->content[this->length] = '\0';
    return true;
}
