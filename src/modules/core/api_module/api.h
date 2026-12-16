//
// Created by nikita on 16.12.2026.
//

#ifndef SIMPLEOS_API_H
#define SIMPLEOS_API_H

#include "../../../lib/types.h"

#define API __attribute__((sysv_abi))

typedef struct {
    bool (*display_book_tab)(uint64_t pid, uint64_t tab) API;
    bool (*display_release_tab)(uint64_t pid, uint64_t tab) API;
    bool (*console_print)(uint64_t pid, uint64_t tab, const char *message, uint32_t color) API;
    bool (*console_flush)(uint64_t pid, uint64_t tab) API;

    // Temporary raw page allocator for ring0 applications.
    void* (*memory_reserve_pages)(uint64_t pages_num) API;
    bool (*memory_free_pages)(void *ptr, uint64_t pages_num) API;

    uint32_t (*graphics_width)() API;
    uint32_t (*graphics_height)() API;
    uint32_t (*graphics_pitch)() API;
    uint64_t (*graphics_size)() API;
    bool (*graphics_put_pixels)(uint64_t pid, uint64_t tab, const uint32_t *bb) API;
} api;

#endif //SIMPLEOS_API_H
