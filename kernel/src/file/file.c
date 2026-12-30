#include "file.h"
#include "modules/user/heap_module/heap_module.h"
#include <kernel/fs/file_error.h>
#include <shared/limits.h>


file* file_create(const file_vtable *vtable, const file_access access, void *context) {
    if (vtable == NULL || vtable->size < sizeof(file)) {
        return NULL;
    }
    switch (access) {
        case file_access_read_only:
        case file_access_write_only:
            break;
        default:
            return NULL;
    }

    file *this = heap_module_allocate0(vtable->size);
    if (this == NULL) {
        return NULL;
    }
    this->vtable = vtable;
    this->access = access;
    if (this->vtable->on_create && !this->vtable->on_create(this, context)) {
        heap_module_free(this);
        return NULL;
    }
    return this;
}
bool file_close(file *this) {
    if (this == NULL) {
        return false;
    }
    if (this->vtable->on_destroy) {
        this->vtable->on_destroy(this);
    }
    heap_module_free(this);
    return true;
}
file* file_clone(file *this) {
    return this != NULL && this->vtable->clone ? this->vtable->clone(this) : NULL;
}


int64_t file_size(file *this) {
    if (this == NULL) {
        return file_error_bad_descriptor;
    }
    if (this->vtable->get_size == NULL) {
        return file_error_unsupported;
    }
    const uint64_t size = this->vtable->get_size(this);
    return size > INT64_MAX ? file_error_io : (int64_t)size;
}
int64_t file_read(file *this, const uint64_t size, void *buffer) {
    if (this == NULL) {
        return file_error_bad_descriptor;
    }
    if (size > INT64_MAX || (buffer == NULL && size)) {
        return file_error_invalid_argument;
    }
    if (this->access == file_access_write_only) {
        return file_error_bad_descriptor;
    }
    if (size == 0) {
        return 0;
    }
    return this->vtable->read ? this->vtable->read(this, size, buffer) : file_error_unsupported;
}
int64_t file_write(file *this, const uint64_t size, const void *buffer) {
    if (this == NULL) {
        return file_error_bad_descriptor;
    }
    if (size > INT64_MAX || (buffer == NULL && size)) {
        return file_error_invalid_argument;
    }
    if (this->access == file_access_read_only) {
        return file_error_bad_descriptor;
    }
    if (size == 0) {
        return 0;
    }
    return this->vtable->write ? this->vtable->write(this, size, buffer) : file_error_unsupported;
}
int64_t file_seek(file *this, const int64_t offset, const file_seek_origin origin) {
    if (this == NULL) {
        return file_error_bad_descriptor;
    }
    return this->vtable->seek ? this->vtable->seek(this, offset, origin) : file_error_unsupported;
}
const void* file_direct_read(file *this) {
    if (this == NULL || this->access == file_access_write_only || this->vtable->direct_read == NULL) {
        return NULL;
    }
    return this->vtable->direct_read(this);
}
void* file_direct_write(file *this) {
    if (this == NULL || this->access == file_access_read_only || this->vtable->direct_write == NULL) {
        return NULL;
    }
    return this->vtable->direct_write(this);
}
