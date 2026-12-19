//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_EFI_CONTEXT_H
#define SIMPLEOS_EFI_CONTEXT_H

#include <efi.h>

typedef struct {
    EFI_HANDLE image_handle;
    EFI_SYSTEM_TABLE *system_table;
} efi_context;

#endif //SIMPLEOS_EFI_CONTEXT_H
