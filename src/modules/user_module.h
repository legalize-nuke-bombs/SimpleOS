//
// Created by nikita on 13.12.2026.
//

#ifndef SIMPLEOS_USER_MODULE_H
#define SIMPLEOS_USER_MODULE_H

#include "module.h"

// User modules are created after core modules start and started after all user modules are created

struct user_module_vtable {
    struct module_vtable base;
};

struct user_module {
    struct module base;
};

#endif //SIMPLEOS_USER_MODULE_H
