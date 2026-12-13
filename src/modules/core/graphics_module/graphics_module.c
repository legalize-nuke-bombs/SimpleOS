//
// Created by nikita on 08.12.2026.
//

#include "graphics_module.h"
#include "../../../core/engine.h"
#include "../../../core/engine_boot_context.h"
#include "debug_font.h"
#include "../../../lib/memory.h"
#include "../logger_module/logger_module.h"
#include "../../../lib/algorithms.h"


struct gbooking {
    const void *client;
    uint32_t priority;
    void (*on_available)();
    void (*on_revoke)();
};
#define MAX_GBOOKINGS_NUM 8


static void graphics_module_on_create();
static void graphics_module_on_destroy();
const struct module_vtable graphics_module_vtable = {
    .name = "graphics",
    .on_create = graphics_module_on_create,
    .on_destroy = graphics_module_on_destroy
};
struct graphics_module {
    struct module base;
    EFI_GRAPHICS_OUTPUT_PROTOCOL* graphics_output;

    uint32_t *fb;
    uint32_t fb_width;
    uint32_t fb_height;
    uint32_t fb_pitch;
    uint64_t fb_len;
    uint64_t fb_size;

    uint32_t *bb;

    struct gbooking bookings[MAX_GBOOKINGS_NUM];
    uint32_t bookings_num;
} graphics_module;


uint32_t* graphics_module_get_buffer() {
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
    graphics_module.fb_len = (uint64_t)graphics_module.fb_pitch * (uint64_t)graphics_module.fb_height;
    graphics_module.fb_size = graphics_module.fb_len * sizeof(uint32_t);
}
static void graphics_module_on_destroy() {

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
uint32_t graphics_module_fb_pitch() {
    return graphics_module.fb_pitch;
}
uint64_t graphics_module_fb_len() {
    return graphics_module.fb_len;
}
uint64_t graphics_module_fb_size() {
    return graphics_module.fb_size;
}

void graphics_module_setup_bb(uint32_t *bb) {
    graphics_module.bb = bb;
}
void graphics_module_drop_bb(const uint32_t *bb) {
    if (graphics_module.bb == bb) {
        graphics_module.bb = NULL;
    }
}

static int32_t graphics_module_cmp_bookings(const void *a, const void *b) {
    const uint32_t first_p = ((struct gbooking*)a)->priority;
    const uint32_t second_p = ((struct gbooking*)b)->priority;
    return (first_p < second_p) ? 1 : ((first_p > second_p) ? -1 : 0);
}
void graphics_module_reserve(const void *client, const enum gpriority priority, void (*on_available)(), void (*on_revoke)()) {
    if (graphics_module.bookings_num >= MAX_GBOOKINGS_NUM) {
        return;
    }
    for (uint32_t i = 0; i < graphics_module.bookings_num; i++) {
        if (graphics_module.bookings[i].client == client) {
            return;
        }
    }

    const struct gbooking prev_active = graphics_module.bookings_num > 0 ? graphics_module.bookings[0] : (struct gbooking){0};

    graphics_module.bookings[graphics_module.bookings_num++] = (struct gbooking) {
        .client = client,
        .priority = priority,
        .on_available = on_available,
        .on_revoke = on_revoke
    };
    qsort(graphics_module.bookings, graphics_module.bookings_num, sizeof(struct gbooking), graphics_module_cmp_bookings);

    if (graphics_module.bookings[0].client == prev_active.client) {
        return;
    }
    if (prev_active.client) {
        prev_active.on_revoke();
    }
    graphics_module.bookings[0].on_available();
}

void graphics_module_release(const void *client) {
    uint32_t idx = graphics_module.bookings_num;
    for (uint32_t i = 0; i < graphics_module.bookings_num; i++) {
        if (graphics_module.bookings[i].client == client) {
            idx = i;
            break;
        }
    }
    if (idx == graphics_module.bookings_num) {
        return;
    }

    const struct gbooking target = graphics_module.bookings[idx];

    for (uint32_t i = idx; i + 1 < graphics_module.bookings_num; i++) {
        graphics_module.bookings[i] = graphics_module.bookings[i + 1];
    }
    graphics_module.bookings_num--;

    if (idx != 0) {
        return;
    }

    target.on_revoke();

    if (graphics_module.bookings_num > 0) {
        graphics_module.bookings[0].on_available();
    }
}
