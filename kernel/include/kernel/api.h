#pragma once

#include <shared/types.h>
#include "file_seek.h"
#include "file_mode.h"
#include "task_execute_result.h"
#include "child_exit.h"
#include "port.h"
#include "clock_time.h"

#define API __attribute__((sysv_abi))

#define FD_INVALID 0
#define FD_STDIN 1
#define FD_STDOUT 2
#define FD_STDERR 3
#define FD_INPUT 4
#define FD_FILE_OFFER_INBOX 5
#define FD_FIRST_FREE (FD_FILE_OFFER_INBOX + 1)

typedef struct {
    void (*os_name)(const char **name, const char **version) API;
    bool (*reset)(uint32_t reset_type) API;

    void (*exit)(int64_t code) API __attribute__((noreturn));
    task_execute_result (*execute)(const char* name, const char* script, uint64_t script_size, bool block_untrusted, uint64_t stdout_pid, uint64_t stderr_pid, uint64_t user_args_num, const char** user_args) API;
    child_exit_result (*take_any_child_exit)(child_exit *exit) API;
    child_exit_result (*take_specific_child_exit)(uint64_t pid, child_exit *exit) API;
    bool (*task_is_alive)(uint64_t pid) API;
    // TODO: Add a process manager API.

    bool (*port_create)(uint64_t capacity) API;
    void (*port_destroy)() API;
    port_send_result (*port_send)(uint64_t target_pid, uint16_t channel, uint64_t size, const void *data) API;
    port_receive_result (*port_receive)(void *buffer, uint64_t capacity, port_message_info *info) API;

    bool (*service_reserve)(const char *name) API;
    bool (*service_release)() API;
    uint64_t (*service_find)(const char *name) API;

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
    bool (*graphics_put_pixels)(uint64_t tab, const uint32_t *pixels) API;

    uint64_t (*file_open)(const char *path, file_mode mode) API;
    bool (*file_close)(uint64_t fd) API;
    int64_t (*file_read)(uint64_t fd, uint64_t size, void *buffer) API;
    int64_t (*file_write)(uint64_t fd, uint64_t size, const void *buffer) API;
    int64_t (*file_seek)(uint64_t fd, int64_t offset, file_seek_origin origin) API;
    uint64_t (*file_size)(uint64_t fd) API;
    const void* (*file_direct_read)(uint64_t fd) API;
    void* (*file_direct_write)(uint64_t fd) API;
    bool (*file_share)(uint64_t target_pid, uint64_t count, const uint64_t *fds) API;
    bool (*file_share_accept)(uint64_t source_pid, uint64_t offer_id, uint64_t count, uint64_t *fds) API;
    bool (*file_share_reject)(uint64_t source_pid, uint64_t offer_id) API;
    void (*files_count)(uint64_t *files_opened_count, uint64_t *files_lifetime_count) API;

    void* (*memory_allocate_pages)(uint64_t pages_num) API;
    bool (*memory_free_pages)(void *ptr) API;
    bool (*memory_free_pages_range)(void *ptr, uint64_t size) API;
    uint64_t (*memory_get_allocation_size)(void *ptr) API;
    void (*memory_get_stats)(uint64_t *used, uint64_t *total_available, uint64_t *total_all) API;

    void (*interruptions_count)(uint64_t *calls_count_arr) API;

    void (*random_next)(uint64_t size, void *output) API;

    void (*clock_get_time)(clock_time *time) API;
    void (*clock_get_ns)(uint64_t *ns) API;
} api;
