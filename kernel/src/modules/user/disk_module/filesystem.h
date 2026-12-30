#pragma once

#include <shared/types.h>
#include "filesystem_init_context.h"
#include <kernel/fs/file_mode.h>
#include <kernel/fs/file_error.h>
#include "file/file.h"


typedef struct filesystem filesystem;


typedef struct filesystem_vtable {
    const char *name;
    uint64_t instance_size;

    bool (*on_create)(filesystem *this, filesystem_init_context *context);
    void (*on_destroy)(filesystem *this);

    file* (*file_open)(filesystem *this, const char *path, file_mode mode, file_error *error);
} filesystem_vtable;

typedef struct filesystem {
    const filesystem_vtable *vtable;
} filesystem;


filesystem* filesystem_create(const filesystem_vtable *vtable, filesystem_init_context *context);
void filesystem_destroy(filesystem *this);

file* filesystem_file_open(filesystem *this, const char *path, file_mode mode, file_error *error);
