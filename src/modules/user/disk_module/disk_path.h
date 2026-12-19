//
// Created by nikita on 19.12.2026.
//

#ifndef SIMPLEOS_DISK_PATH_H
#define SIMPLEOS_DISK_PATH_H

#include "../../../lib/types.h"

typedef struct {
    uint64_t disk;
    const char* path;
} disk_path;

#endif //SIMPLEOS_DISK_PATH_H
