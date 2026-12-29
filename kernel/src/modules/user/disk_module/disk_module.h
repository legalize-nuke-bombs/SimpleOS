#pragma once

#include "modules/user_module.h"
#include <shared/types.h>
#include <kernel/file_mode.h>
#include "file.h"
#include <kernel/file_seek.h>
#include <shared/tdict.h>
#include <shared/hash.h>
#include "filesystem.h"
#include "modules/user/heap_module/heap_module.h"

extern const struct user_module_vtable disk_module_vtable;
extern struct disk_module disk_module;

typedef struct open_file {
    filesystem *fs;
    file *file;
    uint64_t references;
} open_file;
static uint64_t open_files_hash_fn(const uint64_t *key) {
    return hash_u64(*key);
}
static bool open_files_equals_fn(const uint64_t *a, const uint64_t *b) {
    return *a == *b;
}
TDICT_DEFINE(open_files, uint64_t, open_file, open_files_hash_fn, open_files_equals_fn, heap_module_allocate, heap_module_free);


file_handle disk_module_file_open(const char *path, file_mode mode);
bool disk_module_file_retain(file_handle handle);
bool disk_module_file_close(file_handle handle);

uint64_t disk_module_file_size(file_handle handle);

uint64_t disk_module_file_read(file_handle handle, uint64_t size, void *buffer);
int64_t disk_module_file_write(file_handle handle, uint64_t size, const void *buffer);
int64_t disk_module_file_seek(file_handle handle, int64_t offset, file_seek_origin origin);
const void* disk_module_file_direct_read(file_handle handle);
void* disk_module_file_direct_write(file_handle handle);

open_files* disk_module_get_open_files();
uint64_t disk_module_files_lifetime_count();
