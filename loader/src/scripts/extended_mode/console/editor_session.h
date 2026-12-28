//
// Created by nikita on 28.12.2026.
//

#pragma once

#include "editor_document.h"
#include <shared/types.h>


typedef enum editor_input_type {
    EDITOR_INPUT_NONE,
    EDITOR_INPUT_LEFT,
    EDITOR_INPUT_RIGHT,
    EDITOR_INPUT_UP,
    EDITOR_INPUT_DOWN,
    EDITOR_INPUT_HOME,
    EDITOR_INPUT_END,
    EDITOR_INPUT_DELETE,
    EDITOR_INPUT_PAGE_UP,
    EDITOR_INPUT_PAGE_DOWN,
    EDITOR_INPUT_SAVE,
    EDITOR_INPUT_BACKSPACE,
    EDITOR_INPUT_ESCAPE,
    EDITOR_INPUT_CHARACTER,
} editor_input_type;

typedef struct editor_input {
    editor_input_type type;
    char character;
} editor_input;

typedef enum editor_session_action {
    EDITOR_SESSION_ACTION_NONE,
    EDITOR_SESSION_ACTION_SAVE,
} editor_session_action;

typedef enum editor_session_message {
    EDITOR_SESSION_MESSAGE_NONE,
    EDITOR_SESSION_MESSAGE_SAVED,
    EDITOR_SESSION_MESSAGE_SAVE_FAILED,
    EDITOR_SESSION_MESSAGE_DOCUMENT_FULL,
} editor_session_message;

typedef struct editor_position {
    uint64_t line;
    uint64_t column;
} editor_position;

typedef struct editor_session {
    editor_document *document;
    bool running;
    bool changed;
    bool quit_pending;
    uint64_t cursor;
    uint64_t preferred_column;
    uint64_t top_line;
    uint64_t left_column;
    uint64_t screen_columns;
    uint64_t screen_rows;
    editor_session_message message;
} editor_session;

editor_session_action editor_session_handle_input(editor_session *this, editor_input input);
void editor_session_save_finished(editor_session *this, bool success);
editor_position editor_session_update_view(editor_session *this);
