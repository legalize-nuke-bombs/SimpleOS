//
// Created by nikita on 08.12.2026.
//

#include "graphics_module.h"
#include "../../../core/engine.h"
#include "../../../core/engine_context.h"
#include "../../../lib/colors.h"

static void graphics_module_on_create();
static void graphics_module_on_destroy();
const struct module_vtable graphics_module_vtable = {
    .name = "graphics",
    .on_create = graphics_module_on_create,
    .on_destroy = graphics_module_on_destroy,
};
struct graphics_module {
    struct module base;
    EFI_GRAPHICS_OUTPUT_PROTOCOL* graphics_output;
    uint32_t *fb;
    uint32_t fb_width;
    uint32_t fb_height;
    uint32_t fb_pitch;
    uint32_t fb_size;
} graphics_module;


static void graphics_module_on_create() {
    const struct engine_context* engine_context = engine_get_context();
    const EFI_SYSTEM_TABLE* system_table = engine_context->system_table;
    const EFI_BOOT_SERVICES* boot_services = system_table->BootServices;
    EFI_GUID graphics_output_protocol_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;

    const EFI_STATUS status = boot_services->LocateProtocol(&graphics_output_protocol_guid, NULL, (void**)&graphics_module.graphics_output);
    if (EFI_ERROR(status) || graphics_module.graphics_output == NULL || graphics_module.graphics_output->Mode == NULL) {
        return;
    }

    graphics_module.fb = (uint32_t*)graphics_module.graphics_output->Mode->FrameBufferBase;
    graphics_module.fb_width = graphics_module.graphics_output->Mode->Info->HorizontalResolution;
    graphics_module.fb_height = graphics_module.graphics_output->Mode->Info->VerticalResolution;
    graphics_module.fb_pitch = graphics_module.graphics_output->Mode->Info->PixelsPerScanLine;
    graphics_module.fb_size = graphics_module.fb_width * graphics_module.fb_pitch;

    graphics_module_clear_screen(color_black);
}
static void graphics_module_on_destroy() {

}


void graphics_module_clear_screen(const uint32_t color) {
    if (graphics_module.fb == NULL) {
        return;
    }
    for (uint32_t i = 0; i < graphics_module.fb_size; i++) {
        graphics_module.fb[i] = color;
    }
}