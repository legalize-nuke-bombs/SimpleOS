//
// Created by nikita on 06.12.2026.
//

#include "main.h"


EFI_STATUS EFIAPI efi_main(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE *system_table) {
    (void)image_handle;

    SIMPLE_TEXT_OUTPUT_INTERFACE *out = system_table->ConOut;
    out->ClearScreen(out);
    out->OutputString(out, u"SimpleOS booted on AMD64 UEFI.\r\n");
    out->OutputString(out, u"Press any key to return to the firmware.\r\n");

    UINTN event_index;
    EFI_INPUT_KEY key;
    system_table->BootServices->WaitForEvent(
        1,
        &system_table->ConIn->WaitForKey,
        &event_index
    );
    system_table->ConIn->ReadKeyStroke(system_table->ConIn, &key);

    return EFI_SUCCESS;
}