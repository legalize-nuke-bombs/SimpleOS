//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_MEMORY_MODULE_H
#define SIMPLEOS_MEMORY_MODULE_H

#include "modules/user_module.h"
#include <shared/types.h>

extern const struct user_module_vtable memory_module_vtable;
extern struct memory_module memory_module;

void* memory_module_allocate_pages(uint64_t pages_num, bool wipe);
bool memory_module_free_pages(void *ptr);

#endif //SIMPLEOS_MEMORY_MODULE_H
