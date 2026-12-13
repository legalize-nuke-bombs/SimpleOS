//
// Created by nikita on 13.12.2026.
//

#include "gui_module.h"
#include "../../core/graphics_module/graphics_module.h"
#include "../../user/hgraphics_module/hgraphics_module.h"
#include "../../../lib/colors.h"


static void gui_module_on_create();
static void gui_module_on_destroy();
const struct user_module_vtable gui_module_vtable = {
    .base.name = "gui",
    .base.on_create = gui_module_on_create,
    .base.on_destroy = gui_module_on_destroy,
    MODULE_DEPS(&hgraphics_module)
};
struct gui_module {
    struct user_module base;
    bool graphics_available;
} gui_module;


static void gui_module_draw_screen();

static void gui_module_on_graphics_available() {
    gui_module.graphics_available = true;
    gui_module_draw_screen();
}
static void gui_module_on_graphics_revoke() {
    gui_module.graphics_available = false;
}

static void gui_module_on_create() {
    graphics_module_reserve(&gui_module, gpriority_gui, gui_module_on_graphics_available, gui_module_on_graphics_revoke);
}
static void gui_module_on_destroy() {
    graphics_module_release(&gui_module);
}





static void put_pixel(uint32_t *fb, const uint32_t pitch_pixels, const uint32_t w, const uint32_t h, const int32_t x, const int32_t y, const uint32_t color) {
    if (x < 0 || y < 0 || (uint32_t)x >= w || (uint32_t)y >= h) {
        return;
    }
    fb[(uint32_t)y * pitch_pixels + (uint32_t)x] = color;
}

static void draw_filled_circle(uint32_t *fb, const uint32_t pitch_pixels, const uint32_t w, const uint32_t h, const int32_t cx, const int32_t cy, const int32_t r, const uint32_t color) {
    const int32_t r2 = r * r;
    for (int32_t dy = -r; dy <= r; dy++) {
        for (int32_t dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r2) {
                put_pixel(fb, pitch_pixels, w, h, cx + dx, cy + dy, color);
            }
        }
    }
}

static void draw_smile_face(uint32_t *fb, const uint32_t width, const uint32_t height, const uint32_t pitch_pixels) {
    const uint32_t color = color_white32;

    const int32_t cx = (int32_t)(width / 2);
    const int32_t cy = (int32_t)(height / 2);

    const int32_t min_dim = (int32_t)(width < height ? width : height);
    const int32_t scale = min_dim / 4;

    int32_t thickness = scale / 6;
    if (thickness < 4) {
        thickness = 4;
    }

    const int32_t arc_cx = cx + scale / 6;
    const int32_t r_outer = scale;
    const int32_t r_inner = r_outer - thickness;
    const int32_t r_outer2 = r_outer * r_outer;
    const int32_t r_inner2 = r_inner * r_inner;
    const int32_t max_dx = -r_outer / 5;

    for (int32_t dy = -r_outer; dy <= r_outer; dy++) {
        for (int32_t dx = -r_outer; dx <= max_dx; dx++) {
            const int32_t dist2 = dx * dx + dy * dy;
            if (dist2 <= r_outer2 && dist2 >= r_inner2) {
                put_pixel(fb, pitch_pixels, width, height, arc_cx + dx, cy + dy, color);
            }
        }
    }

    const int32_t dot_x = cx + scale / 3;
    const int32_t dot_offset_y = scale * 4 / 10;
    int32_t dot_radius = thickness * 6 / 10;
    if (dot_radius < 3) {
        dot_radius = 3;
    }

    draw_filled_circle(fb, pitch_pixels, width, height, dot_x, cy - dot_offset_y, dot_radius, color);
    draw_filled_circle(fb, pitch_pixels, width, height, dot_x, cy + dot_offset_y, dot_radius, color);
}


static void gui_module_draw_screen() {
    graphics_module_clear_screen(color_black32);
    draw_smile_face(graphics_module_get_buffer(), graphics_module_fb_width(), graphics_module_fb_height(), graphics_module_fb_pitch());
    graphics_module_present();
}
