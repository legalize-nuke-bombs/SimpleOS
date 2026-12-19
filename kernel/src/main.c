//
// Created by nikita on 06.12.2026.
//

#include "main.h"
#include "core/engine.h"
#include "core/engine_boot_context.h"


EFI_STATUS EFIAPI efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE *system_table) {
    struct engine_boot_context engine_boot_context = {
        .image_handle = image_handle,
        .system_table = system_table,
    };

    engine_create(&engine_boot_context);

    engine_start();
    engine_stop();

    engine_destroy();

    return EFI_SUCCESS;
}