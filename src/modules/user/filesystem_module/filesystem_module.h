//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_FILESYSTEM_MODULE_H
#define SIMPLEOS_FILESYSTEM_MODULE_H

#include "../../user_module.h"
#include "disk_driver.h"

extern const struct user_module_vtable filesystem_module_vtable;
extern struct filesystem_module filesystem_module;

bool filesystem_module_get_file_size(char *path, uint64_t *size);
bool filesystem_module_read_file(char *path, void *buffer, uint64_t len);

void filesystem_module_set_disk_driver(uint64_t index, struct disk_driver driver);
void filesystem_module_drop_disk_driver(uint64_t index, struct disk_driver driver);

#endif //SIMPLEOS_FILESYSTEM_MODULE_H
