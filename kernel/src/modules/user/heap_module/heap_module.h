#pragma once

#include "modules/user_module.h"
#include <shared/types.h>

extern const struct user_module_vtable heap_module_vtable;
extern struct heap_module heap_module;

void* heap_module_allocate(const uint64_t size);
void* heap_module_allocate0(const uint64_t size);
void heap_module_free(void *pointer);
