//
// Created by nikita on 06.12.2026.
//

#include "module.h"


struct module* module_create(struct module *this, const struct module_vtable *vtable) {
    this->vtable = vtable;
    if (this->vtable->on_create) {
        this->vtable->on_create();
    }
    return this;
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

void module_tick(const struct module *this) {
    if (this->vtable->on_tick) {
        this->vtable->on_tick();
    }
}
bool module_is_tickable(const struct module *this) {
    return this->vtable->on_tick;
}

const char* module_get_name(const struct module *this) {
    return this->vtable->name;
}