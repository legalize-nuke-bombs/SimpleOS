//
// Created by nikita on 20.12.2026.
//

#include "framebuffer_loader.h"
#include "modules/printer.h"
#include <shared/cpu.h>


void framebuffer_loader_execute(const efi_context *efi_context, boot_framebuffer *framebuffer) {
    const EFI_BOOT_SERVICES *boot_services = efi_context->system_table->BootServices;
    EFI_GUID graphics_output_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *graphics_output = NULL;

    const EFI_STATUS status = boot_services->LocateProtocol(
        &graphics_output_guid,
        NULL,
        (void**)&graphics_output
    );
    if (EFI_ERROR(status) || graphics_output == NULL || graphics_output->Mode == NULL ||
        graphics_output->Mode->Info == NULL) {
        printer_println("Failed to acquire framebuffer.");
        printer_flush();
        return cpu_hard_hlt();
    }

    *framebuffer = (boot_framebuffer){
        .address = graphics_output->Mode->FrameBufferBase,
        .width = graphics_output->Mode->Info->HorizontalResolution,
        .height = graphics_output->Mode->Info->VerticalResolution,
        .pitch = graphics_output->Mode->Info->PixelsPerScanLine,
    };
    if (framebuffer->address == 0 || framebuffer->width == 0 ||
        framebuffer->height == 0 || framebuffer->pitch == 0) {
        printer_println("Failed to acquire framebuffer.");
        printer_flush();
        return cpu_hard_hlt();
    }
}
