//
// Created by nikita on 16.12.2026.
//

#include "main.h"

static const uint64_t TAB = 1;

int main(const api *api, const uint64_t pid) {
    if (!api->display_book_tab(pid, TAB)) {
        return 1;
    }
    api->console_print(pid, TAB, "Hello world\n", ((uint32_t)0 - (uint32_t)1));
    api->console_flush(pid, TAB);
    api->display_release_tab(pid, TAB);
    return 0;
}
