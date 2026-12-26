#pragma once

#include <shared/types.h>
#include "../disk_module/file_seek.h"
#include "../disk_module/file_mode.h"
#include "events/event.h"

#define API __attribute__((sysv_abi))

typedef enum {
    execute_status_ok,
    execute_status_untrusted,
    execute_status_unsupported_image,
    execute_status_invalid_image,
    execute_status_memory_error,
    execute_status_invalid_stdout
} execute_status;

typedef struct {
    const char* (*os_name)() API;
    const char* (*os_version)() API;

    void (*exit)(int64_t code) API __attribute__((noreturn));
    // stdout_fd belongs to parent; closing it later turns child output into discard.
    execute_status (*execute)(const char* name, const char* script, uint64_t script_size, bool block_untrusted, uint64_t stdout_fd, uint64_t args_num, const char** args) API;

    bool (*display_book_tab)(uint64_t tab) API;
    bool (*display_release_tab)(uint64_t tab) API;
    void (*display_get_current_tab)(bool *visible, uint64_t *tab) API;
    bool (*console_write)(uint64_t tab, uint64_t size, const char *data, uint32_t color) API;
    bool (*console_flush)(uint64_t tab) API;
    bool (*console_set_bg_color)(uint64_t tab, uint32_t color) API;
    uint32_t (*graphics_width)() API;
    uint32_t (*graphics_height)() API;
    uint32_t (*graphics_pitch)() API;
    uint64_t (*graphics_size)() API;
    bool (*graphics_put_pixels)(uint64_t tab, const uint32_t *bb) API;

    // False means no bytes were written; userspace retries until the whole buffer fits.
    bool (*stdout_write)(uint64_t size, const void *buffer) API;
    uint64_t (*file_open)(const char *path, file_mode mode) API;
    bool (*file_close)(uint64_t fd) API;
    int64_t (*file_read)(uint64_t fd, uint64_t size, void *buffer) API;
    int64_t (*file_seek)(uint64_t fd, int64_t offset, file_seek_origin origin) API;

    void* (*memory_allocate_pages)(uint64_t pages_num) API;
    bool (*memory_free_pages)(void *ptr) API;

    void (*random_next)(uint64_t size, void *output) API;

    bool (*event_queue_pop)(event *output) API;
} api;
