//
// Created by nikita on 18.12.2026.
//

#include "filesystem.h"


filesystem* filesystem_create(filesystem_vtable *vtable, filesystem_init_context *context) {
    // TODO No allocator ):
    return NULL;
}
void filesystem_destroy(filesystem *this) {
    // TODO No allocator ):
}

const char* filesystem_get_name(const filesystem *this) {
    return this->vtable->name ? this->vtable->name : "(null)";
}

file* filesystem_file_open(filesystem *this, const char *path, const file_mode mode) {
    return this->vtable->file_open ? this->vtable->file_open(this, path, mode) : NULL;
}
bool filesystem_file_close(filesystem *this, file *file) {
    return this->vtable->file_close ? this->vtable->file_close(this, file) : false;
}

uint64_t filesystem_file_size(filesystem *this, file *file) {
    return this->vtable->file_size ? this->vtable->file_size(this, file) : 0;
}
uint64_t filesystem_file_read(filesystem *this, file *file, const uint64_t size, void *buffer) {
    return this->vtable->file_read ? this->vtable->file_read(this, file, size, buffer) : 0;
}