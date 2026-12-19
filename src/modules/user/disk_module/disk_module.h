//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_DISK_MODULE_H
#define SIMPLEOS_DISK_MODULE_H

#include "../../user_module.h"
#include "../../../lib/types.h"
#include "file_mode.h"
#include "disk_path.h"
#include "file.h"

extern const struct user_module_vtable disk_module_vtable;
extern struct disk_module disk_module;

file* disk_module_file_open(disk_path disk_path, file_mode mode);
bool disk_module_file_close(file *file);

uint64_t disk_module_file_size(file *file);
uint64_t disk_module_file_read(file *file, uint64_t size, void *buffer);

#endif //SIMPLEOS_DISK_MODULE_H
