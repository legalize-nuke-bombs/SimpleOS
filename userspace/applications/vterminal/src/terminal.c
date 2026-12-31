#include "terminal.h"
#include <simple_runtime.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include "console.h"
#include "executioner.h"
#include "printer.h"


#define TERMINAL_INPUT_BATCH_SIZE 64


struct terminal {
    printer printer;
    console console;
    executioner executioner;
};


static bool terminal_handle_line(terminal *this, const char *line);
static bool terminal_handle_process(terminal *this, bool *progress);


terminal *terminal_create(const uint64_t tab) {
    terminal *this = calloc(1, sizeof(terminal));
    if (this == nullptr) {
        return nullptr;
    }

    printer_create(&this->printer, tab);
    executioner_create(&this->executioner, &this->printer);
    if (!console_create(&this->console, &this->printer, tab)) {
        free(this);
        return nullptr;
    }
    return this;
}
void terminal_destroy(terminal *this) {
    if (this == nullptr) {
        return;
    }
    executioner_destroy(&this->executioner);
    console_destroy(&this->console);
    printer_destroy(&this->printer);
    free(this);
}

bool terminal_run(terminal *this) {
    if (this == nullptr) {
        return false;
    }

    while (true) {
        bool progress = false;
        if (executioner_can_accept_input(&this->executioner)) {
            for (uint64_t i = 0; i < TERMINAL_INPUT_BATCH_SIZE; i++) {
                input_event event;
                if (!state.api->input_read(&event)) {
                    break;
                }
                progress = true;
                if (event.type != input_event_type_key || !event.key.down || event.key.key == '\0') {
                    continue;
                }

                const char *line;
                if (!console_notify_key_pressed(&this->console, event.key.key, &line)) {
                    return false;
                }
                if (line != nullptr && !terminal_handle_line(this, line)) {
                    return false;
                }
            }
        }
        if (!terminal_handle_process(this, &progress)) {
            return false;
        }

        if (progress && !printer_flush(&this->printer)) {
            return false;
        }
        if (!progress && !state.api->sleep_ns(1000000ULL)) {
            return false;
        }
    }
}


static bool terminal_handle_line(terminal *this, const char *line) {
    if (executioner_active(&this->executioner)) {
        return executioner_queue_input(&this->executioner, line);
    }
    if (!executioner_start(&this->executioner, line) || !executioner_active(&this->executioner)) {
        return console_prompt(&this->console);
    }
    return true;
}
static bool terminal_handle_process(terminal *this, bool *progress) {
    if (!executioner_active(&this->executioner)) {
        return true;
    }
    if (!executioner_pump(&this->executioner, progress)) {
        return false;
    }

    child_exit exit;
    if (!executioner_finished(&this->executioner, &exit)) {
        return true;
    }
    char message[64];
    snprintf(message, sizeof(message), "\nProcess finished with exit code %" PRId64 "\n", exit.exit_code);
    if (!printer_print(&this->printer, message) || !console_prompt(&this->console)) {
        return false;
    }
    executioner_finish(&this->executioner);
    *progress = true;
    return true;
}
