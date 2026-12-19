//
// Created by nikita on 10.12.2026.
//

#ifndef SIMPLEOS_SHARED_MEMORY_H
#define SIMPLEOS_SHARED_MEMORY_H

#include "types.h"

__attribute__((used)) void* memset(void *output, uint8_t u8, uint64_t len);
void* memset16(void *output, uint16_t u16, uint64_t len);
void* memset32(void *output, uint32_t u32, uint64_t len);
void* memset64(void *output, uint64_t u64, uint64_t len);

__attribute__((used)) void *memcpy(void *dst, const void *src, uint64_t len);
__attribute__((used)) void *memmove(void *dst, const void *src, uint64_t len);

__attribute__((used)) int memcmp(const void *s1, const void *s2, uint64_t len);

#endif //SIMPLEOS_SHARED_MEMORY_H
