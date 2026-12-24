//
// Created by nikita on 18.12.2026.
//

#ifndef SIMPLEOS_FILESYSTEM_INIT_CONTEXT_H
#define SIMPLEOS_FILESYSTEM_INIT_CONTEXT_H

#include <loader.h>

typedef struct {
    const boot_initramfs *initramfs;
} filesystem_init_context;

#endif
