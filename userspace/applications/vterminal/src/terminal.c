#include "terminal.h"
#include <simple_runtime.h>
#include <inttypes.h>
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


terminal *terminal_create(const uint64_t tab, const char *shell_path) {
    terminal *this = calloc(1, sizeof(terminal));
    if (this == nullptr) {
        return nullptr;
    }

    this->printer = printer_create(tab);
    this->console = console_create(this->printer, tab);
    this->process = process_create(this->printer);
    if (this->printer == nullptr || this->console == nullptr || this->process == nullptr || !process_start(this->process, shell_path)) {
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


bool terminal_run(terminal *this) {
    if (this == nullptr) {
        return false;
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
                    return false;
                }
                if (line != nullptr && !process_queue_input(this->process, line)) {
                    return false;
                }
            }
        }
        if (!process_pump(this->process, &progress)) {
            return false;
        }

        child_exit exit;
        if (process_finished(this->process, &exit)) {
            char message[64];
            snprintf(message, sizeof(message), "\nShell finished with exit code %" PRId64 "\n", exit.exit_code);
            return printer_print(this->printer, message) && printer_flush(this->printer) && exit.exit_code == 0;
        }
        if (progress && !printer_flush(this->printer)) {
            return false;
        }
        if (!progress && !state.api->sleep_ns(1000000ULL)) {
            return false;
        }
    }
}
