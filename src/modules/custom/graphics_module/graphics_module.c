//
// Created by nikita on 08.12.2026.
//

#include "graphics_module.h"
#include "../../../core/engine.h"
#include "../../../core/engine_boot_context.h"
#include "../../../lib/colors.h"
#include "debug_font.h"
#include "../../../lib/memory.h"
#include "../logger_module/logger_module.h"
#include "../memory_module/memory_module.h"
#include "../memory_module/mpage.h"


static void graphics_module_on_create();
static void graphics_module_on_destroy();
static void graphics_module_on_start();
static void graphics_module_on_stop();
const struct module_vtable graphics_module_vtable = {
    .name = "graphics",
    .on_create = graphics_module_on_create,
    .on_destroy = graphics_module_on_destroy,
    .on_start = graphics_module_on_start,
    .on_stop = graphics_module_on_stop
};
struct graphics_module {
    struct module base;
    EFI_GRAPHICS_OUTPUT_PROTOCOL* graphics_output;

    uint32_t *fb;
    uint32_t fb_width;
    uint32_t fb_height;
    uint32_t fb_pitch;
    uint32_t fb_len;
    uint32_t fb_size;

    uint64_t bb_paged_size;
    uint32_t *bb;
} graphics_module;


static uint32_t* graphics_module_get_buffer() {
    return graphics_module.bb ? graphics_module.bb : graphics_module.fb;
}


static void graphics_module_on_create() {
    const struct engine_boot_context* engine_context = engine_get_boot_context();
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
    graphics_module.fb_len = graphics_module.fb_pitch * graphics_module.fb_height;
    graphics_module.fb_size = graphics_module.fb_len * sizeof(uint32_t);
}
static void graphics_module_on_destroy() {

}


static void graphics_module_on_start() {
    graphics_module.bb_paged_size = (graphics_module.fb_size / MPAGE_SIZE) + (graphics_module.fb_size % MPAGE_SIZE > 0);
    graphics_module.bb = memory_module_reserve_pages(graphics_module.bb_paged_size);
    const bool fb_ok = graphics_module.fb;
    const bool bb_ok = graphics_module.bb;
    LOG(fb_ok ? (bb_ok ? INFO : WARN) : ERROR, "Graphics module fb_ok=%u bb_ok=%u", fb_ok, bb_ok);
}
static void graphics_module_on_stop() {
    memory_module_free_pages(graphics_module.bb, graphics_module.bb_paged_size);
    graphics_module.bb = NULL;
}




void graphics_module_present() {
    if (!graphics_module.fb || !graphics_module.bb) {
        return;
    }
    memcpy(graphics_module.fb, graphics_module.bb, graphics_module.fb_size);
}


void graphics_module_clear_screen(const uint32_t color) {
    if (!graphics_module.fb) {
        return;
    }
    memset32(graphics_module_get_buffer(), color, graphics_module.fb_len);
}

void graphics_module_draw_debug_char(const uint32_t x, const uint32_t y, const char c, const uint32_t color) {
    if (!graphics_module.fb || c < 32 || c > 126) {
        return;
    }

    if (x + DEBUG_FONT_SIZE > graphics_module.fb_width || y + DEBUG_FONT_SIZE > graphics_module.fb_height) {
        return;
    }

    uint32_t *buffer = graphics_module_get_buffer();

    const uint8_t *glyph = debug_font[(uint8_t)c];
    uint32_t index = y * graphics_module.fb_pitch + x;

    for (uint32_t row = 0; row < DEBUG_FONT_SIZE; row++) {
        const uint8_t line = glyph[row];
        for (uint32_t col = 0; col < DEBUG_FONT_SIZE; col++) {
            if (line & (1 << col)) {
                buffer[index + col] = color;
            }
        }
        index += graphics_module.fb_pitch;
    }
}
void graphics_module_draw_debug_string(const uint32_t x, const uint32_t y, const char *s, const uint32_t color) {
    if (!graphics_module.fb || s == NULL) {
        return;
    }
    uint32_t current_x = x;
    uint32_t current_y = y;
    while (true) {
        const char c = *s;
        s++;
        if (c == '\0') {
            break;
        }
        if (c == '\n') {
            current_x = x;
            current_y += (DEBUG_FONT_SIZE + DEBUG_FONT_RECOMMENDED_Y_SPACE);
            continue;
        }
        graphics_module_draw_debug_char(current_x, current_y, c, color);
        current_x += (DEBUG_FONT_SIZE + DEBUG_FONT_RECOMMENDED_X_SPACE);
    }
}

uint32_t graphics_module_fb_width() {
    return graphics_module.fb_width;
}
uint32_t graphics_module_fb_height() {
    return graphics_module.fb_height;
}