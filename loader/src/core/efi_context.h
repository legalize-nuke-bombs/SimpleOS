//
// Created by nikita on 20.12.2026.
//

#pragma once

#include <efi.h>

typedef struct {
    EFI_HANDLE image_handle;
    EFI_SYSTEM_TABLE *system_table;
} efi_context;
