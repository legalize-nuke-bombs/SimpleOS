//
// Created by nikita on 20.12.2026.
//

#pragma once

#include <loader/boot_initramfs.h>
#include <shared/elf/elf.h>

#define KERNEL_FILE_NAME "kernel.elf"

bool kernel_loader_execute(const boot_initramfs *initramfs, struct elf_image *kernel_image);
