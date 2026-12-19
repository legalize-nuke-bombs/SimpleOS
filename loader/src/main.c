//
// Created by nikita on 19.12.2026.
//

#include <efi.h>
#include "cpu.h"
#include "core/engine.h"
#include "core/efi_context.h"

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE *system_table) {
    const efi_context efi_context = {
        .image_handle = image_handle,
        .system_table = system_table,
    };
    engine_create(&efi_context);
    engine_start();
    cpu_hard_hlt();
}
