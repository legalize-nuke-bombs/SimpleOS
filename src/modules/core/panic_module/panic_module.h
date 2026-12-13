//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_PANIC_MODULE_H
#define SIMPLEOS_PANIC_MODULE_H

#include "../../module.h"
#include "../../../lib/cpu.h"

#define PANIC(place, details) { cpu_cli(); panic_module_panic(place, details); }

extern const struct core_module_vtable panic_module_vtable;
extern struct panic_module panic_module;

void panic_module_panic(const char* place, const char* details);

#endif //SIMPLEOS_PANIC_MODULE_H
