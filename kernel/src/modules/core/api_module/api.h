//
// Created by nikita on 16.12.2026.
//

#ifndef SIMPLEOS_API_H
#define SIMPLEOS_API_H

#include <shared/types.h>

#define API __attribute__((sysv_abi))

typedef struct {
    bool (*display_book_tab)(uint64_t pid, uint64_t tab) API;
    bool (*display_release_tab)(uint64_t pid, uint64_t tab) API;
    bool (*console_print)(uint64_t pid, uint64_t tab, const char *message, uint32_t color) API;
    bool (*console_flush)(uint64_t pid, uint64_t tab) API;
    bool (*console_set_bg_color)(uint64_t pid, uint64_t tab, uint32_t color) API;
    uint32_t (*graphics_width)() API;
    uint32_t (*graphics_height)() API;
    uint32_t (*graphics_pitch)() API;
    uint64_t (*graphics_size)() API;
    bool (*graphics_put_pixels)(uint64_t pid, uint64_t tab, const uint32_t *bb) API;

    void* (*memory_allocate_pages)(uint64_t pages_num) API;
    void (*memory_free_pages)(void *ptr) API;

    void (*random_next)(uint64_t size, void *output) API;
} api;

#endif //SIMPLEOS_API_H
