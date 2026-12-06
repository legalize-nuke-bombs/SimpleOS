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



void memset(void *ptr, const uint8_t value, const uint64_t size) {
    // TODO If performance will be important, it is probably better to rewrite it with uint64_t
    uint8_t *ptr8 = ptr;
    for (uint64_t i = 0; i < size; i++) {
        *ptr8 = value;
        ptr8++;
    }
}