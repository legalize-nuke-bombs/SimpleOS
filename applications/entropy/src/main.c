//
// Created by nikita on 16.12.2026.
//

#include <simpleos/runtime.h>
#include <stdlib.h>


static const uint64_t TAB = 0;
static const uint64_t ITERATIONS_NUM = 500;


int main() {
    if (!simpleos_display_book_tab(TAB)) {
        return 1;
    }

    const uint64_t size = simpleos_graphics_size();
    uint32_t *bb = malloc(size);
    if (bb == NULL) {
        simpleos_display_release_tab(TAB);
        return 1;
    }
    for (uint64_t i = 0; i < ITERATIONS_NUM; i++) {
        simpleos_random_next(size, bb);
        simpleos_graphics_put_pixels(TAB, bb);
    }
    free(bb);

    simpleos_display_release_tab(TAB);
    return 0;
}
