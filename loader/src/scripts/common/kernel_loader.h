//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_KERNEL_LOADER_H
#define SIMPLEOS_KERNEL_LOADER_H

#include "loader/boot_info/boot_ram_fs.h"
#include <shared/elf/elf.h>

void kernel_loader_execute(const boot_ram_fs *ram_fs, struct elf_image *kernel_image);

#endif //SIMPLEOS_KERNEL_LOADER_H
