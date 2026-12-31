#pragma once

#include <shared/tlist.h>
#include "modules/user/heap_module/heap_module.h"


TLIST_DEFINE(task_allocations, void*, heap_module_allocate, heap_module_free);

typedef struct task_memory {
    task_allocations allocations;
    uint64_t memory_used;
} task_memory;

void task_memory_create(task_memory *this);
void task_memory_destroy(task_memory *this);
bool task_memory_register_allocation(task_memory *this, void *ptr);
bool task_memory_free_pages(task_memory *this, void *ptr);
bool task_memory_free_pages_range(task_memory *this, void *ptr, const uint64_t size);
uint64_t task_memory_get_allocation_size(const task_memory *this, void *ptr);
