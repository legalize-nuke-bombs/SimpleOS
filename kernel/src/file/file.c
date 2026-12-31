#include "file.h"
#include "modules/user/heap_module/heap_module.h"
#include <kernel/fs/file_error.h>
#include <shared/cpu.h>


static uint64_t opened_files_count;
static uint64_t lifetime_files_count;


file* file_create(const file_vtable *vtable, const file_access access, void *context) {
    if (vtable == nullptr || vtable->size < sizeof(file)) {
        return nullptr;
    }
    switch (access) {
        case file_access_read_only:
        case file_access_write_only:
            break;
        default:
            return nullptr;
    }

    file *this = heap_module_allocate0(vtable->size);
    if (this == nullptr) {
        return nullptr;
    }
    this->vtable = vtable;
    this->access = access;
    if (this->vtable->on_create && !this->vtable->on_create(this, context)) {
        heap_module_free(this);
        return nullptr;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    opened_files_count++;
    lifetime_files_count++;
    cpu_interrupts_restore(interrupt_flags);
    return this;
}
bool file_close(file *this) {
    if (this == nullptr) {
        return false;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (this->vtable->on_destroy) {
        this->vtable->on_destroy(this);
    }
    heap_module_free(this);
    opened_files_count--;
    cpu_interrupts_restore(interrupt_flags);
    return true;
}
file* file_clone(file *this) {
    return this != nullptr && this->vtable->clone ? this->vtable->clone(this) : nullptr;
}
void file_get_counts(uint64_t *opened_count, uint64_t *lifetime_count) {
    if (opened_count) {
        *opened_count = opened_files_count;
    }
    if (lifetime_count) {
        *lifetime_count = lifetime_files_count;
    }
}


int64_t file_size(file *this) {
    if (this == nullptr) {
        return file_error_bad_descriptor;
    }
    if (this->vtable->get_size == nullptr) {
        return file_error_unsupported;
    }
    const uint64_t size = this->vtable->get_size(this);
    return size > INT64_MAX ? file_error_io : (int64_t)size;
}
int64_t file_read(file *this, const uint64_t size, void *buffer) {
    if (this == nullptr) {
        return file_error_bad_descriptor;
    }
    if (size > INT64_MAX || (buffer == nullptr && size)) {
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
    if (this == nullptr) {
        return file_error_bad_descriptor;
    }
    if (size > INT64_MAX || (buffer == nullptr && size)) {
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
    if (this == nullptr) {
        return file_error_bad_descriptor;
    }
    return this->vtable->seek ? this->vtable->seek(this, offset, origin) : file_error_unsupported;
}
const void* file_direct_read(file *this) {
    if (this == nullptr || this->access == file_access_write_only || this->vtable->direct_read == nullptr) {
        return nullptr;
    }
    return this->vtable->direct_read(this);
}
void* file_direct_write(file *this) {
    if (this == nullptr || this->access == file_access_read_only || this->vtable->direct_write == nullptr) {
        return nullptr;
    }
    return this->vtable->direct_write(this);
}
