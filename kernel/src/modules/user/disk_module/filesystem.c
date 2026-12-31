#include "filesystem.h"

#include "modules/core/logger_module/logger_module.h"
#include "modules/user/heap_module/heap_module.h"


filesystem* filesystem_create(const filesystem_vtable *vtable, filesystem_init_context *context) {
    if (vtable == nullptr) {
        LOG(WARN, "Filesystem was not created: vtable is null");
        return nullptr;
    }
    const char* name = vtable->name ? vtable->name : "(null)";
    if (vtable->size < sizeof(filesystem)) {
        LOG(WARN, "Filesystem %s was not created: invalid child class size", name);
        return nullptr;
    }
    filesystem *this = heap_module_allocate0(vtable->size);
    if (this == nullptr) {
        LOG(WARN, "Filesystem %s was not created: out of memory", name);
        return nullptr;
    }
    this->vtable = vtable;
    if (this->vtable->on_create) {
        if (!this->vtable->on_create(this, context)) {
            LOG(WARN, "Filesystem %s was not created: child class error", name);
            heap_module_free(this);
            return nullptr;
        }
    }
    return this;
}

void filesystem_destroy(filesystem *this) {
    if (this == nullptr) {
        return;
    }
    if (this->vtable->on_destroy) {
        this->vtable->on_destroy(this);
    }
    heap_module_free(this);
}

file* filesystem_file_open(filesystem *this, const char *path, const file_mode mode, file_error *error) {
    if (this == nullptr || path == nullptr || !file_mode_valid(mode)) {
        if (error) {
            *error = file_error_invalid_argument;
        }
        return nullptr;
    }
    if (this->vtable->file_open == nullptr) {
        if (error) {
            *error = file_error_unsupported;
        }
        return nullptr;
    }
    return this->vtable->file_open(this, path, mode, error);
}
