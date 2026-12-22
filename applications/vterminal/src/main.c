//
// Created by nikita on 22.12.2026.
//

#include <simple_runtime.h>
#include <stdio.h>


static const uint64_t TAB = 0;
static const uint32_t color_white32 = 0xFFFFFFFF;


int main() {
    if (!state.api->display_book_tab(state.pid, TAB)) {
        return 1;
    }
    const char* os_name = state.api->os_name();
    const char* os_version = state.api->os_version();
    char buffer[1024];
    snprintf(buffer, sizeof(buffer), "%s %s tty%llu\n\n", os_name, os_version, (unsigned long long)TAB);
    state.api->console_print(state.pid, TAB, buffer, color_white32);
    state.api->console_flush(state.pid, TAB);
    state.api->display_release_tab(state.pid, TAB);
    return 0;
}