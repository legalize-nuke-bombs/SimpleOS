//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_RAM_FS_H
#define SIMPLEOS_RAM_FS_H

#include "types.h"

typedef struct {
    const char *name;
    void *data;
    uint64_t size;
} ram_file;

typedef struct {
    ram_file *files;
    uint64_t files_num;
} ram_fs;

#endif //SIMPLEOS_RAM_FS_H
