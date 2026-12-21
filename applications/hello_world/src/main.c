//
// Created by nikita on 16.12.2026.
//

#include <simple_runtime.h>


static const uint64_t TAB = 0;
static const uint32_t color_white32 = 0xFFFFFFFF;
static const uint32_t color_black32 = 0;


int main() {
    if (!state.api->display_book_tab(state.pid, TAB)) {
        return 1;
    }
    state.api->console_set_bg_color(state.pid, TAB, color_white32);
    state.api->console_print(state.pid, TAB, "Hello world\n", color_black32);
    state.api->console_flush(state.pid, TAB);
    state.api->display_release_tab(state.pid, TAB);
    return 0;
}
