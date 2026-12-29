#include "filesystem.h"

#include "modules/core/logger_module/logger_module.h"
#include "modules/user/heap_module/heap_module.h"
#include <shared/limits.h>


filesystem* filesystem_create(const filesystem_vtable *vtable, filesystem_init_context *context) {
    if (vtable == NULL) {
        LOG(WARN, "Filesystem was not created: vtable is null");
        return NULL;
    }
    const char* name = vtable->name ? vtable->name : "(null)";
    if (vtable->instance_size < sizeof(filesystem)) {
        LOG(WARN, "Filesystem %s was not created: invalid child class size", name);
        return NULL;
    }
    if (vtable->file_open == NULL || vtable->file_close == NULL) {
        LOG(WARN, "Filesystem %s was not created: invalid file lifecycle", name);
        return NULL;
    }
    filesystem *this = heap_module_allocate0(vtable->instance_size);
    if (this == NULL) {
        LOG(WARN, "Filesystem %s was not created: out of memory", name);
        return NULL;
    }
    this->vtable = vtable;
    if (this->vtable->on_create) {
        if (!this->vtable->on_create(this, context)) {
            LOG(WARN, "Filesystem %s was not created: child class error", name);
            heap_module_free(this);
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
    heap_module_free(this);
}

file* filesystem_file_open(filesystem *this, const char *path, const file_mode mode) {
    if (this == NULL || path == NULL || !file_mode_valid(mode)) {
        return NULL;
    }
    return this->vtable->file_open ? this->vtable->file_open(this, path, mode) : NULL;
}

void filesystem_file_close(filesystem *this, file *file) {
    if (this == NULL || file == NULL) {
        return;
    }
    if (this->vtable->file_close) {
        this->vtable->file_close(this, file);
    }
}

uint64_t filesystem_file_size(filesystem *this, file *file) {
    if (this == NULL || file == NULL) {
        return 0;
    }
    return this->vtable->file_size ? this->vtable->file_size(this, file) : 0;
}

int64_t filesystem_file_read(filesystem *this, file *file, const uint64_t size, void *buffer) {
    if (this == NULL || file == NULL || size > INT64_MAX || (buffer == NULL && size)) {
        return -1;
    }
    if (size == 0) {
        return 0;
    }
    return this->vtable->file_read ? this->vtable->file_read(this, file, size, buffer) : -1;
}
int64_t filesystem_file_write(filesystem *this, file *file, const uint64_t size, const void *buffer) {
    if (this == NULL || file == NULL || size > INT64_MAX || (buffer == NULL && size)) {
        return -1;
    }
    if (size == 0) {
        return 0;
    }
    return this->vtable->file_write ? this->vtable->file_write(this, file, size, buffer) : -1;
}
int64_t filesystem_file_seek(filesystem *this, file *file, const int64_t offset, const file_seek_origin origin) {
    if (this == NULL || file == NULL) {
        return -1;
    }
    return this->vtable->file_seek ? this->vtable->file_seek(this, file, offset, origin) : -1;
}
const void* filesystem_file_direct_read(filesystem *this, file *file) {
    if (this == NULL || file == NULL) {
        return NULL;
    }
    return this->vtable->file_direct_read ? this->vtable->file_direct_read(this, file) : NULL;
}
void* filesystem_file_direct_write(filesystem *this, file *file) {
    if (this == NULL || file == NULL) {
        return NULL;
    }
    return this->vtable->file_direct_write ? this->vtable->file_direct_write(this, file) : NULL;
}
