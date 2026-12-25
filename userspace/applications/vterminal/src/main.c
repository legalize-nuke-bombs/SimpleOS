//
// Created by nikita on 22.12.2026.
//

#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include "args.h"
#include "console.h"
#include "printer.h"
#include "executioner.h"


int main(const int argc, char** argv) {
    if (argc < 1 || argv[0] == NULL) {
        return 1;
    }

    char* end = NULL;
    const uint64_t tab = strtoull(argv[0], &end, 10);
    if (end == argv[0] || *end != '\0') {
        return 1;
    }

    if (!state.api->display_book_tab(tab)) {
        return 1;
    }

    args_tab = tab;

    printer_create();
    executioner_create();
    console_create();

    {
        // TODO drop
        FILE *file = fopen("B:/tmp", "r+");
        if (file == NULL) {
            printer_println("Failed to open file");
            printer_flush();
        }
    }

    bool running = true;

    while (running) {
        event e;
        while (!state.api->event_queue_pop(&e)) {}
        if (e.type != event_type_key || !e.key.down || e.key.key == '\0') {
            continue;
        }
        console_notify_key_pressed(e.key.key);
    }

    console_destroy();
    executioner_destroy();
    printer_destroy();

    state.api->display_release_tab(tab);
    return 0;
}
