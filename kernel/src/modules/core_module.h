//
// Created by nikita on 13.12.2026.
//

#ifndef SIMPLEOS_CORE_MODULE_H
#define SIMPLEOS_CORE_MODULE_H

#include "module.h"

// Core modules must be created during boot && started during runtime

struct core_module_vtable {
    struct module_vtable base;
    void (*on_start)();
    void (*on_stop)();
};

struct core_module {
    struct module base;
};

void core_module_start(const struct core_module *this);
void core_module_stop(const struct core_module *this);

#endif //SIMPLEOS_CORE_MODULE_H
