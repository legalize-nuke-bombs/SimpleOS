//
// Created by nikita on 18.12.2026.
//

#pragma once

#include <loader/boot_initramfs.h>

typedef struct {
    const boot_initramfs *initramfs;
} filesystem_init_context;
