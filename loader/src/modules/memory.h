//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_MEMORY_H
#define SIMPLEOS_MEMORY_H

#include "core/efi_context.h"
#include "types.h"

#define MPAGE_SIZE 4096

void memory_create(const efi_context *efi_context);
void memory_destroy();

void* memory_allocate(uint64_t size);
void memory_free(void *ptr, uint64_t size);

#endif //SIMPLEOS_MEMORY_H
