//
// Created by nikita on 16.12.2026.
//

#ifndef SIMPLEOS_API_H
#define SIMPLEOS_API_H

#include <shared/types.h>
#include "../../user/disk_module/file_seek.h"

#define API __attribute__((sysv_abi))

typedef struct {
    const char* (*os_name)() API;
    const char* (*os_version)() API;

    void (*exit)(uint64_t pid, int64_t code) API;
    void (*start_task)(uint64_t pid, const char* name, const char* script, uint64_t script_size, bool block_untrusted, uint64_t args_num, const char** args) API;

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

    void* (*file_open)(const char *path) API;
    bool (*file_close)(void *file) API;
    uint64_t (*file_read)(void *file, uint64_t size, void *buffer) API;
    int64_t (*file_seek)(void *file, int64_t offset, file_seek_origin origin) API;

    void* (*memory_allocate_pages)(uint64_t pages_num) API;
    void (*memory_free_pages)(void *ptr) API;

    void (*random_next)(uint64_t size, void *output) API;
} api;

#endif //SIMPLEOS_API_H
