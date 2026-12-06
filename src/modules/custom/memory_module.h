//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_MEMORY_MODULE_H
#define SIMPLEOS_MEMORY_MODULE_H

#include "../module.h"
#include "../../lib/types.h"


extern const struct module_vtable memory_module_vtable;
extern struct memory_module memory_module;

void* memory_module_alloc(uint64_t size);
void memory_module_free(void *ptr);

uint64_t memory_module_allocations_num();
uint64_t memory_module_frees_num();
uint64_t memory_module_active_allocations_num();

#endif //SIMPLEOS_MEMORY_MODULE_H
