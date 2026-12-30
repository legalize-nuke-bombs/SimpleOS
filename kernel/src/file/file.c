#include "file.h"
#include "modules/user/heap_module/heap_module.h"
#include <kernel/fs/file_error.h>
#include <shared/cpu.h>
#include <shared/limits.h>


static uint64_t files_opened_count;
static uint64_t files_lifetime_count;


static void file_destroy(file *this);


file* file_create(const file_vtable *vtable, const file_access access) {
    if (vtable == NULL || vtable->instance_size < sizeof(file)) {
        return NULL;
    }
    switch (access) {
        case file_access_read_only:
        case file_access_write_only:
        case file_access_read_write:
            break;
        default:
            return NULL;
    }

    file *this = heap_module_allocate0(vtable->instance_size);
    if (this == NULL) {
        return NULL;
    }
    this->vtable = vtable;
    this->references = 1;
    this->access = access;

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (files_opened_count == UINT64_MAX || files_lifetime_count == UINT64_MAX) {
        cpu_interrupts_restore(interrupt_flags);
        heap_module_free(this);
        return NULL;
    }
    files_opened_count++;
    files_lifetime_count++;
    cpu_interrupts_restore(interrupt_flags);
    return this;
}
bool file_retain(file *this) {
    if (this == NULL) {
        return false;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = this->references > 0 && this->references < UINT64_MAX;
    if (result) {
        this->references++;
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
bool file_close(file *this) {
    if (this == NULL) {
        return false;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (this->references == 0) {
        cpu_interrupts_restore(interrupt_flags);
        return false;
    }
    if (this->references > 1) {
        this->references--;
        cpu_interrupts_restore(interrupt_flags);
        return true;
    }

    file_destroy(this);
    cpu_interrupts_restore(interrupt_flags);
    return true;
}


int64_t file_size(file *this) {
    if (this == NULL) {
        return file_error_bad_descriptor;
    }
    if (this->vtable->size == NULL) {
        return file_error_unsupported;
    }
    const uint64_t size = this->vtable->size(this);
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


void file_get_stats(uint64_t *opened_count, uint64_t *lifetime_count) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (opened_count) {
        *opened_count = files_opened_count;
    }
    if (lifetime_count) {
        *lifetime_count = files_lifetime_count;
    }
    cpu_interrupts_restore(interrupt_flags);
}


static void file_destroy(file *this) {
    files_opened_count--;
    if (this->vtable->on_destroy) {
        this->vtable->on_destroy(this);
    }
    heap_module_free(this);
}
