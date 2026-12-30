#include "terminal.h"
#include <simple_runtime.h>
#include <kernel/file_descriptor.h>
#include <stdio.h>
#include <stdlib.h>
#include "console.h"
#include "executioner.h"
#include "printer.h"


#define TERMINAL_OUTPUT_BUFFER_SIZE 256

static const uint32_t color_white32 = 0xFFFFFFFF;
static const uint32_t color_red32 = 0x00FF0000;

struct terminal {
    printer printer;
    console console;
    executioner executioner;
};


static bool terminal_pump_output(terminal *this);
static int64_t terminal_pump_message(terminal *this);
static bool terminal_update_execution(terminal *this);
static void terminal_handle_key(terminal *this, input_key key);


terminal *terminal_create(const uint64_t tab) {
    terminal *this = calloc(1, sizeof(terminal));
    if (this == NULL) {
        return NULL;
    }

    printer_create(&this->printer, tab);
    executioner_create(&this->executioner, &this->printer);
    console_create(&this->console, &this->printer, tab);
    return this;
}
void terminal_destroy(terminal *this) {
    if (this == NULL) {
        return;
    }
    console_destroy(&this->console);
    executioner_destroy(&this->executioner);
    printer_destroy(&this->printer);
    free(this);
}

bool terminal_run(terminal *this) {
    if (this == NULL) {
        return false;
    }

    while (true) {
        if (!terminal_pump_output(this) || !terminal_update_execution(this)) {
            return false;
        }

        input_event e;
        const int64_t size = state.api->file_read(FD_INPUT, sizeof(e), &e);
        if (size == 0) {
            continue;
        }
        if (size != sizeof(e)) {
            return false;
        }
        if (e.type == input_event_type_key && e.key.down) {
            terminal_handle_key(this, e.key);
        }
    }
}


static bool terminal_pump_output(terminal *this) {
    return !executioner_active(&this->executioner) || terminal_pump_message(this) >= 0;
}

static int64_t terminal_pump_message(terminal *this) {
    char buffer[TERMINAL_OUTPUT_BUFFER_SIZE];
    port_message_info info;
    const port_receive_result result = executioner_read(&this->executioner, buffer, sizeof(buffer), &info);
    if (result == port_receive_empty) {
        return 0;
    }
    if (result != port_receive_received || info.read_size > sizeof(buffer)) {
        printer_println(&this->printer, "Failed to read the program output");
        printer_flush(&this->printer);
        return -1;
    }
    if (info.sender_pid != this->executioner.pid || (info.channel != PORT_CHANNEL_STDOUT && info.channel != PORT_CHANNEL_STDERR)) {
        return 1;
    }
    if (info.read_size == 0) {
        return 1;
    }

    const uint32_t color = info.channel == PORT_CHANNEL_STDOUT ? color_white32 : color_red32;
    if (!printer_write(&this->printer, buffer, info.read_size, color)) {
        return -1;
    }
    printer_flush(&this->printer);
    return 1;
}

static bool terminal_update_execution(terminal *this) {
    child_exit exit;
    if (!executioner_finished(&this->executioner, &exit)) {
        return true;
    }

    while (true) {
        const int64_t result = terminal_pump_message(this);
        if (result < 0) {
            return false;
        }
        if (result == 0) {
            break;
        }
    }

    executioner_finish(&this->executioner);
    char line[64];
    snprintf(line, sizeof(line), "\nProcess exited with code %lld\n", (long long)exit.exit_code);
    printer_print(&this->printer, line);
    console_prompt(&this->console);
    return true;
}

static void terminal_handle_key(terminal *this, const input_key key) {
    if (executioner_active(&this->executioner)) {
        return;
    }
    if (key.key == '\0') {
        return;
    }

    const char *command = console_notify_key_pressed(&this->console, key.key);
    if (command != NULL && !executioner_start(&this->executioner, command)) {
        console_prompt(&this->console);
    }
}
