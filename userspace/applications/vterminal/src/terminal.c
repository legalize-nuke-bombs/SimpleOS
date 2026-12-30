#include "terminal.h"
#include <simple_runtime.h>
#include <stdlib.h>
#include "console.h"
#include "printer.h"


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
    console_create(&this->console, &this->printer, tab);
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
        input_event event;
        if (!state.api->input_read(&event) || event.type != input_event_type_key || !event.key.down) {
            continue;
        }
        const char *command = console_notify_key_pressed(&this->console, event.key.key);
        if (command != NULL) {
            console_prompt(&this->console);
        }
    }
}
