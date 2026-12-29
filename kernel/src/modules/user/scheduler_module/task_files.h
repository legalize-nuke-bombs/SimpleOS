#pragma once

#include <shared/tlist.h>
#include "modules/user/disk_module/file.h"
#include "modules/user/disk_module/file_seek.h"
#include "modules/user/disk_module/file_mode.h"
#include "modules/user/heap_module/heap_module.h"
#include "file_offers.h"


TLIST_DEFINE(task_file_list, file_handle, MALLOC, FREE);

typedef struct task_files {
    task_file_list files;
    file_offers offers;
} task_files;

void task_files_create(task_files *this);
void task_files_destroy(task_files *this);

file_handle task_files_get_file(const task_files *this, uint64_t fd);
bool task_files_install(task_files *this, uint64_t fd, file_handle file);
uint64_t task_files_install_first_free(task_files *this, file_handle file);
uint64_t task_files_open(task_files *this, const char *path, file_mode mode);
bool task_files_close(task_files *this, uint64_t fd);
int64_t task_files_read(task_files *this, uint64_t fd, uint64_t size, void *buffer);
int64_t task_files_write(task_files *this, uint64_t fd, uint64_t size, const void *buffer);
int64_t task_files_seek(task_files *this, uint64_t fd, int64_t offset, file_seek_origin origin);
uint64_t task_files_size(const task_files *this, uint64_t fd);
const void* task_files_direct_read(const task_files *this, uint64_t fd);
void* task_files_direct_write(const task_files *this, uint64_t fd);

bool task_files_create_offer(task_files *this, uint64_t source_pid, uint64_t target_pid, uint64_t count, const uint64_t *source_fds, event_reliable_files_shared *event);
const file_offer* task_files_get_offer(const task_files *this, uint64_t offer_id);
bool task_files_remove_offer(task_files *this, uint64_t offer_id);
