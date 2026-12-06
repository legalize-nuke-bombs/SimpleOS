//
// Created by nikita on 06.12.2026.
//

#include "console_module.h"
#include "../efi_printer_module.h"
#include "../filesystem_module.h"
#include "../keyboard_module.h"
#include "../../../core/version.h"
#include "../../../lib/saction.h"
#include "../../../lib/memory.h"
#include "../../../lib/string.h"
#include "../vm_module/vm_module.h"
#include "../vm_module/vm_process_state.h"
#include "console_state.h"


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

    struct console_state state;

    char16_t input[CONSOLE_MODULE_MAX_LINE_LEN];
    uint16_t input_len;
} console_module;


static void console_module_on_create() {

}
static void console_module_on_destroy() {

}


static void console_module_wait_input();
static void console_module_handle_key_pressed(void *listener, void *context);
static void console_module_execute();
static void console_module_handle_process_output(char c);
static void console_module_handle_process_finished(const struct vm_process_state *process_state);

static void console_module_on_start() {
    efi_printer_module_print("SimpleOS ");
    efi_printer_module_print(VERSION_STR);
    efi_printer_module_put_char('\n');
    console_module_wait_input();

    saction_subscribe(keyboard_module_get_on_key_pressed(), &console_module, console_module_handle_key_pressed);
}
static void console_module_on_stop() {
    saction_unsubscribe(keyboard_module_get_on_key_pressed(), &console_module);
}



static void console_module_wait_input() {
    console_module.state.status = console_status_input;
    efi_printer_module_print("> ");
    efi_printer_module_flush();
}

static void console_module_handle_key_pressed(void *listener, void *context) {
    if (console_module.state.status != console_status_input) {
        return;
    }
    const struct keyboard_module_on_key_pressed_callback_data *cnt = context;
    const char16_t char16 = cnt->key.Key.UnicodeChar;
    switch (char16) {
        case 0:
            break;
        case '\r':
            efi_printer_module_put_char('\n');
            efi_printer_module_flush();
            console_module_execute();
            console_module.input_len = 0;
            break;
        case '\b':
            if (console_module.input_len > 0) {
                console_module.input_len--;
                efi_printer_module_put_char('\b');
                efi_printer_module_flush();
            }
            break;
        default:
            if (console_module.input_len < CONSOLE_MODULE_MAX_LINE_LEN - 1) {
                console_module.input[console_module.input_len] = char16;
                console_module.input_len++;
                efi_printer_module_put_char16(char16);
                efi_printer_module_flush();
            }
            break;
    }
}

static void console_module_execute() {
    console_module.input[console_module.input_len] = '\0';
    uint64_t size = 0;
    if (!filesystem_module_get_file_size(console_module.input, &size)) {
        efi_printer_module_println("Failed to get file size");
        console_module_wait_input();
        return;
    }
    if (size == 0) {
        efi_printer_module_println("File is empty");
        console_module_wait_input();
        return;
    }
    if (size > 16 * 1024) {
        efi_printer_module_println("Your file is too big lil bro");
        console_module_wait_input();
        return;
    }
    char* buffer = malloc(size + 1);
    if (buffer == NULL) {
        efi_printer_module_println("Not enough memory");
        console_module_wait_input();
        return;
    }
    if (!filesystem_module_read_file(console_module.input, buffer, size)) {
        efi_printer_module_println("Failed to read file");
        free(buffer);
        console_module_wait_input();
        return;
    }
    buffer[size] = '\0';
    console_module.state.status = console_status_execution;
    vm_module_start_process(console_module.input, buffer, console_module_handle_process_output, console_module_handle_process_finished);
    free(buffer);
}

static void console_module_handle_process_output(const char c) {
    efi_printer_module_put_char(c);
    efi_printer_module_flush();
}

static void console_module_handle_process_finished(const struct vm_process_state *process_state) {
    switch (process_state->status) {
        case vm_process_status_vm_error:
            efi_printer_module_println("Process finished due to a VM error");
            break;
        case vm_process_status_compile_error:
            efi_printer_module_println("Process finished due to a compilation error");
            break;
        case vm_process_status_finished:
            efi_printer_module_print("Process finished with exit code ");
            char buffer[32];
            string_from_uint64_t(process_state->exit_code, buffer);
            efi_printer_module_println(buffer);
            break;
        default:
            efi_printer_module_println("Process unexpectedly finished");
            break;
    }
    console_module_wait_input();
}