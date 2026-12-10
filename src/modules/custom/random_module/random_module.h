//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_RANDOM_MODULE_H
#define SIMPLEOS_RANDOM_MODULE_H

#include "../../module.h"
#include "../../../lib/types.h"

extern const struct module_vtable random_module_vtable;
extern struct random_module random_module;

void random_module_next_secure(uint64_t *output);

#endif //SIMPLEOS_RANDOM_MODULE_H
