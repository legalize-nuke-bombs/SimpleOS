//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_MEMORY_MODULE_H
#define SIMPLEOS_MEMORY_MODULE_H

#include "../../user_module.h"
#include "../../../lib/types.h"

extern const struct user_module_vtable memory_module_vtable;
extern struct memory_module memory_module;

void* memory_module_reserve_pages(uint64_t pages_num);
const void* memory_module_empty_pages(uint64_t pages_num);
bool memory_module_free_pages(void *ptr, uint64_t pages_num);

#endif //SIMPLEOS_MEMORY_MODULE_H
