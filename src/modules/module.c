//
// Created by nikita on 06.12.2026.
//

#include "module.h"


struct module* module_create(struct module *module, const struct module_vtable *vtable) {
    module->vtable = vtable;
    if (module->vtable->on_create) {
        module->vtable->on_create();
    }
    return module;
}
void module_destroy(const struct module *module) {
    if (module->vtable->on_destroy) {
        module->vtable->on_destroy();
    }
}

void module_start(const struct module *module) {
    if (module->vtable->on_start) {
        module->vtable->on_start();
    }
}
void module_stop(const struct module *module) {
    if (module->vtable->on_stop) {
        module->vtable->on_stop();
    }
}

void module_tick(const struct module *module) {
    if (module->vtable->on_tick) {
        module->vtable->on_tick();
    }
}
bool module_is_tickable(const struct module *module) {
    return module->vtable->on_tick;
}