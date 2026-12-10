//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_PANIC_MODULE_H
#define SIMPLEOS_PANIC_MODULE_H

#include "../../module.h"
#include "panic_code.h"
#include "../../../lib/cpu.h"


#define PANIC(code, details) { cpu_cli(); panic_module_panic(code, details); }


extern const struct module_vtable panic_module_vtable;
extern struct panic_module panic_module;

void panic_module_panic(enum panic_code code, const char* details);

#endif //SIMPLEOS_PANIC_MODULE_H
