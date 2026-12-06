//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_MEMORY_H
#define SIMPLEOS_MEMORY_H

#include "types.h"

void* malloc(uint64_t size);
void* calloc(uint64_t size);

void free(void *ptr);


__attribute__((used)) // Compilator uses this function in O2 optimizations
void memset(void *ptr, uint8_t value, uint64_t size);

void* memcpy(void* dest, const void* src, uint64_t n);

#endif //SIMPLEOS_MEMORY_H
