#pragma once

#include <shared/tlist.h>
#include "modules/user/disk_module/file.h"
#include "../disk_module/file_seek.h"
#include "modules/user/heap_module/heap_module.h"
#include "../disk_module/file_mode.h"

TLIST_DEFINE(task_files, file_handle, MALLOC, FREE);
TLIST_DEFINE(task_allocations, void*, MALLOC, FREE);

struct task_resources {
    task_files files;
    task_allocations allocations;
};

void task_resources_create(struct task_resources *this);
void task_resources_destroy(struct task_resources *this);

file_handle task_resources_get_file_handle(const struct task_resources *this, uint64_t fd);
bool task_resources_file_install(struct task_resources *this, uint64_t fd, file_handle handle);
uint64_t task_resources_file_install_first_free(struct task_resources *this, file_handle handle);
uint64_t task_resources_file_open(struct task_resources *this, const char *path, file_mode mode);
bool task_resources_file_close(struct task_resources *this, uint64_t fd);
int64_t task_resources_file_read(const struct task_resources *this, uint64_t fd, uint64_t size, void *buffer);
int64_t task_resources_file_write(struct task_resources *this, uint64_t fd, uint64_t size, const void *buffer);
int64_t task_resources_file_seek(const struct task_resources *this, uint64_t fd, int64_t offset, file_seek_origin origin);
uint64_t task_resources_file_size(const struct task_resources *this, uint64_t fd);
const void* task_resources_file_direct_read(const struct task_resources *this, uint64_t fd);
void* task_resources_file_direct_write(const struct task_resources *this, uint64_t fd);

void* task_resources_allocate_pages(struct task_resources *this, uint64_t pages_num);
bool task_resources_free_pages(struct task_resources *this, void *ptr);
