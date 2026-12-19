//
// Created by nikita on 18.12.2026.
//

#ifndef SIMPLEOS_FILESYSTEM_H
#define SIMPLEOS_FILESYSTEM_H

#include "../../../lib/types.h"
#include "filesystem_init_context.h"
#include "file_mode.h"

struct file;
typedef struct file file;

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

    uint64_t (*file_write)(filesystem *this, file *file, const void *buffer, uint64_t size);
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

uint64_t filesystem_file_write(filesystem *this, file *file, const void *buffer, uint64_t size);

#endif //SIMPLEOS_FILESYSTEM_H
