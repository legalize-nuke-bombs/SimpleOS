//
// Created by nikita on 16.12.2026.
//

#include "main.h"

static const uint64_t PID = 228;
static const uint64_t TAB = 2;

int main(const api *api) {
    if (!api->display_book_tab(PID, TAB)) {
        return 1;
    }
    api->console_print(PID, TAB, "Hello world\n", ((uint32_t)0 - (uint32_t)1));
    api->console_flush(PID, TAB);
    api->display_release_tab(PID, TAB);
    return 0;
}