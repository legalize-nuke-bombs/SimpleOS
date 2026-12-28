#pragma once

#include <shared/types.h>

typedef struct {
    const char *name;
    const void *data;
    uint64_t size;
} boot_initramfs_file;

typedef struct {
    boot_initramfs_file *files;
    uint64_t files_num;
} boot_initramfs;
