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
#include "../vm_module/process/vm_process_state.h"
#include "console_state.h"
#include "../vm_module/process/vm_process.h"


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

} console_module;


static void console_module_on_create() {

}
static void console_module_on_destroy() {

}


static void console_module_wait_input();
static void console_module_handle_key_pressed(void *listener, void *context);
static void console_module_handle_key_pressed_input(const struct keyboard_module_on_key_pressed_callback_data *context);
static void console_module_handle_key_pressed_execution(const struct keyboard_module_on_key_pressed_callback_data *context);
static void console_module_execute();
static void console_module_handle_process_print(char c);
static void console_module_handle_process_flush();
static void console_module_print_process_exit_state(const struct vm_process_state *process_state);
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
    const struct keyboard_module_on_key_pressed_callback_data *cnt = context;
    switch (console_module.state.status) {
        case console_status_input:
            console_module_handle_key_pressed_input(cnt);
            break;
        case console_status_execution:
            console_module_handle_key_pressed_execution(cnt);
            break;
    }
}

static void console_module_handle_key_pressed_input(const struct keyboard_module_on_key_pressed_callback_data *context) {
    const char16_t char16 = context->key.Key.UnicodeChar;
    switch (char16) {
        case 0:
            break;
        case '\r':
            efi_printer_module_put_char('\n');
            efi_printer_module_flush();
            console_module_execute();
            console_module.state.input_buffer.len = 0;
            break;
        case '\b':
            if (console_module.state.input_buffer.len > 0) {
                console_module.state.input_buffer.len--;
                efi_printer_module_print("\b \b");
                efi_printer_module_flush();
            }
            break;
        default:
            if (console_module.state.input_buffer.len < CONSOLE_MAX_INPUT_BUFFER_LEN - 1) {
                console_module.state.input_buffer.data[console_module.state.input_buffer.len] = char16;
                console_module.state.input_buffer.len++;
                efi_printer_module_put_char16(char16);
                efi_printer_module_flush();
            }
            break;
    }
}

static void console_module_handle_key_pressed_execution(const struct keyboard_module_on_key_pressed_callback_data *context) {
    const EFI_KEY_DATA kd = context->key;
    const UINT32 shift = kd.KeyState.KeyShiftState;

    const BOOLEAN is_ctrl = (shift & EFI_SHIFT_STATE_VALID) && (shift & (EFI_LEFT_CONTROL_PRESSED | EFI_RIGHT_CONTROL_PRESSED));
    const BOOLEAN is_ctrl_c = (is_ctrl && (kd.Key.UnicodeChar == L'c' || kd.Key.UnicodeChar == L'C' || kd.Key.UnicodeChar == 0x03)) || (kd.Key.UnicodeChar == 0x03 && kd.Key.ScanCode == SCAN_NULL);

    if (is_ctrl_c) {
        vm_process_kill(console_module.state.current_process);
    }
}

static void console_module_execute() {
    console_module.state.input_buffer.data[console_module.state.input_buffer.len] = '\0';
    uint64_t size = 0;
    if (!filesystem_module_get_file_size(console_module.state.input_buffer.data, &size)) {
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
    if (!filesystem_module_read_file(console_module.state.input_buffer.data, buffer, size)) {
        efi_printer_module_println("Failed to read file");
        free(buffer);
        console_module_wait_input();
        return;
    }
    buffer[size] = '\0';
    console_module.state.status = console_status_execution;
    console_module.state.current_process = vm_module_start_process(console_module.state.input_buffer.data, buffer, console_module_handle_process_print, console_module_handle_process_flush, console_module_handle_process_finished);
    free(buffer);
}

static void console_module_handle_process_print(const char c) {
    efi_printer_module_put_char(c);
}

static void console_module_handle_process_flush() {
    efi_printer_module_flush();
}

static void console_module_handle_process_finished(const struct vm_process_state *process_state) {
    console_module_print_process_exit_state(process_state);
    console_module.state.current_process = NULL;
    console_module_wait_input();
}


static void console_module_print_process_exit_state(const struct vm_process_state *process_state) {
    switch (process_state->status) {
        case vm_process_status_vm_error:
            efi_printer_module_print("Process VM error: ");
            switch (process_state->vm_error) {
                case vm_error_insufficient_memory:
                    efi_printer_module_println("insufficient memory");
                    break;
                default:
                    efi_printer_module_println("unknown error");
                    break;
            }
            break;
        case vm_process_status_compile_error:
            efi_printer_module_print("Process compilation error: ");
            switch (process_state->compile_error) {
                case vm_compile_error_unknown_command:
                    efi_printer_module_print("unknown command ");
                    break;
                case vm_compile_error_invalid_imm:
                    efi_printer_module_print("invalid imm ");
                    break;
                case vm_compile_error_insufficient_memory:
                    efi_printer_module_print("insufficient memory ");
                    break;
                default:
                    efi_printer_module_print("unknown error ");
            }
            efi_printer_module_println(process_state->details);
            break;
        case vm_process_status_killed:
            efi_printer_module_println("Process killed");
            break;
        case vm_process_status_finished:
            efi_printer_module_print("Process finished with exit code ");
            char buffer[32];
            snprintf(buffer, sizeof(buffer), "%llu", process_state->exit_code);
            efi_printer_module_println(buffer);
            break;
        case vm_process_status_runtime_error:
            efi_printer_module_print("Process runtime error: ");
            switch (process_state->runtime_error) {
                case vm_runtime_error_stack_overflow:
                    efi_printer_module_print("stack overflow ");
                    break;
                case vm_runtime_error_stack_corruption:
                    efi_printer_module_print("stack corruption ");
                    break;
                case vm_runtime_error_insufficient_memory:
                    efi_printer_module_print("insufficient memory ");
                    break;
                case vm_runtime_error_memory_bad_access:
                    efi_printer_module_print("memory bad access ");
                    break;
                case vm_runtime_error_div0:
                    efi_printer_module_print("division by zero ");
                    break;
                case vm_runtime_error_div_overflow:
                    efi_printer_module_print("division overflow ");
                    break;
                default:
                    efi_printer_module_print("unknown error ");
                    break;
            }
            efi_printer_module_println(process_state->details);
            break;
        default:
            efi_printer_module_println("Process unexpectedly finished");
            break;
    }
}