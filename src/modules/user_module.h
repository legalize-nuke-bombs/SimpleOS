//
// Created by nikita on 13.12.2026.
//

#ifndef SIMPLEOS_USER_MODULE_H
#define SIMPLEOS_USER_MODULE_H

#include "module.h"

// User modules must be created at runtime when all core modules are ready

struct user_module_vtable {
    struct module_vtable base;
};

struct user_module {
    struct module base;
};

#endif //SIMPLEOS_USER_MODULE_H
