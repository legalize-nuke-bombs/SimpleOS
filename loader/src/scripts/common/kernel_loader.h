//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_KERNEL_LOADER_H
#define SIMPLEOS_KERNEL_LOADER_H

#include "../../boot_info/boot_initramfs.h"
#include <shared/elf/elf.h>

void kernel_loader_execute(const boot_initramfs *initramfs, struct elf_image *kernel_image);

#endif //SIMPLEOS_KERNEL_LOADER_H
