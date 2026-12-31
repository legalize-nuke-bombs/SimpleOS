#pragma once

#include <shared/tlist.h>
#include "file/file.h"
#include <kernel/fs/file_seek.h>
#include <kernel/fs/file_mode.h>
#include <kernel/fs/file_error.h>
#include "modules/user/heap_module/heap_module.h"


TLIST_DEFINE(task_file_list, file*, heap_module_allocate, heap_module_free);


typedef struct task_files {
    task_file_list files;
    uint64_t files_count;
} task_files;


void task_files_create(task_files *this);
void task_files_destroy(task_files *this);

file* task_files_get_file(const task_files *this, uint64_t fd);
bool task_files_install(task_files *this, uint64_t fd, file *file);
uint64_t task_files_install_first_free(task_files *this, file *file);
int64_t task_files_open(task_files *this, const char *path, file_mode mode);
file_error task_files_clone_stdio(task_files *this, const task_files *source, const uint64_t stdio[3]);
bool task_files_install_group(task_files *this, uint64_t count, file *const *files, uint64_t *fds);
bool task_files_close(task_files *this, uint64_t fd);
int64_t task_files_read(task_files *this, uint64_t fd, uint64_t size, void *buffer);
int64_t task_files_write(task_files *this, uint64_t fd, uint64_t size, const void *buffer);
int64_t task_files_seek(task_files *this, uint64_t fd, int64_t offset, file_seek_origin origin);
int64_t task_files_size(const task_files *this, uint64_t fd);
