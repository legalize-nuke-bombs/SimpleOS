//
// Created by nikita on 16.12.2026.
//

#include "main.h"


static const uint64_t TAB = 0;
static const uint64_t ITERATIONS_NUM = 500;



int main(const api *api, const uint64_t pid) {
    if (!api->display_book_tab(pid, TAB)) {
        return 1;
    }

    const uint64_t size = api->graphics_size();
    const uint64_t pages_num = (size / MPAGE_SIZE + (size % MPAGE_SIZE > 0));
    uint32_t *bb = api->memory_allocate_pages(pages_num);
    for (uint64_t i = 0; i < ITERATIONS_NUM; i++) {
        api->random_next(size, bb);
        api->graphics_put_pixels(pid, TAB, bb);
    }
    api->memory_free_pages(bb);

    api->display_release_tab(pid, TAB);
    return 0;
}
