#include "terminal.h"
#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include "console.h"
#include "printer.h"
#include "process.h"


#define TERMINAL_INPUT_BATCH_SIZE 64


struct terminal {
    printer *printer;
    console *console;
    process *process;
};


terminal *terminal_create(const uint64_t tab, const char *program_path) {
    terminal *this = calloc(1, sizeof(terminal));
    if (this == nullptr) {
        return nullptr;
    }

    this->printer = printer_create(tab);
    this->console = console_create(this->printer, tab);
    this->process = process_create(this->printer);
    if (this->printer == nullptr || this->console == nullptr || this->process == nullptr || !process_start(this->process, program_path)) {
        terminal_destroy(this);
        return nullptr;
    }
    return this;
}
void terminal_destroy(terminal *this) {
    if (this == nullptr) {
        return;
    }
    process_destroy(this->process);
    console_destroy(this->console);
    printer_destroy(this->printer);
    free(this);
}


int terminal_run(terminal *this) {
    if (this == nullptr) {
        return 1;
    }

    while (true) {
        bool progress = false;
        if (process_can_accept_input(this->process)) {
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
                if (!console_notify_key_pressed(this->console, event.key.key, &line)) {
                    return 1;
                }
                if (line != nullptr && !process_queue_input(this->process, line)) {
                    return 1;
                }
            }
        }
        if (!process_pump(this->process, &progress)) {
            return 1;
        }

        int exit_code;
        if (process_finished(this->process, &exit_code)) {
            char message[64];
            snprintf(message, sizeof(message), "\nProcess finished with exit code %d\n", exit_code);
            if (!printer_print(this->printer, message) || !printer_flush(this->printer)) {
                return 1;
            }
            return exit_code;
        }
        if (progress && !printer_flush(this->printer)) {
            return 1;
        }
        if (!progress) {
            sleep_ns(1000000ULL);
        }
    }
}
