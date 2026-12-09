//
// Created by nikita on 09.12.2026.
//

#ifndef SIMPLEOS_PANIC_MODULE_H
#define SIMPLEOS_PANIC_MODULE_H

#include "../../module.h"
#include "panic_reason.h"

#define PANIC(panic_code, panic_details) \
    panic_module_panic(&(struct panic_reason){ .code = (panic_code), .details = (panic_details) })


extern const struct module_vtable panic_module_vtable;
extern struct panic_module panic_module;

void panic_module_panic(const struct panic_reason *reason);

#endif //SIMPLEOS_PANIC_MODULE_H
