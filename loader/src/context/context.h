//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_CONTEXT_H
#define SIMPLEOS_CONTEXT_H

#include "ram_fs.h"
#include "memory_map.h"

typedef struct {
    ram_fs ram_fs;
    memory_map memory_map;
} context;

#endif //SIMPLEOS_CONTEXT_H
