//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_BOOT_H
#define SIMPLEOS_BOOT_H

#include <efi.h>

EFI_STATUS EFIAPI efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE *system_table);

#endif //SIMPLEOS_BOOT_H
