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