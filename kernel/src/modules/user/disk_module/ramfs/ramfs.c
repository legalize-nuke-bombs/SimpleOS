#include "ramfs.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/memory.h>
#include <shared/limits.h>


typedef struct ramfs_file {
    uint8_t *data;
    uint64_t size;
    uint64_t cursor;
} ramfs_file;

typedef struct ramfs {
    filesystem base;
} ramfs;


static file* ramfs_file_open(filesystem *base, const char *path, const file_mode mode) {
    if (mode.access != file_access_read_write || mode.existence == file_must_exist) {
        return NULL;
    }
    if (!mode.handle.has_max_size || mode.handle.max_size == 0 || mode.handle.max_size > INT64_MAX) {
        return NULL;
    }
    if (mode.handle.append || mode.handle.rewrite_on_overflow || mode.handle.clear_on_overflow || mode.handle.has_record_size) {
        return NULL;
    }

    ramfs_file *f = heap_module_allocate0(sizeof(ramfs_file));
    if (f == NULL) {
        return NULL;
    }
    f->data = heap_module_allocate0(mode.handle.max_size);
    if (f->data == NULL) {
        heap_module_free(f);
        return NULL;
    }
    f->size = mode.handle.max_size;
    return (file*)f;
}
static void ramfs_file_close(filesystem *base, file *bf) {
    ramfs_file *f = (ramfs_file*)bf;
    heap_module_free(f->data);
    heap_module_free(f);
}

static uint64_t ramfs_file_size(filesystem *base, file *bf) {
    const ramfs_file *f = (const ramfs_file*)bf;
    return f->size;
}
static int64_t ramfs_file_read(filesystem *base, file *bf, const uint64_t size, void *buffer) {
    ramfs_file *f = (ramfs_file*)bf;
    if (f->cursor >= f->size) {
        return 0;
    }
    const uint64_t remaining = f->size - f->cursor;
    const uint64_t to_read = size < remaining ? size : remaining;
    memcpy(buffer, f->data + f->cursor, to_read);
    f->cursor += to_read;
    return (int64_t)to_read;
}
static int64_t ramfs_file_write(filesystem *base, file *bf, const uint64_t size, const void *buffer) {
    ramfs_file *f = (ramfs_file*)bf;
    if (f->cursor >= f->size) {
        return size ? -1 : 0;
    }
    const uint64_t remaining = f->size - f->cursor;
    const uint64_t to_write = size < remaining ? size : remaining;
    memcpy(f->data + f->cursor, buffer, to_write);
    f->cursor += to_write;
    return (int64_t)to_write;
}
static int64_t ramfs_file_seek(filesystem *base, file *bf, const int64_t offset, const file_seek_origin origin) {
    ramfs_file *f = (ramfs_file*)bf;
    return file_seek_apply(&f->cursor, f->size, offset, origin);
}
static const void* ramfs_file_direct_read(filesystem *base, file *bf) {
    const ramfs_file *f = (const ramfs_file*)bf;
    return f->data;
}
static void* ramfs_file_direct_write(filesystem *base, file *bf) {
    ramfs_file *f = (ramfs_file*)bf;
    return f->data;
}


const filesystem_vtable ramfs_vtable = {
    .name = "ramfs",
    .instance_size = sizeof(ramfs),
    .file_open = ramfs_file_open,
    .file_close = ramfs_file_close,
    .file_size = ramfs_file_size,
    .file_read = ramfs_file_read,
    .file_write = ramfs_file_write,
    .file_seek = ramfs_file_seek,
    .file_direct_read = ramfs_file_direct_read,
    .file_direct_write = ramfs_file_direct_write
};
