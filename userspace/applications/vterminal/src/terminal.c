#include "terminal.h"
#include <simple_runtime.h>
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
static int64_t terminal_pump_stream(terminal *this, executioner_stream stream, uint32_t color);
static bool terminal_update_execution(terminal *this);
static void terminal_handle_key(terminal *this, event_unreliable_key key);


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

        event_unreliable e;
        const int64_t size = state.api->file_read(FD_EVENT_UNRELIABLE, sizeof(e), &e);
        if (size == 0) {
            continue;
        }
        if (size != sizeof(e)) {
            return false;
        }
        if (e.type == event_unreliable_type_key && e.key.down) {
            terminal_handle_key(this, e.key);
        }
    }
}


static bool terminal_pump_output(terminal *this) {
    if (!executioner_active(&this->executioner)) {
        return true;
    }
    return terminal_pump_stream(this, executioner_stream_stdout, color_white32) >= 0 &&
           terminal_pump_stream(this, executioner_stream_stderr, color_red32) >= 0;
}

static int64_t terminal_pump_stream(terminal *this, const executioner_stream stream, const uint32_t color) {
    char buffer[TERMINAL_OUTPUT_BUFFER_SIZE];
    const int64_t size = executioner_read(&this->executioner, stream, sizeof(buffer), buffer);
    if (size < 0) {
        printer_println(&this->printer, "Failed to read the program output");
        printer_flush(&this->printer);
        return -1;
    }
    if (size == 0) {
        return 0;
    }
    if (!printer_write(&this->printer, buffer, (uint64_t)size, color)) {
        return -1;
    }
    printer_flush(&this->printer);
    return size;
}

static bool terminal_update_execution(terminal *this) {
    task_representation representation;
    if (!executioner_finished(&this->executioner, &representation)) {
        return true;
    }

    while (true) {
        const int64_t stdout_size = terminal_pump_stream(this, executioner_stream_stdout, color_white32);
        if (stdout_size < 0) {
            return false;
        }
        const int64_t stderr_size = terminal_pump_stream(this, executioner_stream_stderr, color_red32);
        if (stderr_size < 0) {
            return false;
        }
        if (stdout_size == 0 && stderr_size == 0) {
            break;
        }
    }

    executioner_finish(&this->executioner);
    char line[64];
    if (representation.state == task_state_finished_zombie) {
        snprintf(line, sizeof(line), "\nProcess exited with code %lld\n", (long long)representation.exit_code);
    }
    else {
        snprintf(line, sizeof(line), "\nProcess exited; exit code unavailable\n");
    }
    printer_print(&this->printer, line);
    console_prompt(&this->console);
    return true;
}

static void terminal_handle_key(terminal *this, const event_unreliable_key key) {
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
