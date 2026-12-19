//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_MEMORY_H
#define SIMPLEOS_MEMORY_H

#include "core/efi_context.h"
#include <shared/types.h>

#define MPAGE_SIZE 4096

typedef struct {
    uint64_t allocated_pages;
    uint64_t released_pages;
    uint64_t allocations_heap;
    uint64_t frees_heap;
} memory_scope;

extern memory_scope memory_loader;
extern memory_scope memory_handoff;

void memory_create(const efi_context *efi_context);
void memory_destroy();

void* memory_allocate_paged(memory_scope *scope, uint64_t size);
bool memory_free_paged(memory_scope *scope, void *ptr, uint64_t size);

void* memory_allocate_heaped(memory_scope *scope, uint64_t size);
bool memory_free_heaped(memory_scope *scope, void *ptr);

#endif
