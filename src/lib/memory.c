//
// Created by nikita on 06.12.2026.
//

#include "memory.h"

#include "../modules/custom/memory_module.h"


void* malloc(const uint64_t size) {
    return memory_module_alloc(size);
}
void* calloc(const uint64_t size) {
    void* result = memory_module_alloc(size);
    if (result == NULL) {
        return NULL;
    }
    memset(result, 0, size);
    return result;
}

void free(void *ptr) {
    memory_module_free(ptr);
}



void memset(void *ptr, const uint8_t value, uint64_t size) {
    uint8_t *p = ptr;
    const uint64_t val64 = (uint64_t)value * 0x0101010101010101ULL;
    while (size >= 8) {
        *(uint64_t*)p = val64;
        p += 8;
        size -= 8;
    }
    while (size--) {
        *p++ = value;
    }
}
void* memcpy(void* dest, const void* src, uint64_t n) {
    uint8_t* d = dest;
    const uint8_t* s = src;
    while (n >= 8) {
        *(uint64_t*)d = *(const uint64_t*)s;
        d += 8;
        s += 8;
        n -= 8;
    }
    while (n--) {
        *d++ = *s++;
    }
    return dest;
}