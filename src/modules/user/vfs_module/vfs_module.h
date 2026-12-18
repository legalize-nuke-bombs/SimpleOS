//
// Created by nikita on 18.12.2026.
//

#ifndef SIMPLEOS_VFS_MODULE_H
#define SIMPLEOS_VFS_MODULE_H

#include "../../user_module.h"
#include "../../../lib/types.h"

extern const struct user_module_vtable vfs_module_vtable;
extern struct vfs_module vfs_module;

extern const uint64_t VFS_DISK_INDEX;

#endif //SIMPLEOS_VFS_MODULE_H
