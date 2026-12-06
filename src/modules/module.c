//
// Created by nikita on 06.12.2026.
//

#include "module.h"


struct module* module_create(struct module *this, const struct module_vtable *vtable) {
    this->vtable = vtable;
    if (this->vtable->on_create) {
        this->vtable->on_create();
    }
    this->status = module_status_created;
    return this;
}
void module_destroy(struct module *this) {
    if (this->vtable->on_destroy) {
        this->vtable->on_destroy();
    }
    this->status = module_status_destroyed;
}

void module_start(struct module *this) {
    if (this->vtable->on_start) {
        this->vtable->on_start();
    }
    this->status = module_status_started;
}
void module_stop(struct module *this) {
    if (this->vtable->on_stop) {
        this->vtable->on_stop();
    }
    this->status = module_status_stopped;
}

void module_tick(const struct module *this) {
    if (this->vtable->on_tick && this->status == module_status_started) {
        this->vtable->on_tick();
    }
}
bool module_is_tickable(const struct module *this) {
    return this->vtable->on_tick;
}

const char* module_get_name(const struct module *this) {
    return this->vtable->name;
}
enum module_status module_get_status(const struct module *this) {
    return this->status;
}