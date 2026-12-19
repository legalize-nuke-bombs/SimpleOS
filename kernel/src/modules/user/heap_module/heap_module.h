#ifndef SIMPLEOS_HEAP_MODULE_H
#define SIMPLEOS_HEAP_MODULE_H

#include "../../user_module.h"
#include "../../../lib/types.h"

#define MALLOC(size) heap_module_allocate(size)
#define CALLOC(size) heap_module_allocate0(size)
#define FREE(ptr) heap_module_free(ptr)

extern const struct user_module_vtable heap_module_vtable;
extern struct heap_module heap_module;

void* heap_module_allocate(uint64_t size);
void* heap_module_allocate0(uint64_t size);
void heap_module_free(void *pointer);

#endif // SIMPLEOS_HEAP_MODULE_H
