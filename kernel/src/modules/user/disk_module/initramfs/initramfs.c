//
// Created by nikita on 18.12.2026.
//

#include "initramfs.h"
#include <shared/string.h>
#include <shared/memory.h>
#include "modules/core/logger_module/logger_module.h"


typedef struct initramfs_file {
    file base;
    const boot_initramfs_file *record;
    uint64_t cursor;
} initramfs_file;

typedef struct initramfs {
    filesystem base;
    const boot_initramfs *initramfs;
} initramfs;


static const file_vtable initramfs_open_file_vtable;


static const boot_initramfs_file *initramfs_try_find_file(const initramfs *this, const char *name) {
    if (name == nullptr) {
        return nullptr;
    }
    for (uint64_t i = 0; i < this->initramfs->files_num; i++) {
        if (strcmp(this->initramfs->files[i].name, name) == 0) {
            return &this->initramfs->files[i];
        }
    }
    return nullptr;
}

static bool initramfs_on_create(filesystem *base, filesystem_init_context *context) {
    if (context == nullptr || context->initramfs == nullptr) {
        return false;
    }
    initramfs *this = (initramfs*)base;
    this->initramfs = context->initramfs;
    LOG(INFO, "Initramfs registered %llu files", (unsigned long long)this->initramfs->files_num);
    return true;
}

static bool initramfs_open_file_on_create(file *base, void *context) {
    if (context == nullptr) {
        return false;
    }
    ((initramfs_file*)base)->record = context;
    return true;
}

static file* initramfs_file_open(filesystem *base, const char *path, const file_mode mode, file_error *error) {
    const boot_initramfs_file *record = initramfs_try_find_file((const initramfs*)base, path);
    if (mode.existence == file_must_be_new && record != nullptr) {
        if (error) {
            *error = file_error_already_exists;
        }
        return nullptr;
    }
    if (mode.access != file_access_read_only || mode.initial_content != file_content_preserve || mode.append) {
        if (error) {
            *error = file_error_read_only;
        }
        return nullptr;
    }
    if (record == nullptr) {
        if (error) {
            *error = mode.existence == file_must_exist ? file_error_not_found : file_error_read_only;
        }
        return nullptr;
    }

    file *opened = file_create(&initramfs_open_file_vtable, mode.access, (void*)record);
    if (opened == nullptr) {
        if (error) {
            *error = file_error_memory;
        }
        return nullptr;
    }
    if (error) {
        *error = file_error_ok;
    }
    return opened;
}

static uint64_t initramfs_file_size(file *base) {
    initramfs_file *this = (initramfs_file*)base;
    return this->record->size;
}
static int64_t initramfs_file_read(file *base, const uint64_t size, void *buffer) {
    initramfs_file *this = (initramfs_file*)base;
    if (this->cursor >= this->record->size) {
        return 0;
    }
    const uint64_t remaining = this->record->size - this->cursor;
    const uint64_t to_read = size < remaining ? size : remaining;
    memcpy(buffer, (const uint8_t*)this->record->data + this->cursor, to_read);
    this->cursor += to_read;
    return (int64_t)to_read;
}
static int64_t initramfs_file_seek(file *base, const int64_t offset, const file_seek_origin origin) {
    initramfs_file *this = (initramfs_file*)base;
    return file_seek_apply(&this->cursor, this->record->size, offset, origin);
}
static const void* initramfs_file_direct_read(file *base) {
    const initramfs_file *this = (const initramfs_file*)base;
    return this->record->data;
}


static const file_vtable initramfs_open_file_vtable = {
    .size = sizeof(initramfs_file),
    .on_create = initramfs_open_file_on_create,
    .get_size = initramfs_file_size,
    .read = initramfs_file_read,
    .seek = initramfs_file_seek,
    .direct_read = initramfs_file_direct_read,
};

const filesystem_vtable initramfs_vtable = {
    .name = "initramfs",
    .size = sizeof(initramfs),
    .on_create = initramfs_on_create,
    .file_open = initramfs_file_open,
};
