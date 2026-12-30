#include "terminal.h"
#include <simple_runtime.h>
#include <stdlib.h>
#include "console.h"
#include "printer.h"


#define TERMINAL_INPUT_BATCH_SIZE 64


struct terminal {
    printer printer;
    console console;
};


terminal *terminal_create(const uint64_t tab) {
    terminal *this = calloc(1, sizeof(terminal));
    if (this == NULL) {
        return NULL;
    }

    printer_create(&this->printer, tab);
    if (!console_create(&this->console, &this->printer, tab)) {
        free(this);
        return NULL;
    }
    return this;
}
void terminal_destroy(terminal *this) {
    if (this == NULL) {
        return;
    }
    console_destroy(&this->console);
    printer_destroy(&this->printer);
    free(this);
}

bool terminal_run(terminal *this) {
    if (this == NULL) {
        return false;
    }

    while (true) {
        bool received = false;
        for (uint64_t i = 0; i < TERMINAL_INPUT_BATCH_SIZE; i++) {
            input_event event;
            if (!state.api->input_read(&event)) {
                break;
            }
            received = true;
            if (event.type != input_event_type_key || !event.key.down || event.key.key == '\0') {
                continue;
            }

            const char *line;
            if (!console_notify_key_pressed(&this->console, event.key.key, &line)) {
                return false;
            }
            if (line != NULL && !console_prompt(&this->console)) {
                return false;
            }
        }

        if (received && !printer_flush(this->console.printer)) {
            return false;
        }
        if (!received && !state.api->sleep_ns(1000000ULL)) {
            return false;
        }
    }
}
