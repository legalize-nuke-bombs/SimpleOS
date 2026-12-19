//
// Created by nikita on 18.12.2026.
//

#ifndef SIMPLEOS_FILESYSTEM_INIT_CONTEXT_H
#define SIMPLEOS_FILESYSTEM_INIT_CONTEXT_H

#include <boot_info.h>

typedef struct {
    const boot_ram_fs *ram_fs;
} filesystem_init_context;

#endif
