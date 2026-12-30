#include "filesystem.h"

#include "modules/core/logger_module/logger_module.h"
#include "modules/user/heap_module/heap_module.h"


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

file* filesystem_file_open(filesystem *this, const char *path, const file_mode mode, file_error *error) {
    if (this == NULL || path == NULL || !file_mode_valid(mode)) {
        if (error) {
            *error = file_error_invalid_argument;
        }
        return NULL;
    }
    if (this->vtable->file_open == NULL) {
        if (error) {
            *error = file_error_unsupported;
        }
        return NULL;
    }
    return this->vtable->file_open(this, path, mode, error);
}
