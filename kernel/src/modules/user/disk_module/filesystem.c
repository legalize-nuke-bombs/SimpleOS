//
// Created by nikita on 18.12.2026.
//

#include "filesystem.h"

#include "modules/core/logger_module/logger_module.h"
#include "modules/user/heap_module/heap_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"


filesystem* filesystem_create(const filesystem_vtable *vtable, filesystem_init_context *context) {
    const char* name = vtable->name ? vtable->name : "(null)";
    if (vtable == NULL) {
        LOG(WARN, "Filesystem %s was not created: vtable is null", name);
        return NULL;
    }
    if (vtable->size < sizeof(filesystem)) {
        LOG(WARN, "Filesystem %s was not created: invalid child class size", name);
        return NULL;
    }
    filesystem *this = CALLOC(vtable->size);
    if (this == NULL) {
        LOG(WARN, "Filesystem %s was not created: out of memory", name);
        return NULL;
    }
    this->vtable = vtable;
    if (this->vtable->on_create) {
        if (!this->vtable->on_create(this, context)) {
            LOG(WARN, "Filesystem %s was not created: child class error", name);
            FREE(this);
            return NULL;
        }
    }
    return this;
}

void filesystem_destroy(filesystem *this) {
    if (this->vtable->on_destroy) {
        this->vtable->on_destroy(this);
    }
    FREE(this);
}

const char* filesystem_get_name(const filesystem *this) {
    if (this == NULL) {
        return "(null)";
    }
    return this->vtable->name ? this->vtable->name : "(null)";
}

file* filesystem_file_open(filesystem *this, const char *path, const file_mode mode) {
    if (this == NULL || path == NULL) {
        return NULL;
    }
    file *file = this->vtable->file_open ? this->vtable->file_open(this, path, mode) : NULL;
    if (file) {
        file->fs = this;
    }
    return file;
}

bool filesystem_file_close(file *file) {
    if (file == NULL || file->fs == NULL) {
        return false;
    }
    filesystem *this = file->fs;
    if (!this->vtable->file_close) {
        return false;
    }
    file->fs = NULL;
    return this->vtable->file_close(this, file);
}

uint64_t filesystem_file_size(file *file) {
    if (file == NULL || file->fs == NULL) {
        return 0;
    }
    filesystem *this = file->fs;
    return this->vtable->file_size ? this->vtable->file_size(this, file) : 0;
}

uint64_t filesystem_file_read(file *file, const uint64_t size, void *buffer) {
    if (file == NULL || file->fs == NULL || size == 0 || buffer == NULL) {
        return 0;
    }
    filesystem *this = file->fs;
    return this->vtable->file_read ? this->vtable->file_read(this, file, size, buffer) : 0;
}
bool filesystem_file_write(file *file, const uint64_t size, const void *buffer) {
    if (file == NULL || file->fs == NULL || (buffer == NULL && size != 0)) {
        return false;
    }
    filesystem *this = file->fs;
    return this->vtable->file_write ? this->vtable->file_write(this, file, size, buffer) : false;
}
int64_t filesystem_file_seek(file *file, const int64_t offset, const file_seek_origin origin) {
    if (file == NULL || file->fs == NULL) {
        return -1;
    }
    filesystem *this = file->fs;
    return this->vtable->file_seek ? this->vtable->file_seek(this, file, offset, origin) : -1;
}
const void* filesystem_file_direct_read(file *file) {
    if (file == NULL || file->fs == NULL) {
        return NULL;
    }
    filesystem *this = file->fs;
    return this->vtable->file_direct_read ? this->vtable->file_direct_read(this, file) : NULL;
}
