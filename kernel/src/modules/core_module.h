//
// Created by nikita on 13.12.2026.
//

#ifndef SIMPLEOS_CORE_MODULE_H
#define SIMPLEOS_CORE_MODULE_H

#include "module.h"

struct core_module_vtable {
    struct module_vtable base;
};

struct core_module {
    struct module base;
};

#endif
