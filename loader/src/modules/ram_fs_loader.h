//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_RAM_FS_LOADER_H
#define SIMPLEOS_RAM_FS_LOADER_H

#include "boot_info.h"
#include "core/efi_context.h"

void ram_fs_loader_create(const efi_context *efi_context, boot_info *boot_info);
void ram_fs_loader_destroy();

void ram_fs_loader_start();

#endif
