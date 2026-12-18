//
// Created by nikita on 13.12.2026.
//

#include "core_module.h"



void core_module_start(const struct core_module *this) {
    const struct core_module_vtable *vtable = (const struct core_module_vtable*)this->base.vtable;
    if (vtable->on_start) {
        vtable->on_start();
    }
}
void core_module_stop(const struct core_module *this) {
    const struct core_module_vtable *vtable = (const struct core_module_vtable*)this->base.vtable;
    if (vtable->on_stop) {
        vtable->on_stop();
    }
}
