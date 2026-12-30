#pragma once

#include <shared/types.h>
#include <kernel/fs/file_mode.h>
#include <kernel/fs/file_seek.h>


typedef struct file file;


typedef struct file_vtable {
    uint64_t instance_size;
    void (*on_destroy)(file *this);

    uint64_t (*size)(file *this);
    int64_t (*read)(file *this, uint64_t size, void *buffer);
    int64_t (*write)(file *this, uint64_t size, const void *buffer);
    int64_t (*seek)(file *this, int64_t offset, file_seek_origin origin);
    const void* (*direct_read)(file *this);
} file_vtable;

typedef struct file {
    const file_vtable *vtable;
    uint64_t references;
    file_access access;
} file;


file* file_create(const file_vtable *vtable, file_access access);
bool file_retain(file *this);
bool file_close(file *this);

int64_t file_size(file *this);
int64_t file_read(file *this, uint64_t size, void *buffer);
int64_t file_write(file *this, uint64_t size, const void *buffer);
int64_t file_seek(file *this, int64_t offset, file_seek_origin origin);
const void* file_direct_read(file *this);

void file_get_stats(uint64_t *opened_count, uint64_t *lifetime_count);
