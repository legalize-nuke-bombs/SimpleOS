//
// Created by nikita on 20.12.2026.
//

#pragma once

#include "core/efi_context.h"
#include <shared/types.h>

#define DISK_FILE_NAME_CAPACITY 248

typedef bool (*disk_directory_handler)(const EFI_FILE_INFO *file_info, void *user);

EFI_STATUS disk_create(const efi_context *efi_context);
void disk_destroy();

EFI_STATUS disk_directory_for_each(disk_directory_handler file_handler, void *user);

EFI_STATUS disk_file_get_size(const char16_t *file_name, uint64_t *size);
EFI_STATUS disk_file_read(const char16_t *file_name, void *buffer, uint64_t capacity, uint64_t *size);
EFI_STATUS disk_file_write(const char16_t *file_name, const void *data, uint64_t size);
EFI_STATUS disk_file_copy(const char16_t *source_file_name, const char16_t *destination_file_name);
EFI_STATUS disk_file_rename(const char16_t *source_file_name, const char16_t *destination_file_name);
EFI_STATUS disk_file_create_empty(const char16_t *file_name);
EFI_STATUS disk_file_delete(const char16_t *file_name);
