//
// Created by nikita on 08.12.2026.
//

#include "graphics_module.h"
#include "../../../core/engine.h"
#include "../../../core/engine_boot_context.h"
#include "../../../lib/memory.h"
#include "../logger_module/logger_module.h"
#include "gbooking.h"
#include "../panic_module/panic_module.h"



// GBooking is not real protection, but convenient resource sharing system among kernel ring0 modules
#define MAX_GBOOKINGS_NUM 8


static void graphics_module_on_create();
static void graphics_module_on_destroy();
const struct core_module_vtable graphics_module_vtable = {
    .base.name = "graphics",
    .base.on_create = graphics_module_on_create,
    .base.on_destroy = graphics_module_on_destroy
};
struct graphics_module {
    struct core_module base;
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




static bool graphics_module_validate_client(const void *client) {
    if (client == NULL) {
        PANIC(graphics_module_vtable.base.name, "Bad buffer access: passed client is NULL"); return false;
    }
    if (graphics_module.bookings_num == 0) {
        PANIC(graphics_module_vtable.base.name, "Bad buffer access: no bookings"); return false;
    }
    if (graphics_module.bookings[0].client != client) {
        PANIC(graphics_module_vtable.base.name, "Bad buffer access: passed client does not have active booking"); return false;
    }
    return true;
}



void graphics_module_clear_screen(const void *client, const uint32_t color) {
    if (!graphics_module_validate_client(client) || !graphics_module.fb) {
        return;
    }
    memset32(graphics_module_get_current_buffer(client), color, graphics_module.fb_len);
}
void graphics_module_present(const void *client) {
    if (!graphics_module_validate_client(client) || !graphics_module.fb || !graphics_module.bb) {
        return;
    }
    memcpy(graphics_module.fb, graphics_module.bb, graphics_module.fb_size);
}


uint32_t* graphics_module_get_current_buffer(const void *client) {
    if (!graphics_module_validate_client(client) || !graphics_module.fb) {
        return NULL;
    }
    return graphics_module.bb ? graphics_module.bb : graphics_module.fb;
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


void graphics_module_reserve(const void *client, const enum gpriority priority, void (*on_available)(), void (*on_revoke)()) {
    if (!client || graphics_module.bookings_num >= MAX_GBOOKINGS_NUM) {
        return;
    }
    for (uint32_t i = 0; i < graphics_module.bookings_num; i++) {
        if (graphics_module.bookings[i].client == client) {
            return;
        }
    }

    uint32_t insert_idx = graphics_module.bookings_num;
    while (insert_idx > 0 && graphics_module.bookings[insert_idx - 1].priority < priority) {
        graphics_module.bookings[insert_idx] = graphics_module.bookings[insert_idx - 1];
        insert_idx--;
    }

    const struct gbooking prev_active = graphics_module.bookings[0];

    graphics_module.bookings[insert_idx] = (struct gbooking) {
        .client = client,
        .priority = priority,
        .on_available = on_available,
        .on_revoke = on_revoke
    };
    graphics_module.bookings_num++;

    if (insert_idx == 0) {
        if (graphics_module.bookings_num > 1 && prev_active.on_revoke) {
            prev_active.on_revoke();
        }
        if (on_available) {
            on_available();
        }
    }
}
void graphics_module_release(const void *client) {
    if (!client) {
        return;
    }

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
