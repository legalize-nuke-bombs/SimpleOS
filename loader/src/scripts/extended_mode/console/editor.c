//
// Created by nikita on 20.12.2026.
//

#include "editor.h"
#include "editor_document.h"
#include "editor_session.h"
#include "modules/disk.h"
#include "modules/keyboard.h"
#include "modules/memory.h"
#include "modules/printer.h"
#include <shared/string.h>


#define EDITOR_CTRL_S 0x13
#define EDITOR_ESCAPE 0x1B
#define EDITOR_STATUS_SUFFIX " Ctrl+S save | Esc quit | "
#define EDITOR_STATUS_SIZE (DISK_FILE_NAME_CAPACITY + sizeof(EDITOR_STATUS_SUFFIX))


static bool editor_load(editor_document *document, const char16_t *file_name);
static void editor_execute_session(editor_session *session, const char16_t *file_name);
static void editor_save(editor_session *session, const char16_t *file_name);
static editor_input editor_input_from_efi(EFI_INPUT_KEY key);
static void editor_render(editor_session *session, const char16_t *file_name);
static void editor_render_status(const editor_session *session, const char16_t *file_name);
static void editor_print_document_load_error(editor_document_load_result result);
static void editor_print_read_error(const char16_t *file_name, EFI_STATUS status);
static const char* editor_disk_error_message(EFI_STATUS status);


void editor_open(const char16_t *file_name) {
    if (file_name == nullptr) {
        printer_printf("Invalid file name.\n");
        return;
    }
    uint64_t length = 0;
    while (length < DISK_FILE_NAME_CAPACITY && file_name[length] != u'\0') {
        length++;
    }
    if (length == DISK_FILE_NAME_CAPACITY) {
        printer_printf("Invalid file name.\n");
        return;
    }

    uint64_t screen_columns;
    uint64_t screen_rows;
    if (!printer_get_size(&screen_columns, &screen_rows) || screen_columns == 0 || screen_rows < 2) {
        printer_printf("The screen is too small for the editor.\n");
        return;
    }

    editor_document *document = editor_document_create(&memory_loader);
    if (document == nullptr) {
        printer_printf("Not enough memory for the editor document.\n");
        return;
    }

    if (editor_load(document, file_name)) {
        editor_session session = {
            .document = document,
            .running = true,
            .screen_columns = screen_columns,
            .screen_rows = screen_rows,
        };
        editor_execute_session(&session, file_name);
    }
    if (!editor_document_destroy(document)) {
        printer_printf("Failed to release editor document.\n");
    }
}


static bool editor_load(editor_document *document, const char16_t *file_name) {
    void *data = nullptr;
    uint64_t size = 0;
    EFI_STATUS status = disk_file_get_size(file_name, &size);
    if (status == EFI_NOT_FOUND) {
        return editor_document_load(document, nullptr, 0) == EDITOR_DOCUMENT_LOAD_OK;
    }
    if (!EFI_ERROR(status) && size >= EDITOR_DOCUMENT_CAPACITY) {
        printer_printf("File must be smaller than 64 KiB.\n");
        return false;
    }
    if (!EFI_ERROR(status) && size > 0) {
        data = memory_allocate_heaped(&memory_loader, size);
        if (data == nullptr) {
            status = EFI_OUT_OF_RESOURCES;
        }
    }
    if (!EFI_ERROR(status)) {
        const uint64_t capacity = size;
        status = disk_file_read(file_name, data, capacity, &size);
    }
    if (EFI_ERROR(status)) {
        if (data && !memory_free_heaped(&memory_loader, data)) {
            printer_printf("Failed to release file buffer.\n");
        }
        editor_print_read_error(file_name, status);
        return false;
    }

    const editor_document_load_result result = editor_document_load(document, data, size);
    bool released = true;
    if (data) {
        released = memory_free_heaped(&memory_loader, data);
    }
    if (result != EDITOR_DOCUMENT_LOAD_OK) {
        editor_print_document_load_error(result);
    }
    if (!released) {
        printer_printf("Failed to release file buffer.\n");
    }
    return result == EDITOR_DOCUMENT_LOAD_OK && released;
}
static void editor_execute_session(editor_session *session, const char16_t *file_name) {
    printer_clear();
    editor_render(session, file_name);
    bool input_failed = false;
    while (session->running) {
        EFI_INPUT_KEY key;
        if (EFI_ERROR(keyboard_wait_for_key(&key))) {
            input_failed = true;
            break;
        }

        const editor_input input = editor_input_from_efi(key);
        const editor_session_action action = editor_session_handle_input(session, input);
        if (action == EDITOR_SESSION_ACTION_SAVE) {
            editor_save(session, file_name);
        }
        if (session->running) {
            editor_render(session, file_name);
        }
    }
    printer_clear();
    printer_set_cursor_visible(true);
    if (input_failed) {
        printer_printf("Keyboard input failed.\n");
    }
}
static void editor_save(editor_session *session, const char16_t *file_name) {
    const EFI_STATUS status = disk_file_write(
        file_name,
        editor_document_content(session->document),
        editor_document_length(session->document)
    );
    editor_session_save_finished(session, !EFI_ERROR(status));
}
static editor_input editor_input_from_efi(const EFI_INPUT_KEY key) {
    if (key.ScanCode == SCAN_ESC || key.UnicodeChar == EDITOR_ESCAPE) {
        return (editor_input){.type = EDITOR_INPUT_ESCAPE};
    }

    switch (key.ScanCode) {
        case SCAN_LEFT:
            return (editor_input){.type = EDITOR_INPUT_LEFT};
        case SCAN_RIGHT:
            return (editor_input){.type = EDITOR_INPUT_RIGHT};
        case SCAN_UP:
            return (editor_input){.type = EDITOR_INPUT_UP};
        case SCAN_DOWN:
            return (editor_input){.type = EDITOR_INPUT_DOWN};
        case SCAN_HOME:
            return (editor_input){.type = EDITOR_INPUT_HOME};
        case SCAN_END:
            return (editor_input){.type = EDITOR_INPUT_END};
        case SCAN_DELETE:
            return (editor_input){.type = EDITOR_INPUT_DELETE};
        case SCAN_PAGE_UP:
            return (editor_input){.type = EDITOR_INPUT_PAGE_UP};
        case SCAN_PAGE_DOWN:
            return (editor_input){.type = EDITOR_INPUT_PAGE_DOWN};
        default:
            break;
    }
    if (key.ScanCode != SCAN_NULL) {
        return (editor_input){0};
    }

    if (key.UnicodeChar == EDITOR_CTRL_S) {
        return (editor_input){.type = EDITOR_INPUT_SAVE};
    }
    if (key.UnicodeChar == u'\b') {
        return (editor_input){.type = EDITOR_INPUT_BACKSPACE};
    }
    if (key.UnicodeChar == u'\r' || key.UnicodeChar == u'\n') {
        return (editor_input){.type = EDITOR_INPUT_CHARACTER, .character = '\n'};
    }
    if (key.UnicodeChar >= u' ' && key.UnicodeChar <= u'~') {
        return (editor_input){.type = EDITOR_INPUT_CHARACTER, .character = (char)key.UnicodeChar};
    }
    return (editor_input){0};
}


static void editor_render(editor_session *session, const char16_t *file_name) {
    const editor_position position = editor_session_update_view(session);
    const uint64_t text_rows = session->screen_rows - 1;
    const char *content = editor_document_content(session->document);
    const uint64_t length = editor_document_length(session->document);

    printer_set_cursor_visible(false);
    uint64_t line_offset = editor_document_line_start(session->document, session->top_line);
    bool has_line = line_offset != EDITOR_DOCUMENT_INVALID_OFFSET;
    for (uint64_t row = 0; row < text_rows; row++) {
        printer_set_cursor_position(0, row);
        uint64_t current_end = line_offset;
        if (has_line) {
            while (current_end < length && content[current_end] != '\n') {
                current_end++;
            }
        }

        const uint64_t line_size = has_line ? current_end - line_offset : 0;
        for (uint64_t column = 0; column < session->screen_columns; column++) {
            const uint64_t document_column = session->left_column + column;
            char c = ' ';
            if (has_line && document_column < line_size) {
                c = content[line_offset + document_column];
                if (c < ' ' || c > '~') {
                    c = '?';
                }
            }
            printer_put_char(c);
        }

        if (has_line) {
            if (current_end == length) {
                has_line = false;
            }
            else {
                line_offset = current_end + 1;
            }
        }
    }

    editor_render_status(session, file_name);
    printer_set_cursor_position(
        position.column - session->left_column,
        position.line - session->top_line
    );
    printer_set_cursor_visible(true);
}
static void editor_render_status(const editor_session *session, const char16_t *file_name) {
    char status[EDITOR_STATUS_SIZE];
    const char *message = nullptr;
    if (session->quit_pending) {
        message = "Unsaved changes. Press Esc again to quit.";
    }
    else {
        switch (session->message) {
            case EDITOR_SESSION_MESSAGE_SAVED:
                message = "Saved.";
                break;
            case EDITOR_SESSION_MESSAGE_SAVE_FAILED:
                message = "Failed to save file.";
                break;
            case EDITOR_SESSION_MESSAGE_DOCUMENT_FULL:
                message = "Not enough space in the editor buffer.";
                break;
            default:
                break;
        }
    }

    if (message) {
        snprintf(status, sizeof(status), "%s", message);
    }
    else {
        char ascii_file_name[DISK_FILE_NAME_CAPACITY];
        if (!string16_to_ascii(file_name, ascii_file_name, sizeof(ascii_file_name))) {
            snprintf(status, sizeof(status), "Invalid file name.");
        }
        else {
            snprintf(
                status,
                sizeof(status),
                "%c%s%s",
                session->changed ? '*' : ' ',
                EDITOR_STATUS_SUFFIX,
                ascii_file_name
            );
        }
    }

    printer_set_cursor_position(0, session->screen_rows - 1);
    const uint64_t width = session->screen_columns - 1;
    const uint64_t length = strlen(status);
    for (uint64_t i = 0; i < width; i++) {
        printer_put_char(i < length ? status[i] : ' ');
    }
}
static void editor_print_document_load_error(const editor_document_load_result result) {
    switch (result) {
        case EDITOR_DOCUMENT_LOAD_TOO_LARGE:
            printer_printf("File must be smaller than 64 KiB.\n");
            break;
        case EDITOR_DOCUMENT_LOAD_INVALID_CHARACTER:
            printer_printf("File must contain printable ASCII with LF or CRLF line endings.\n");
            break;
        default:
            printer_printf("Failed to load file into the editor.\n");
            break;
    }
}
static void editor_print_read_error(const char16_t *file_name, const EFI_STATUS status) {
    const char *message = editor_disk_error_message(status);
    if (message) {
        printer_printf("%s: ", message);
    }
    else {
        printer_printf("Failed to read file, status=0x%llX: ", (unsigned long long)status);
    }
    printer_printw(file_name);
    printer_put_char('\n');
}
static const char* editor_disk_error_message(const EFI_STATUS status) {
    switch (status) {
        case EFI_NOT_FOUND:
            return "File not found";
        case EFI_UNSUPPORTED:
            return "Not a regular file";
        case EFI_INVALID_PARAMETER:
            return "Invalid file name";
        case EFI_ACCESS_DENIED:
            return "Access denied";
        case EFI_OUT_OF_RESOURCES:
            return "Out of memory";
        case EFI_NOT_STARTED:
            return "Disk is unavailable";
        case EFI_BUFFER_TOO_SMALL:
            return "File changed while being read";
        case EFI_DEVICE_ERROR:
            return "Disk I/O error";
        case EFI_VOLUME_CORRUPTED:
            return "Filesystem data is corrupted";
        default:
            return nullptr;
    }
}
