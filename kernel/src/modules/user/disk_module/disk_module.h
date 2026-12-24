//
// Created by nikita on 06.12.2026.
//

#pragma once

#include "modules/user_module.h"
#include <shared/types.h>
#include "file_mode.h"
#include "file.h"
#include "file_seek.h"

extern const struct user_module_vtable disk_module_vtable;
extern struct disk_module disk_module;

file* disk_module_file_open(const char *path, file_mode mode);
bool disk_module_file_close(file *file);

uint64_t disk_module_file_size(file *file);

uint64_t disk_module_file_read(file *file, uint64_t size, void *buffer);
bool disk_module_file_write(file *file, uint64_t size, const void *buffer);
int64_t disk_module_file_seek(file *file, int64_t offset, file_seek_origin origin);
const void* disk_module_file_direct_read(file *file);
