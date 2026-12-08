//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_VM_MODULE_H
#define SIMPLEOS_VM_MODULE_H

#include "../../module.h"
#include "../../../lib/types.h"

struct vm_process_state;

extern const struct module_vtable vm_module_vtable;
extern struct vm_module vm_module;

struct vm_process* vm_module_start_process(const char16_t* name, const char* script, void (*print)(char c), void (*flush)(), void (*finalizer)(const struct vm_process_state *state));

#endif //SIMPLEOS_VM_MODULE_H
