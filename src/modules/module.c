//
// Created by nikita on 06.12.2026.
//

#include "module.h"


void module_create(struct module *this, const struct module_vtable *vtable) {
    this->vtable = vtable;
    if (this->vtable->on_create) {
        this->vtable->on_create();
    }
}
void module_destroy(const struct module *this) {
    if (this->vtable->on_destroy) {
        this->vtable->on_destroy();
    }
}

void module_start(const struct module *this) {
    if (this->vtable->on_start) {
        this->vtable->on_start();
    }
}
void module_stop(const struct module *this) {
    if (this->vtable->on_stop) {
        this->vtable->on_stop();
    }
}


const char* module_get_name(const struct module *this) {
    return this->vtable->name;
}