//
// Created by nikita on 28.12.2026.
//

#include "editor_session.h"


static void editor_session_move_to(editor_session *this, uint64_t offset);
static void editor_session_move_up(editor_session *this);
static void editor_session_move_down(editor_session *this);
static void editor_session_insert(editor_session *this, char c);
static void editor_session_backspace(editor_session *this);
static void editor_session_delete(editor_session *this);


editor_session_action editor_session_handle_input(editor_session *this, const editor_input input) {
    if (this == nullptr || this->document == nullptr) {
        return EDITOR_SESSION_ACTION_NONE;
    }
    if (input.type == EDITOR_INPUT_NONE) {
        return EDITOR_SESSION_ACTION_NONE;
    }
    if (input.type == EDITOR_INPUT_ESCAPE) {
        if (this->changed && !this->quit_pending) {
            this->quit_pending = true;
        }
        else {
            this->running = false;
        }
        return EDITOR_SESSION_ACTION_NONE;
    }

    this->quit_pending = false;
    if (this->message == EDITOR_SESSION_MESSAGE_SAVED) {
        this->message = EDITOR_SESSION_MESSAGE_NONE;
    }

    switch (input.type) {
        case EDITOR_INPUT_LEFT:
            if (this->cursor > 0) {
                editor_session_move_to(this, this->cursor - 1);
            }
            break;
        case EDITOR_INPUT_RIGHT:
            if (this->cursor < editor_document_length(this->document)) {
                editor_session_move_to(this, this->cursor + 1);
            }
            break;
        case EDITOR_INPUT_UP:
            editor_session_move_up(this);
            break;
        case EDITOR_INPUT_DOWN:
            editor_session_move_down(this);
            break;
        case EDITOR_INPUT_HOME: {
            const editor_line_span line = editor_document_line_span(this->document, this->cursor);
            editor_session_move_to(this, line.start);
            break;
        }
        case EDITOR_INPUT_END: {
            const editor_line_span line = editor_document_line_span(this->document, this->cursor);
            editor_session_move_to(this, line.end);
            break;
        }
        case EDITOR_INPUT_DELETE:
            editor_session_delete(this);
            break;
        case EDITOR_INPUT_PAGE_UP:
            if (this->screen_rows < 2) {
                break;
            }
            for (uint64_t i = 0; i < this->screen_rows - 1; i++) {
                editor_session_move_up(this);
            }
            break;
        case EDITOR_INPUT_PAGE_DOWN:
            if (this->screen_rows < 2) {
                break;
            }
            for (uint64_t i = 0; i < this->screen_rows - 1; i++) {
                editor_session_move_down(this);
            }
            break;
        case EDITOR_INPUT_SAVE:
            return EDITOR_SESSION_ACTION_SAVE;
        case EDITOR_INPUT_BACKSPACE:
            editor_session_backspace(this);
            break;
        case EDITOR_INPUT_CHARACTER:
            editor_session_insert(this, input.character);
            break;
        default:
            break;
    }
    return EDITOR_SESSION_ACTION_NONE;
}
void editor_session_save_finished(editor_session *this, const bool success) {
    if (this == nullptr) {
        return;
    }

    if (success) {
        this->changed = false;
        this->message = EDITOR_SESSION_MESSAGE_SAVED;
    }
    else {
        this->message = EDITOR_SESSION_MESSAGE_SAVE_FAILED;
    }
}
editor_position editor_session_update_view(editor_session *this) {
    if (this == nullptr || this->document == nullptr) {
        return (editor_position){0};
    }

    const editor_line_span line = editor_document_line_span(this->document, this->cursor);
    const editor_position position = {
        .line = editor_document_line_index(this->document, this->cursor),
        .column = this->cursor - line.start,
    };
    if (this->screen_rows < 2 || this->screen_columns == 0) {
        return position;
    }

    const uint64_t text_rows = this->screen_rows - 1;
    if (position.line < this->top_line) {
        this->top_line = position.line;
    }
    else if (position.line >= this->top_line + text_rows) {
        this->top_line = position.line - text_rows + 1;
    }
    if (position.column < this->left_column) {
        this->left_column = position.column;
    }
    else if (position.column >= this->left_column + this->screen_columns) {
        this->left_column = position.column - this->screen_columns + 1;
    }
    return position;
}


static void editor_session_move_to(editor_session *this, const uint64_t offset) {
    this->cursor = offset;
    const editor_line_span line = editor_document_line_span(this->document, offset);
    this->preferred_column = offset - line.start;
}
static void editor_session_move_up(editor_session *this) {
    const editor_line_span line = editor_document_line_span(this->document, this->cursor);
    if (line.start == 0) {
        return;
    }

    const editor_line_span previous = editor_document_line_span(this->document, line.start - 1);
    const uint64_t previous_size = previous.end - previous.start;
    const uint64_t column = this->preferred_column < previous_size ? this->preferred_column : previous_size;
    this->cursor = previous.start + column;
}
static void editor_session_move_down(editor_session *this) {
    const editor_line_span line = editor_document_line_span(this->document, this->cursor);
    if (line.end == editor_document_length(this->document)) {
        return;
    }

    const editor_line_span next = editor_document_line_span(this->document, line.end + 1);
    const uint64_t next_size = next.end - next.start;
    const uint64_t column = this->preferred_column < next_size ? this->preferred_column : next_size;
    this->cursor = next.start + column;
}
static void editor_session_insert(editor_session *this, const char c) {
    if (!editor_document_insert_char(this->document, this->cursor, c)) {
        this->message = EDITOR_SESSION_MESSAGE_DOCUMENT_FULL;
        return;
    }

    this->cursor++;
    this->changed = true;
    this->message = EDITOR_SESSION_MESSAGE_NONE;
    editor_session_move_to(this, this->cursor);
}
static void editor_session_backspace(editor_session *this) {
    if (this->cursor == 0 || !editor_document_delete_char(this->document, this->cursor - 1)) {
        return;
    }

    this->cursor--;
    this->changed = true;
    this->message = EDITOR_SESSION_MESSAGE_NONE;
    editor_session_move_to(this, this->cursor);
}
static void editor_session_delete(editor_session *this) {
    if (!editor_document_delete_char(this->document, this->cursor)) {
        return;
    }

    this->changed = true;
    this->message = EDITOR_SESSION_MESSAGE_NONE;
    editor_session_move_to(this, this->cursor);
}
