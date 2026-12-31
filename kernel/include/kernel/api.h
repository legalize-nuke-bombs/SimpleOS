#pragma once

#include <shared/types.h>
#include <kernel/fs/file_seek.h>
#include <kernel/fs/file_mode.h>
#include <kernel/task/task_execute_result.h>
#include <kernel/task/child_exit.h>
#include <kernel/task/task_representation.h>
#include <kernel/clock/clock_time.h>
#include "input/input_event.h"
#include <kernel/fs/file_offer.h>

#define SIMPLEOS_KAPI_ABI __attribute__((sysv_abi))

typedef struct api {
    void (*os_name)(const char **name, const char **version) SIMPLEOS_KAPI_ABI;
    bool (*reset)(uint32_t reset_type) SIMPLEOS_KAPI_ABI;

    void (*exit)(int64_t code) SIMPLEOS_KAPI_ABI __attribute__((noreturn));
    task_execute_result (*execute)(const char *name, const void *image, uint64_t image_size, bool block_untrusted, const uint64_t *stdio, uint64_t user_args_num, const char **user_args) SIMPLEOS_KAPI_ABI;
    child_exit_result (*take_any_child_exit)(child_exit *exit) SIMPLEOS_KAPI_ABI;
    child_exit_result (*take_specific_child_exit)(uint64_t pid, child_exit *exit) SIMPLEOS_KAPI_ABI;
    void (*tasks_count)(uint64_t *active_count, uint64_t *lifetime_count) SIMPLEOS_KAPI_ABI;
    void (*files_count)(uint64_t *opened_count, uint64_t *lifetime_count) SIMPLEOS_KAPI_ABI;
    uint64_t (*tasks_list)(task_representation *representations, uint64_t len) SIMPLEOS_KAPI_ABI;

    bool (*service_reserve)(const char *name) SIMPLEOS_KAPI_ABI;
    bool (*service_release)() SIMPLEOS_KAPI_ABI;
    uint64_t (*service_find)(const char *name) SIMPLEOS_KAPI_ABI;

    bool (*display_book_tab)(uint64_t tab) SIMPLEOS_KAPI_ABI;
    bool (*display_release_tab)(uint64_t tab) SIMPLEOS_KAPI_ABI;
    void (*display_get_current_tab)(bool *visible, uint64_t *tab) SIMPLEOS_KAPI_ABI;
    bool (*console_write)(uint64_t tab, uint64_t size, const char *data, uint32_t color) SIMPLEOS_KAPI_ABI;
    bool (*console_flush)(uint64_t tab) SIMPLEOS_KAPI_ABI;
    bool (*console_set_bg_color)(uint64_t tab, uint32_t color) SIMPLEOS_KAPI_ABI;
    uint32_t (*graphics_width)() SIMPLEOS_KAPI_ABI;
    uint32_t (*graphics_height)() SIMPLEOS_KAPI_ABI;
    uint32_t (*graphics_pitch)() SIMPLEOS_KAPI_ABI;
    uint64_t (*graphics_size)() SIMPLEOS_KAPI_ABI;
    bool (*graphics_put_pixels)(uint64_t tab, const uint32_t *pixels, uint64_t size_bytes) SIMPLEOS_KAPI_ABI;
    bool (*input_read)(input_event *event) SIMPLEOS_KAPI_ABI;

    int64_t (*file_open)(const char *path, file_mode mode) SIMPLEOS_KAPI_ABI;
    bool (*file_close)(uint64_t fd) SIMPLEOS_KAPI_ABI;
    int64_t (*file_read)(uint64_t fd, uint64_t size, void *buffer) SIMPLEOS_KAPI_ABI;
    int64_t (*file_write)(uint64_t fd, uint64_t size, const void *buffer) SIMPLEOS_KAPI_ABI;
    int64_t (*file_seek)(uint64_t fd, int64_t offset, file_seek_origin origin) SIMPLEOS_KAPI_ABI;
    int64_t (*file_size)(uint64_t fd) SIMPLEOS_KAPI_ABI;
    int64_t (*pipe_create)(uint64_t capacity, uint64_t record_size) SIMPLEOS_KAPI_ABI;
    int64_t (*pipe_open)(uint64_t fd, file_access access) SIMPLEOS_KAPI_ABI;
    int64_t (*shm_create)(uint64_t size) SIMPLEOS_KAPI_ABI;
    int64_t (*shm_open)(uint64_t fd, file_access access) SIMPLEOS_KAPI_ABI;
    const void* (*file_direct_read)(uint64_t fd) SIMPLEOS_KAPI_ABI;
    void* (*file_direct_write)(uint64_t fd) SIMPLEOS_KAPI_ABI;
    bool (*file_share)(uint64_t target_pid, uint64_t count, const uint64_t *fds) SIMPLEOS_KAPI_ABI;
    file_share_result (*file_share_next)(file_offer_inbox_entry *entry) SIMPLEOS_KAPI_ABI;
    bool (*file_share_accept)(uint64_t source_pid, uint64_t offer_id, uint64_t count, uint64_t *fds) SIMPLEOS_KAPI_ABI;
    bool (*file_share_reject)(uint64_t source_pid, uint64_t offer_id) SIMPLEOS_KAPI_ABI;

    void* (*memory_allocate_pages)(uint64_t pages_num) SIMPLEOS_KAPI_ABI;
    bool (*memory_free_pages)(void *ptr) SIMPLEOS_KAPI_ABI;
    bool (*memory_free_pages_range)(void *ptr, uint64_t size) SIMPLEOS_KAPI_ABI;
    uint64_t (*memory_get_allocation_size)(void *ptr) SIMPLEOS_KAPI_ABI;
    void (*memory_get_stats)(uint64_t *used_bytes, uint64_t *total_managed_bytes, uint64_t *total_all_bytes) SIMPLEOS_KAPI_ABI;

    bool (*interruptions_count)(uint64_t *calls_count_arr, uint64_t capacity) SIMPLEOS_KAPI_ABI;

    bool (*random_next)(uint64_t size, void *output) SIMPLEOS_KAPI_ABI;

    bool (*clock_get_time)(clock_time *time) SIMPLEOS_KAPI_ABI;
    bool (*clock_get_ns)(uint64_t *ns) SIMPLEOS_KAPI_ABI;
} api;
