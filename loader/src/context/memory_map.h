//
// Created by nikita on 12.12.2026.
//

#ifndef SIMPLEOS_MEMORY_MAP_H
#define SIMPLEOS_MEMORY_MAP_H

#include "types.h"

#define MEMORY_MAP_BUFFER_SIZE (256 * 1024)

typedef struct  {
    uint8_t buffer[MEMORY_MAP_BUFFER_SIZE];
    uint64_t size;
    uint64_t key;
    uint64_t descriptor_size;
    uint32_t descriptor_version;
} memory_map;

#endif //SIMPLEOS_MEMORY_MAP_H
