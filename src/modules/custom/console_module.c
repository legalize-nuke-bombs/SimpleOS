//
// Created by nikita on 06.12.2026.
//

#include "console_module.h"
#include "efi_printer_module.h"
#include "filesystem_module.h"
#include "keyboard_module.h"
#include "../../core/version.h"
#include "../../lib/saction.h"
#include "../../lib/memory.h"


#define CONSOLE_MODULE_MAX_LINE_LEN 256


static void console_module_on_create();
static void console_module_on_destroy();
static void console_module_on_start();
static void console_module_on_stop();
const struct module_vtable console_module_vtable = {
    .name = "console",
    .on_create = console_module_on_create,
    .on_destroy = console_module_on_destroy,
    .on_start = console_module_on_start,
    .on_stop = console_module_on_stop
};

struct console_module {
    struct module base;
    char16_t line[CONSOLE_MODULE_MAX_LINE_LEN];
    uint16_t line_len;
} console_module;


static void console_module_on_create() {

}
static void console_module_on_destroy() {

}


static void console_module_handle_key_pressed(void *listener, void *context);
static void console_module_parse_line();

static void console_module_on_start() {
    efi_printer_module_print("SimpleOS ");
    efi_printer_module_print(VERSION_STR);
    efi_printer_module_print("\n> ");
    efi_printer_module_flush();

    saction_subscribe(keyboard_module_get_on_key_pressed(), &console_module, console_module_handle_key_pressed);
}
static void console_module_on_stop() {
    saction_unsubscribe(keyboard_module_get_on_key_pressed(), &console_module);
}




static void console_module_handle_key_pressed(void *listener, void *context) {
    const struct keyboard_module_on_key_pressed_callback_data *cnt = context;
    const char16_t char16 = cnt->key.Key.UnicodeChar;
    switch (char16) {
        case 0:
            break;
        case '\r':
            efi_printer_module_put_char('\n');
            console_module_parse_line();
            efi_printer_module_print("> ");
            console_module.line_len = 0;
            efi_printer_module_flush();
            break;
        case '\b':
            if (console_module.line_len > 0) {
                efi_printer_module_put_char('\b');
                console_module.line_len--;
                efi_printer_module_flush();
            }
            break;
        default:
            if (console_module.line_len < CONSOLE_MODULE_MAX_LINE_LEN - 1) {
                efi_printer_module_put_char16(char16);
                efi_printer_module_flush();
                console_module.line[console_module.line_len] = char16;
                console_module.line_len++;
            }
            break;
    }
}

static void console_module_parse_line() {
    console_module.line[console_module.line_len] = '\0';
    uint64_t size = 0;
    if (!filesystem_module_get_file_size(console_module.line, &size)) {
        efi_printer_module_println("Failed to get file size");
        return;
    }
    if (size == 0) {
        efi_printer_module_println("File is empty");
        return;
    }
    if (size > 16 * 1024) {
        efi_printer_module_println("Your file is too big lil bro");
        return;
    }
    char* buffer = malloc(size + 1);
    if (buffer == NULL) {
        efi_printer_module_println("Not enough memory");
        return;
    }
    if (!filesystem_module_read_file(console_module.line, buffer, size)) {
        efi_printer_module_println("Failed to read file");
        free(buffer);
        return;
    }
    buffer[size] = '\0';
    efi_printer_module_println("Here is your file content:");
    efi_printer_module_println(buffer);
    free(buffer);
}