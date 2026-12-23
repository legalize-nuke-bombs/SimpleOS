//
// Created by nikita on 08.12.2026.
//

#include "graphics_module.h"
#include "core/engine.h"
#include "core/engine_boot_context.h"
#include <shared/memory.h>


static void graphics_module_on_create();
static void graphics_module_on_destroy();
const struct core_module_vtable graphics_module_vtable = {
    .base.name = "graphics",
    .base.on_create = graphics_module_on_create,
    .base.on_destroy = graphics_module_on_destroy
};
struct graphics_module {
    struct core_module base;

    uint32_t *fb;
    uint32_t fb_width;
    uint32_t fb_height;
    uint32_t fb_pitch;
    uint64_t fb_len;
    uint64_t fb_size;
} graphics_module;


static void graphics_module_on_create() {
    const boot_framebuffer *framebuffer = &engine_get_boot_context()->info->framebuffer;
    if (framebuffer->address == 0 || framebuffer->width == 0 || framebuffer->height == 0 || framebuffer->pitch == 0) {
        return;
    }

    graphics_module.fb = (uint32_t*)framebuffer->address;
    graphics_module.fb_width = framebuffer->width;
    graphics_module.fb_height = framebuffer->height;
    graphics_module.fb_pitch = framebuffer->pitch;
    graphics_module.fb_len = (uint64_t)framebuffer->pitch * (uint64_t)framebuffer->height;
    graphics_module.fb_size = graphics_module.fb_len * sizeof(uint32_t);
}
static void graphics_module_on_destroy() {

}


uint32_t* graphics_module_direct_fb() {
    // TODO Прямая запись сюда (не чтение) подозрительно медленно по сравнению с подходом через бекбуфер
    return graphics_module.fb;
}

void graphics_module_put_pixels(const uint32_t *bb) {
    if (!graphics_module.fb || !bb) {
        return;
    }
    memcpy(graphics_module.fb, bb, graphics_module.fb_size);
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
