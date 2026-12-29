#pragma once

#include <shared/types.h>
#include <kernel/file_seek.h>
#include "filesystem_init_context.h"
#include <kernel/file_mode.h>
#include "file.h"

struct filesystem;
typedef struct filesystem filesystem;

typedef struct {
    const char *name;
    uint64_t size;

    bool (*on_create)(filesystem *this, filesystem_init_context *context);
    void (*on_destroy)(filesystem *this);

    file* (*file_open)(filesystem *this, const char *path, file_mode mode);
    bool (*file_close)(filesystem *this, file *file);

    uint64_t (*file_size)(filesystem *this, file *file);

    uint64_t (*file_read)(filesystem *this, file *file, uint64_t size, void *buffer);
    int64_t (*file_write)(filesystem *this, file *file, uint64_t size, const void *buffer);
    int64_t (*file_seek)(filesystem *this, file *file, int64_t offset, file_seek_origin origin);
    const void* (*file_direct_read)(filesystem *this, file *file);
    void* (*file_direct_write)(filesystem *this, file *file);
} filesystem_vtable;

struct filesystem {
    const filesystem_vtable *vtable;
};

filesystem* filesystem_create(const filesystem_vtable *vtable, filesystem_init_context *context);
void filesystem_destroy(filesystem *this);

const char* filesystem_get_name(const filesystem *this);

file* filesystem_file_open(filesystem *this, const char *path, file_mode mode);
bool filesystem_file_close(filesystem *this, file *file);

uint64_t filesystem_file_size(filesystem *this, file *file);
uint64_t filesystem_file_read(filesystem *this, file *file, uint64_t size, void *buffer);
int64_t filesystem_file_write(filesystem *this, file *file, uint64_t size, const void *buffer);
int64_t filesystem_file_seek(filesystem *this, file *file, int64_t offset, file_seek_origin origin);
const void* filesystem_file_direct_read(filesystem *this, file *file);
void* filesystem_file_direct_write(filesystem *this, file *file);
