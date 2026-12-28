//
// Created by nikita on 20.12.2026.
//

#pragma once

#include <loader/boot_initramfs.h>

bool initramfs_loader_execute(boot_initramfs *initramfs);
void initramfs_loader_cleanup(boot_initramfs *initramfs);
