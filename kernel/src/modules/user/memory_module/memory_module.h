//
// Created by nikita on 12.12.2026.
//

#pragma once

#include "modules/user_module.h"
#include <shared/types.h>

extern const struct user_module_vtable memory_module_vtable;
extern struct memory_module memory_module;

void* memory_module_allocate_pages(const uint64_t pages_num, const bool wipe);
bool memory_module_free_pages(void *ptr);
bool memory_module_free_pages_range(void *ptr, const uint64_t size);
uint64_t memory_module_get_allocation_size(void *ptr);

void memory_module_get_stats(uint64_t *used, uint64_t *total_available, uint64_t *total_all);
