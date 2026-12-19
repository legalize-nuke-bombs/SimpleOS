//
// Created by nikita on 18.12.2026.
//

#include "filesystem.h"
#include "../heap_module/heap_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"



static const char* name = "filesystem";


filesystem* filesystem_create(const filesystem_vtable *vtable, filesystem_init_context *context) {
    if (vtable == NULL) {
        PANIC(name, "Filesystem vtable is null");
        return NULL;
    }
    if (vtable->size < sizeof(filesystem)) {
        PANIC(name, "Bad filesystem object size");
        return NULL;
    }
    filesystem *this = CALLOC(vtable->size);
    if (this == NULL) {
        LOG(WARN, "Filesystem was not created (out of memory)");
        return NULL;
    }
    this->vtable = vtable;
    if (this->vtable->on_create) {
        if (!this->vtable->on_create(this, context)) {
            LOG(WARN, "Filesystem was not created (child class error)");
            FREE(this);
            return NULL;
        }
    }
    return this;
}
void filesystem_destroy(filesystem *this) {
    if (this == NULL) {
        return;
    }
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
    return this->vtable->file_open ? this->vtable->file_open(this, path, mode) : NULL;
}
bool filesystem_file_close(filesystem *this, file *file) {
    if (this == NULL || file == NULL) {
        return false;
    }
    return this->vtable->file_close ? this->vtable->file_close(this, file) : false;
}

uint64_t filesystem_file_size(filesystem *this, file *file) {
    if (this == NULL || file == NULL) {
        return 0;
    }
    return this->vtable->file_size ? this->vtable->file_size(this, file) : 0;
}
uint64_t filesystem_file_read(filesystem *this, file *file, const uint64_t size, void *buffer) {
    if (this == NULL || file == NULL || size == 0 || buffer == NULL) {
        return 0;
    }
    return this->vtable->file_read ? this->vtable->file_read(this, file, size, buffer) : 0;
}

uint64_t filesystem_file_write(filesystem *this, file *file, const void *buffer, const uint64_t size) {
    if (this == NULL || file == NULL || size == 0 || buffer == NULL) {
        return false;
    }
    return this->vtable->file_write ? this->vtable->file_write(this, file, buffer, size) : false;
}