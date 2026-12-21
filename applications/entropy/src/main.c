//
// Created by nikita on 16.12.2026.
//

#include <simple_runtime.h>
#include <stdlib.h>


static const uint64_t TAB = 0;
static const uint64_t ITERATIONS_NUM = 500;


int main() {
    if (!state.api->display_book_tab(state.pid, TAB)) {
        return 1;
    }

    const uint64_t size = state.api->graphics_size();
    uint32_t *bb = malloc(size);
    if (bb == NULL) {
        state.api->display_release_tab(state.pid, TAB);
        return 1;
    }
    for (uint64_t i = 0; i < ITERATIONS_NUM; i++) {
        state.api->random_next(size, bb);
        state.api->graphics_put_pixels(state.pid, TAB, bb);
    }
    free(bb);

    state.api->display_release_tab(state.pid, TAB);
    return 0;
}
