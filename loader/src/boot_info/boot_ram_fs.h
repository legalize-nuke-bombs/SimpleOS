#ifndef SIMPLEOS_LOADER_BOOT_INFO_RAM_FS_H
#define SIMPLEOS_LOADER_BOOT_INFO_RAM_FS_H

#include <shared/types.h>

typedef struct {
    const char *name;
    void *data;
    uint64_t size;
} boot_file;


// TODO initramfs как будто более подходящее название
typedef struct {
    boot_file *files;
    uint64_t files_num;
    uint64_t files_capacity;
} boot_ram_fs;

#endif
