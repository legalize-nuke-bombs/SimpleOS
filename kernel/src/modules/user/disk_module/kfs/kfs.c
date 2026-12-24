//
// Created by nikita on 18.12.2026.
//

#include "kfs.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/string.h>
#include <shared/memory.h>
#include <shared/limits.h>
#include "modules/core/logger_module/logger_module.h"


typedef struct {
    file base;
    file_mode mode;
    const boot_file *record;
    uint64_t iterator;
} kfs_file;

typedef struct {
    filesystem base;
    const boot_ram_fs *ram_fs;
    // TODO initramfs как будто более подходящее название
} kfs;


static const boot_file *kfs_try_find_file(const kfs *this, const char *name) {
    if (name == NULL) {
        return NULL;
    }
    for (uint64_t i = 0; i < this->ram_fs->files_num; i++) {
        if (strcmp(this->ram_fs->files[i].name, name) == 0) {
            return &this->ram_fs->files[i];
        }
    }
    return NULL;
}

static bool kfs_on_create(filesystem *base, filesystem_init_context *context) {
    if (context == NULL || context->ram_fs == NULL) {
        return false;
    }
    kfs *this = (kfs*)base;
    this->ram_fs = context->ram_fs;
    LOG(INFO, "KFS registered %llu files", this->ram_fs->files_num);
    return true;
}
static void kfs_on_destroy(filesystem *base) {
}

static file* kfs_file_open(filesystem *base, const char *path, const file_mode mode) {
    if (mode != file_mode_read) {
        return NULL;
    }
    const boot_file *record = kfs_try_find_file((const kfs*)base, path);
    if (record == NULL) {
        return NULL;
    }
    kfs_file *f = CALLOC(sizeof(kfs_file));
    if (f == NULL) {
        return NULL;
    }
    f->base.fs = base;
    f->mode = mode;
    f->record = record;
    return (file*)f;
}
static bool kfs_file_close(filesystem *base, file *bf) {
    FREE(bf);
    return true;
}

static uint64_t kfs_file_size(filesystem *base, file *bf) {
    kfs_file *f = (kfs_file*)bf;
    return f->record->size;
}

static uint64_t kfs_file_read(filesystem *base, file *bf, const uint64_t size, void *buffer) {
    kfs_file *f = (kfs_file*)bf;
    if (f->iterator >= f->record->size) {
        return 0;
    }
    const uint64_t remaining = f->record->size - f->iterator;
    const uint64_t to_read = size < remaining ? size : remaining;
    memcpy(buffer, (const uint8_t*)f->record->data + f->iterator, to_read);
    f->iterator += to_read;
    return to_read;
}
static int64_t kfs_file_seek(filesystem *base, file *bf, const int64_t offset, const file_seek_origin origin) {
    kfs_file *f = (kfs_file*)bf;
    uint64_t base_position;
    switch (origin) {
        case file_seek_set:
            base_position = 0;
            break;
        case file_seek_current:
            base_position = f->iterator;
            break;
        case file_seek_end:
            base_position = f->record->size;
            break;
        default:
            return -1;
    }

    uint64_t position;
    if (offset < 0) {
        const uint64_t decrement = (uint64_t)(-(offset + 1)) + 1;
        if (decrement > base_position) {
            return -1;
        }
        position = base_position - decrement;
    } else {
        const uint64_t increment = (uint64_t)offset;
        if (increment > UINT64_MAX - base_position) {
            return -1;
        }
        position = base_position + increment;
    }
    if (position > INT64_MAX) {
        return -1;
    }

    f->iterator = position;
    return (int64_t)position;
}
static const void* kfs_file_direct_read(filesystem *base, file *bf) {
    const kfs_file *f = (kfs_file*)bf;
    return f->record->data;
}


const filesystem_vtable kfs_vtable = {
    .name = "kfs",
    .size = sizeof(kfs),
    .on_create = kfs_on_create,
    .on_destroy = kfs_on_destroy,
    .file_open = kfs_file_open,
    .file_close = kfs_file_close,
    .file_size = kfs_file_size,
    .file_read = kfs_file_read,
    .file_seek = kfs_file_seek,
    .file_direct_read = kfs_file_direct_read
};
