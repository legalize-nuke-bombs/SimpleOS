//
// Created by nikita on 18.12.2026.
//

#include "initramfs.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/string.h>
#include <shared/memory.h>
#include "modules/core/logger_module/logger_module.h"


typedef struct initramfs_file {
    const boot_initramfs_file *record;
    uint64_t cursor;
} initramfs_file;

typedef struct initramfs {
    filesystem base;
    const boot_initramfs *initramfs;
} initramfs;


static const boot_initramfs_file *initramfs_try_find_file(const initramfs *this, const char *name) {
    if (name == NULL) {
        return NULL;
    }
    for (uint64_t i = 0; i < this->initramfs->files_num; i++) {
        if (strcmp(this->initramfs->files[i].name, name) == 0) {
            return &this->initramfs->files[i];
        }
    }
    return NULL;
}

static bool initramfs_on_create(filesystem *base, filesystem_init_context *context) {
    if (context == NULL || context->initramfs == NULL) {
        return false;
    }
    initramfs *this = (initramfs*)base;
    this->initramfs = context->initramfs;
    LOG(INFO, "Initramfs registered %llu files", (unsigned long long)this->initramfs->files_num);
    return true;
}

static file* initramfs_file_open(filesystem *base, const char *path, const file_mode mode, file_error *error) {
    const boot_initramfs_file *record = initramfs_try_find_file((const initramfs*)base, path);
    if (mode.existence == file_must_be_new && record != NULL) {
        if (error) {
            *error = file_error_already_exists;
        }
        return NULL;
    }
    if (mode.access != file_access_read_only || mode.initial_content != file_content_preserve || mode.append) {
        if (error) {
            *error = file_error_read_only;
        }
        return NULL;
    }
    if (record == NULL) {
        if (error) {
            *error = mode.existence == file_must_exist ? file_error_not_found : file_error_read_only;
        }
        return NULL;
    }

    initramfs_file *f = heap_module_allocate0(sizeof(initramfs_file));
    if (f == NULL) {
        if (error) {
            *error = file_error_memory;
        }
        return NULL;
    }
    f->record = record;
    if (error) {
        *error = file_error_ok;
    }
    return (file*)f;
}
static void initramfs_file_close(filesystem *base, file *bf) {
    heap_module_free(bf);
}

static uint64_t initramfs_file_size(filesystem *base, file *bf) {
    initramfs_file *f = (initramfs_file*)bf;
    return f->record->size;
}

static int64_t initramfs_file_read(filesystem *base, file *bf, const uint64_t size, void *buffer) {
    initramfs_file *f = (initramfs_file*)bf;
    if (f->cursor >= f->record->size) {
        return 0;
    }
    const uint64_t remaining = f->record->size - f->cursor;
    const uint64_t to_read = size < remaining ? size : remaining;
    memcpy(buffer, (const uint8_t*)f->record->data + f->cursor, to_read);
    f->cursor += to_read;
    return (int64_t)to_read;
}
static int64_t initramfs_file_seek(filesystem *base, file *bf, const int64_t offset, const file_seek_origin origin) {
    initramfs_file *f = (initramfs_file*)bf;
    return file_seek_apply(&f->cursor, f->record->size, offset, origin);
}
static const void* initramfs_file_direct_read(filesystem *base, file *bf) {
    const initramfs_file *f = (const initramfs_file*)bf;
    return f->record->data;
}


const filesystem_vtable initramfs_vtable = {
    .name = "initramfs",
    .instance_size = sizeof(initramfs),
    .on_create = initramfs_on_create,
    .file_open = initramfs_file_open,
    .file_close = initramfs_file_close,
    .file_size = initramfs_file_size,
    .file_read = initramfs_file_read,
    .file_seek = initramfs_file_seek,
    .file_direct_read = initramfs_file_direct_read
};
