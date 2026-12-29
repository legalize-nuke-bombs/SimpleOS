#pragma once

#include "modules/user_module.h"
#include <shared/types.h>
#include <kernel/file_mode.h>
#include "file.h"
#include <kernel/file_seek.h>

extern const struct user_module_vtable disk_module_vtable;
extern struct disk_module disk_module;

file_handle disk_module_file_open(const char *path, file_mode mode);
bool disk_module_file_retain(file_handle handle);
bool disk_module_file_close(file_handle handle);

uint64_t disk_module_file_size(file_handle handle);

int64_t disk_module_file_read(file_handle handle, uint64_t size, void *buffer);
int64_t disk_module_file_write(file_handle handle, uint64_t size, const void *buffer);
int64_t disk_module_file_seek(file_handle handle, int64_t offset, file_seek_origin origin);
const void* disk_module_file_direct_read(file_handle handle);
void* disk_module_file_direct_write(file_handle handle);

uint64_t disk_module_open_files_count();
uint64_t disk_module_files_lifetime_count();
