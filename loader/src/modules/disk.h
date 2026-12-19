//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_DISK_H
#define SIMPLEOS_DISK_H

#include "core/efi_context.h"
#include "memory.h"
#include <shared/types.h>

typedef void (*disk_directory_handler)(const EFI_FILE_INFO *file_info, void *user);

void disk_create(const efi_context *efi_context);
void disk_destroy();

void disk_directory_for_each(char16_t *path, disk_directory_handler file_handler, void *user);

bool disk_file_read_simple(char16_t *path, void **data, uint64_t *size, memory_scope *scope);

#endif
