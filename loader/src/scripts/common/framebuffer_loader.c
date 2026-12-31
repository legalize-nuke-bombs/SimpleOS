//
// Created by nikita on 20.12.2026.
//

#include "framebuffer_loader.h"
#include "modules/printer.h"


static EFI_GRAPHICS_OUTPUT_PROTOCOL* framebuffer_loader_acquire(const efi_context *efi_context, EFI_STATUS *status);


bool framebuffer_loader_execute(const efi_context *efi_context, boot_framebuffer *framebuffer) {
    *framebuffer = (boot_framebuffer){0};
    EFI_STATUS status = EFI_SUCCESS;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *graphics_output = framebuffer_loader_acquire(efi_context, &status);
    if (graphics_output == nullptr || graphics_output->Mode == nullptr || graphics_output->Mode->Info == nullptr) {
        printer_printf("Boot failed: failed to acquire framebuffer, status=0x%llX.\n", (unsigned long long)status);
        return false;
    }

    const EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *mode = graphics_output->Mode;
    const EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *info = mode->Info;
    if (info->PixelFormat != PixelBlueGreenRedReserved8BitPerColor) {
        printer_printf("Boot failed: framebuffer must use BGR 8-bit pixels.\n");
        return false;
    }
    if (mode->FrameBufferBase == 0 || info->HorizontalResolution == 0 || info->VerticalResolution == 0 ||
        info->PixelsPerScanLine < info->HorizontalResolution) {
        printer_printf("Boot failed: framebuffer has invalid dimensions or address.\n");
        return false;
    }

    const uint64_t pixels = (uint64_t)info->PixelsPerScanLine * info->VerticalResolution;
    if (pixels > UINT64_MAX / sizeof(uint32_t) || mode->FrameBufferSize < pixels * sizeof(uint32_t)) {
        printer_printf("Boot failed: framebuffer is smaller than its dimensions require.\n");
        return false;
    }

    *framebuffer = (boot_framebuffer){
        .address = mode->FrameBufferBase,
        .width = info->HorizontalResolution,
        .height = info->VerticalResolution,
        .pixels_per_scan_line = info->PixelsPerScanLine,
    };
    return true;
}


static EFI_GRAPHICS_OUTPUT_PROTOCOL* framebuffer_loader_acquire(const efi_context *efi_context, EFI_STATUS *status) {
    EFI_GUID graphics_output_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    const EFI_BOOT_SERVICES *boot_services = efi_context->system_table->BootServices;
    void *protocol = nullptr;
    *status = boot_services->HandleProtocol(
        efi_context->system_table->ConsoleOutHandle,
        &graphics_output_guid,
        &protocol
    );
    if (!EFI_ERROR(*status) && protocol != nullptr) {
        return protocol;
    }

    protocol = nullptr;
    *status = boot_services->LocateProtocol(&graphics_output_guid, nullptr, &protocol);
    if (EFI_ERROR(*status)) {
        return nullptr;
    }
    if (protocol == nullptr) {
        *status = EFI_DEVICE_ERROR;
    }
    return protocol;
}
