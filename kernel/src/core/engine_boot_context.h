//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_ENGINE_BOOT_CONTEXT_H
#define SIMPLEOS_ENGINE_BOOT_CONTEXT_H

#include <efi.h>

struct engine_boot_context {
    EFI_HANDLE image_handle;
    EFI_SYSTEM_TABLE *system_table;
};

#endif //SIMPLEOS_ENGINE_BOOT_CONTEXT_H
