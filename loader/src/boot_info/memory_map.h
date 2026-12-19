#ifndef SIMPLEOS_LOADER_BOOT_INFO_MEMORY_MAP_H
#define SIMPLEOS_LOADER_BOOT_INFO_MEMORY_MAP_H

#include <shared/types.h>

#define BOOT_MEMORY_MAP_DESCRIPTORS_MAX_NUM 1024
#define BOOT_MEMORY_CONVENTIONAL 7

typedef struct {
    uint32_t type;
    uint64_t physical_start;
    uint64_t virtual_start;
    uint64_t number_of_pages;
    uint64_t attributes;
} boot_memory_descriptor;

typedef struct {
    boot_memory_descriptor descriptors[BOOT_MEMORY_MAP_DESCRIPTORS_MAX_NUM];
    uint64_t descriptors_num;
} boot_memory_map;

#endif
