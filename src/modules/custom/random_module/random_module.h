//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_RANDOM_MODULE_H
#define SIMPLEOS_RANDOM_MODULE_H

#include "../../module.h"
#include "../../../lib/types.h"

extern const struct module_vtable random_module_vtable;
extern struct random_module random_module;

void random_module_next(uint8_t *output, uint64_t len);
uint8_t random_module_next8();
uint16_t random_module_next16();
uint32_t random_module_next32();
uint64_t random_module_next64();

#endif //SIMPLEOS_RANDOM_MODULE_H
