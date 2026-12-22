//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_PANIC_MODULE_H
#define SIMPLEOS_PANIC_MODULE_H

#include "modules/module.h"
#include <shared/cpu.h>

#define PANIC(place, fmt, ...) { cpu_cli(); panic_module_panic((place), (fmt), ##__VA_ARGS__); }

extern const struct core_module_vtable panic_module_vtable;
extern struct panic_module panic_module;

_Noreturn void panic_module_panic(const char *place, const char *fmt, ...) __attribute__((format(__printf__, 2, 3)));

#endif //SIMPLEOS_PANIC_MODULE_H
