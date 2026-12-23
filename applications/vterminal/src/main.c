//
// Created by nikita on 22.12.2026.
//

#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>


static const uint32_t color_white32 = 0xFFFFFFFF;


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

    const char* os_name = state.api->os_name();
    const char* os_version = state.api->os_version();
    char buffer[1024];
    snprintf(buffer, sizeof(buffer), "%s %s tty%llu\n\n> ", os_name, os_version, (unsigned long long)(tab + 1));

    state.api->console_print(tab, buffer, color_white32);
    state.api->console_flush(tab);

    bool running = true;

    while (running) {
        event e;
        while (!state.api->event_queue_pop(&e)) {}
        if (e.type != event_type_key || !e.key.down || e.key.key == '\0') {
            continue;
        }
        const char message[2] = {e.key.key, '\0'};
        state.api->console_print(tab, message, color_white32);
        state.api->console_flush(tab);
    }

    state.api->display_release_tab(tab);
    return 0;
}
