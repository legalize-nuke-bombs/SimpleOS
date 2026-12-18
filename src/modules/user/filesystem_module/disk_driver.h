//
// Created by nikita on 18.12.2026.
//

#ifndef SIMPLEOS_DISK_DRIVER_H
#define SIMPLEOS_DISK_DRIVER_H

#include "../../../lib/types.h"

struct disk_driver {
    bool (*size)(const char *path, uint64_t *size);
    bool (*read)(const char *path, void *buffer, uint64_t len);
};

extern const struct disk_driver disk_driver_empty;

bool disk_driver_is_empty(const struct disk_driver *this);
bool disk_driver_is_valid(const struct disk_driver *this);
bool disk_driver_equal(const struct disk_driver *this, const struct disk_driver *dd);

#endif //SIMPLEOS_DISK_DRIVER_H
