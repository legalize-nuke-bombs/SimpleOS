//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_RANDOM_MODULE_H
#define SIMPLEOS_RANDOM_MODULE_H

#include "../../user_module.h"
#include "../../../lib/types.h"

extern const struct user_module_vtable random_module_vtable;
extern struct random_module random_module;

void random_module_next(uint8_t *output, uint64_t len);

#endif //SIMPLEOS_RANDOM_MODULE_H
