//
// Created by nikita on 20.12.2026.
//

#include "editor.h"
#include "editor_document.h"
#include "modules/disk.h"
#include "modules/keyboard.h"
#include "modules/memory.h"
#include "modules/printer.h"
#include <shared/string.h>


#define EDITOR_STATUS_SIZE (DISK_FILE_NAME_CAPACITY + 128)


static struct {
    bool running;
    bool changed;
    bool quit_pending;
    char16_t file_name[DISK_FILE_NAME_CAPACITY];
    editor_document document;
    uint64_t cursor;
    uint64_t preferred_column;
    uint64_t top_line;
    uint64_t left_column;
    uint64_t screen_columns;
    uint64_t screen_rows;
    const char *message;
} editor;


static bool editor_load() {
    void *data = NULL;
    uint64_t size = 0;
    EFI_STATUS status = disk_file_get_size(editor.file_name, &size);
    if (status == EFI_NOT_FOUND) {
        editor_document_init(&editor.document);
        return true;
    }
    if (!EFI_ERROR(status) && size >= TEXT_FILE_CAPACITY) {
        printer_printf("File must be plain text smaller than 64 KiB.\n");
        return false;
    }
    if (!EFI_ERROR(status) && size > 0) {
        data = memory_allocate_heaped(&memory_loader, size);
        if (data == NULL) {
            status = EFI_OUT_OF_RESOURCES;
        }
    }
    if (!EFI_ERROR(status)) {
        const uint64_t capacity = size;
        status = disk_file_read(editor.file_name, data, capacity, &size);
    }
    if (EFI_ERROR(status)) {
        if (data != NULL && !memory_free_heaped(&memory_loader, data)) {
            printer_printf("Failed to release file buffer.\n");
        }
        printer_printf("Failed to read file.\n");
        return false;
    }

    const bool assigned = editor_document_assign(&editor.document, data, size);
    bool released = true;
    if (data != NULL) {
        released = memory_free_heaped(&memory_loader, data);
    }
    if (!assigned) {
        printer_printf("File must be plain text smaller than 64 KiB.\n");
        return false;
    }
    if (!released) {
        printer_printf("Failed to release file buffer.\n");
        return false;
    }
    return true;
}


static void editor_save() {
    if (EFI_ERROR(disk_file_write(editor.file_name, editor.document.content, editor.document.length))) {
        editor.message = "Failed to save file.";
        return;
    }
    editor.changed = false;
    editor.message = "Saved.";
}


static void editor_update_preferred_column() {
    uint64_t start;
    uint64_t end;
    if (editor_document_line_bounds(&editor.document, editor.cursor, &start, &end)) {
        editor.preferred_column = editor.cursor - start;
    }
}


static void editor_move_to(const uint64_t offset) {
    editor.cursor = offset;
    editor_update_preferred_column();
}


static void editor_move_up() {
    uint64_t start;
    uint64_t end;
    if (!editor_document_line_bounds(&editor.document, editor.cursor, &start, &end) || start == 0) {
        return;
    }

    uint64_t previous_start;
    uint64_t previous_end;
    editor_document_line_bounds(&editor.document, start - 1, &previous_start, &previous_end);
    const uint64_t previous_size = previous_end - previous_start;
    const uint64_t column = editor.preferred_column < previous_size ? editor.preferred_column : previous_size;
    editor.cursor = previous_start + column;
}


static void editor_move_down() {
    uint64_t start;
    uint64_t end;
    if (!editor_document_line_bounds(&editor.document, editor.cursor, &start, &end) ||
        end == editor.document.length) {
        return;
    }

    uint64_t next_start;
    uint64_t next_end;
    editor_document_line_bounds(&editor.document, end + 1, &next_start, &next_end);
    const uint64_t next_size = next_end - next_start;
    const uint64_t column = editor.preferred_column < next_size ? editor.preferred_column : next_size;
    editor.cursor = next_start + column;
}


static void editor_insert_char(const char c) {
    if (!editor_document_insert_char(&editor.document, editor.cursor, c)) {
        editor.message = "Not enough space in the editor buffer.";
        return;
    }
    editor.cursor++;
    editor.changed = true;
    editor_update_preferred_column();
}


static void editor_backspace() {
    if (editor.cursor == 0) {
        return;
    }
    if (!editor_document_delete_char(&editor.document, editor.cursor - 1)) {
        return;
    }
    editor.cursor--;
    editor.changed = true;
    editor_update_preferred_column();
}


static void editor_delete() {
    if (!editor_document_delete_char(&editor.document, editor.cursor)) {
        return;
    }
    editor.changed = true;
    editor_update_preferred_column();
}


static uint64_t editor_current_line() {
    uint64_t line = 0;
    for (uint64_t i = 0; i < editor.cursor; i++) {
        if (editor.document.content[i] == '\n') {
            line++;
        }
    }
    return line;
}


static bool editor_line_start(const uint64_t line, uint64_t *start) {
    if (line == 0) {
        *start = 0;
        return true;
    }

    uint64_t current_line = 0;
    for (uint64_t i = 0; i < editor.document.length; i++) {
        if (editor.document.content[i] != '\n') {
            continue;
        }
        current_line++;
        if (current_line == line) {
            *start = i + 1;
            return true;
        }
    }
    return false;
}


static void editor_render_status() {
    char status[EDITOR_STATUS_SIZE];
    if (editor.quit_pending) {
        stpcpy(status, "Unsaved changes. Press Esc again to discard them.");
    }
    else if (editor.message != NULL) {
        stpcpy(status, editor.message);
    }
    else {
        char file_name[DISK_FILE_NAME_CAPACITY];
        string16_to_ascii(editor.file_name, file_name, sizeof(file_name));
        char *output = stpcpy(status, "Ctrl+S save | Esc quit | ");
        output = stpcpy(output, file_name);
        if (editor.changed) {
            stpcpy(output, " *");
        }
    }

    printer_set_cursor_position(0, editor.screen_rows - 1);
    const uint64_t width = editor.screen_columns - 1;
    const uint64_t length = strlen(status);
    for (uint64_t i = 0; i < width; i++) {
        printer_put_char(i < length ? status[i] : ' ');
    }
}


static void editor_render() {
    uint64_t line_start;
    uint64_t line_end;
    editor_document_line_bounds(&editor.document, editor.cursor, &line_start, &line_end);
    const uint64_t current_line = editor_current_line();
    const uint64_t current_column = editor.cursor - line_start;
    const uint64_t text_rows = editor.screen_rows - 1;

    if (current_line < editor.top_line) {
        editor.top_line = current_line;
    }
    else if (current_line >= editor.top_line + text_rows) {
        editor.top_line = current_line - text_rows + 1;
    }
    if (current_column < editor.left_column) {
        editor.left_column = current_column;
    }
    else if (current_column >= editor.left_column + editor.screen_columns) {
        editor.left_column = current_column - editor.screen_columns + 1;
    }

    printer_set_cursor_visible(false);
    uint64_t line_offset = 0;
    bool has_line = editor_line_start(editor.top_line, &line_offset);
    for (uint64_t row = 0; row < text_rows; row++) {
        printer_set_cursor_position(0, row);
        uint64_t current_end = line_offset;
        if (has_line) {
            while (current_end < editor.document.length && editor.document.content[current_end] != '\n') {
                current_end++;
            }
        }

        const uint64_t line_size = has_line ? current_end - line_offset : 0;
        for (uint64_t column = 0; column < editor.screen_columns; column++) {
            const uint64_t document_column = editor.left_column + column;
            char c = ' ';
            if (has_line && document_column < line_size) {
                c = editor.document.content[line_offset + document_column];
                if (c < ' ' || c > '~') {
                    c = '?';
                }
            }
            printer_put_char(c);
        }

        if (has_line) {
            if (current_end == editor.document.length) {
                has_line = false;
            }
            else {
                line_offset = current_end + 1;
            }
        }
    }

    editor_render_status();
    printer_flush();
    printer_set_cursor_position(current_column - editor.left_column, current_line - editor.top_line);
    printer_set_cursor_visible(true);
}


static void editor_handle_key(const EFI_INPUT_KEY key) {
    if (key.ScanCode == SCAN_ESC || key.UnicodeChar == 0x1B) {
        if (editor.changed && !editor.quit_pending) {
            editor.quit_pending = true;
            return;
        }
        editor.running = false;
        return;
    }

    editor.quit_pending = false;
    editor.message = NULL;
    switch (key.ScanCode) {
        case SCAN_LEFT:
            if (editor.cursor > 0) {
                editor_move_to(editor.cursor - 1);
            }
            return;
        case SCAN_RIGHT:
            if (editor.cursor < editor.document.length) {
                editor_move_to(editor.cursor + 1);
            }
            return;
        case SCAN_UP:
            editor_move_up();
            return;
        case SCAN_DOWN:
            editor_move_down();
            return;
        case SCAN_HOME: {
            uint64_t start;
            uint64_t end;
            editor_document_line_bounds(&editor.document, editor.cursor, &start, &end);
            editor_move_to(start);
            return;
        }
        case SCAN_END: {
            uint64_t start;
            uint64_t end;
            editor_document_line_bounds(&editor.document, editor.cursor, &start, &end);
            editor_move_to(end);
            return;
        }
        case SCAN_DELETE:
            editor_delete();
            return;
        case SCAN_PAGE_UP:
            for (uint64_t i = 0; i < editor.screen_rows - 1; i++) {
                editor_move_up();
            }
            return;
        case SCAN_PAGE_DOWN:
            for (uint64_t i = 0; i < editor.screen_rows - 1; i++) {
                editor_move_down();
            }
            return;
        default:
            break;
    }

    if (key.UnicodeChar == 0x13) {
        editor_save();
    }
    else if (key.UnicodeChar == u'\b') {
        editor_backspace();
    }
    else if (key.UnicodeChar == u'\r' || key.UnicodeChar == u'\n') {
        editor_insert_char('\n');
    }
    else if (key.UnicodeChar >= u' ' && key.UnicodeChar <= u'~') {
        editor_insert_char((char)key.UnicodeChar);
    }
}


void editor_open(const char16_t *file_name) {
    if (file_name == NULL) {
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
    for (uint64_t i = 0; i <= length; i++) {
        editor.file_name[i] = file_name[i];
    }
    if (!editor_load()) {
        return;
    }
    if (!printer_get_size(&editor.screen_columns, &editor.screen_rows) ||
        editor.screen_columns == 0 || editor.screen_rows < 2) {
        printer_printf("The screen is too small for the editor.\n");
        return;
    }

    editor.running = true;
    editor.changed = false;
    editor.quit_pending = false;
    editor.cursor = 0;
    editor.preferred_column = 0;
    editor.top_line = 0;
    editor.left_column = 0;
    editor.message = NULL;

    printer_clear();
    editor_render();
    bool input_failed = false;
    while (editor.running) {
        EFI_INPUT_KEY key;
        if (EFI_ERROR(keyboard_wait_for_key(&key))) {
            input_failed = true;
            editor.running = false;
            continue;
        }
        editor_handle_key(key);
        if (editor.running) {
            editor_render();
        }
    }
    printer_clear();
    printer_set_cursor_visible(true);
    if (input_failed) {
        printer_printf("Keyboard input failed.\n");
    }
}
