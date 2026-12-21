//
// Created by nikita on 21.12.2026.
//

#include "main.h"
#include <SDL3/SDL.h>


static const uint64_t TAB = 0;
static const uint32_t color_white32 = 0xFFFFFFFF;
static const uint32_t color_black32 = 0;


int main(const api *api, const uint64_t pid) {
    if (!api->display_book_tab(pid, TAB)) {
        return 1;
    }
    api->console_set_bg_color(pid, TAB, color_white32);
    api->console_print(pid, TAB, "Window manager\n", color_black32);
    api->console_flush(pid, TAB);
    api->display_release_tab(pid, TAB);
    return 0;
}