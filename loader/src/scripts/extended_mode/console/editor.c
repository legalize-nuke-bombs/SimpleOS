//
// Created by nikita on 20.12.2026.
//

#include "editor.h"
#include "cmd.h"
#include "console.h"
#include "editor_document.h"
#include "modules/disk.h"
#include "modules/memory.h"
#include "modules/printer.h"
#include <shared/string.h>


#define EDITOR_LINE_SIZE 512


static struct {
    bool running;
    bool changed;
    bool quit_pending;
    char16_t file_name[DISK_FILE_NAME_SIZE];
    editor_document document;
} editor;

static void editor_help(const char *args);
static void editor_print(const char *args);
static void editor_set(const char *args);
static void editor_insert(const char *args);
static void editor_delete(const char *args);
static void editor_save(const char *args);
static void editor_quit(const char *args);

static const cmd editor_commands[] = {
    {.name = "help", .description = "Show editor commands", .execute = editor_help},
    {.name = "print", .description = "Print numbered lines", .execute = editor_print},
    {.name = "set", .description = "Replace a line", .execute = editor_set},
    {.name = "insert", .description = "Insert before a line", .execute = editor_insert},
    {.name = "delete", .description = "Delete a line", .execute = editor_delete},
    {.name = "save", .description = "Write changes to disk", .execute = editor_save},
    {.name = "quit", .description = "Leave the editor", .execute = editor_quit},
};


static void editor_help(const char *args) {
    for (uint64_t i = 0; i < sizeof(editor_commands) / sizeof(editor_commands[0]); i++) {
        printer_print(editor_commands[i].name);
        printer_print(" - ");
        printer_println(editor_commands[i].description);
    }
}


static void editor_print(const char *args) {
    if (editor.document.length == 0) {
        printer_println("(empty)");
        return;
    }

    uint64_t line_number = 1;
    uint64_t start = 0;
    while (start < editor.document.length) {
        uint64_t end = start;
        while (end < editor.document.length && editor.document.content[end] != '\n') {
            end++;
        }

        char prefix[16];
        snprintf(prefix, sizeof(prefix), "%u: ", (uint32_t)line_number);
        printer_print(prefix);
        for (uint64_t i = start; i < end; i++) {
            printer_put_charw((uint8_t)editor.document.content[i]);
        }
        printer_put_char('\n');

        line_number++;
        start = end < editor.document.length ? end + 1 : end;
    }
}


static bool editor_parse_line_number(const char **input, uint64_t *line_number) {
    const char *cursor = *input;
    if (*cursor < '0' || *cursor > '9') {
        return false;
    }

    uint64_t value = 0;
    while (*cursor >= '0' && *cursor <= '9') {
        if (value > EDITOR_DOCUMENT_CAPACITY) {
            return false;
        }
        value = value * 10 + (uint64_t)(*cursor - '0');
        cursor++;
    }
    if (value == 0) {
        return false;
    }
    *input = cursor;
    *line_number = value;
    return true;
}


static void editor_mark_changed() {
    editor.changed = true;
    editor.quit_pending = false;
}


static void editor_set(const char *args) {
    const char *cursor = args;
    uint64_t line_number;
    if (!editor_parse_line_number(&cursor, &line_number) ||
        (*cursor != '\0' && !is_space(*cursor))) {
        printer_println("Usage: set <line> <text>");
        return;
    }
    while (is_space(*cursor)) {
        cursor++;
    }

    const char *line;
    uint64_t line_size;
    if (!editor_document_get_line(&editor.document, line_number, &line, &line_size)) {
        printer_println("No such line.");
        return;
    }
    if (!editor_document_set(&editor.document, line_number, cursor)) {
        printer_println("Not enough space in the editor buffer.");
        return;
    }
    editor_mark_changed();
}


static void editor_insert(const char *args) {
    const char *cursor = args;
    uint64_t line_number;
    if (!editor_parse_line_number(&cursor, &line_number) ||
        (*cursor != '\0' && !is_space(*cursor))) {
        printer_println("Usage: insert <line> <text>");
        return;
    }
    while (is_space(*cursor)) {
        cursor++;
    }

    if (line_number > editor_document_lines_num(&editor.document) + 1) {
        printer_println("No such line.");
        return;
    }
    if (!editor_document_insert(&editor.document, line_number, cursor)) {
        printer_println("Not enough space in the editor buffer.");
        return;
    }
    editor_mark_changed();
}


static void editor_delete(const char *args) {
    const char *cursor = args;
    uint64_t line_number;
    if (!editor_parse_line_number(&cursor, &line_number)) {
        printer_println("Usage: delete <line>");
        return;
    }
    while (is_space(*cursor)) {
        cursor++;
    }
    if (*cursor != '\0') {
        printer_println("Usage: delete <line>");
        return;
    }
    if (!editor_document_delete(&editor.document, line_number)) {
        printer_println("No such line.");
        return;
    }
    editor_mark_changed();
}


static void editor_save(const char *args) {
    if (!disk_file_write_simple(editor.file_name, editor.document.content, editor.document.length)) {
        printer_println("Failed to save file.");
        return;
    }
    editor.changed = false;
    editor.quit_pending = false;
    printer_println("Saved.");
}


static void editor_quit(const char *args) {
    if (editor.changed && !editor.quit_pending) {
        editor.quit_pending = true;
        printer_println("Unsaved changes. Repeat `quit` to discard them.");
        return;
    }
    editor.running = false;
}


static bool editor_load(const char *file_name) {
    if (!string16_from_ascii(file_name, editor.file_name, DISK_FILE_NAME_SIZE)) {
        printer_println("Invalid file name.");
        return false;
    }

    void *data = NULL;
    uint64_t size = 0;
    if (!disk_file_read_simple(editor.file_name, &data, &size, &memory_loader)) {
        printer_println("Failed to read file.");
        return false;
    }

    const bool assigned = editor_document_assign(&editor.document, data, size);
    bool released = true;
    if (data != NULL) {
        released = memory_free_heaped(&memory_loader, data);
    }
    if (!assigned) {
        printer_println("File must be plain text smaller than 64 KiB.");
        return false;
    }
    if (!released) {
        printer_println("Failed to release file buffer.");
        return false;
    }
    return true;
}


void editor_execute(const char *args) {
    if (args[0] == '\0') {
        printer_println("File name is required.");
        return;
    }
    if (!editor_load(args)) {
        return;
    }

    editor.running = true;
    editor.changed = false;
    editor.quit_pending = false;
    printer_print("Editing ");
    printer_print(args);
    printer_println(". See `help` for editor commands.");
    editor_print(NULL);

    char line[EDITOR_LINE_SIZE];
    while (editor.running) {
        printer_print(": ");
        printer_flush();
        console_read_line(line, sizeof(line));
        cmd_execute(line, editor_commands, sizeof(editor_commands) / sizeof(editor_commands[0]));
    }
}
