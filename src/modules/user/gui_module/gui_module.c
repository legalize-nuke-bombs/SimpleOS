//
// Created by nikita on 13.12.2026.
//

#include "gui_module.h"
#include "../../core/graphics_module/graphics_module.h"
#include "../memory_module/memory_module.h"
#include "../memory_module/mpage.h"
#include "../../../lib/colors.h"
#include "../../../lib/math.h"
#include "../../../lib/memory.h"


static void gui_module_on_create();
static void gui_module_on_destroy();
const struct user_module_vtable gui_module_vtable = {
    .base.name = "gui",
    .base.on_create = gui_module_on_create,
    .base.on_destroy = gui_module_on_destroy,
    MODULE_DEPS(&memory_module)
};
struct gui_module {
    struct user_module base;
    uint32_t *bb;
    uint64_t bb_paged_size;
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
    const uint64_t bb_size = graphics_module_fb_size();
    gui_module.bb_paged_size = bb_size / MPAGE_SIZE + (bb_size % MPAGE_SIZE > 0);
    gui_module.bb = memory_module_reserve_pages(gui_module.bb_paged_size);
    if (gui_module.bb) {
        graphics_module_reserve(&gui_module, gpriority_gui, gui_module_on_graphics_available, gui_module_on_graphics_revoke);
    }
}
static void gui_module_on_destroy() {
    if (gui_module.bb) {
        graphics_module_release(&gui_module);
        memory_module_free_pages(gui_module.bb, gui_module.bb_paged_size);
    }
}






static void gui_module_put_pixel_aa(uint32_t *fb, const uint32_t pitch_pixels, const uint32_t w, const uint32_t h, const int32_t x, const int32_t y, const uint8_t alpha) {
    if (alpha == 0 || x < 0 || y < 0 || (uint32_t)x >= w || (uint32_t)y >= h) {
        return;
    }

    const uint32_t idx = (uint32_t)y * pitch_pixels + (uint32_t)x;
    if (alpha == 255) {
        fb[idx] = color_white32;
        return;
    }

    const uint32_t bg = fb[idx];
    const uint32_t r = (((bg >> 16) & 0xFF) * (255 - alpha) + 255 * alpha) / 255;
    const uint32_t g = (((bg >> 8) & 0xFF) * (255 - alpha) + 255 * alpha) / 255;
    const uint32_t b = ((bg & 0xFF) * (255 - alpha) + 255 * alpha) / 255;

    fb[idx] = 0xFF000000U | (r << 16) | (g << 8) | b;
}

static void gui_module_draw_aa_circle(uint32_t *fb, const uint32_t pitch_pixels, const uint32_t w, const uint32_t h, const int32_t cx, const int32_t cy, const int32_t r) {
    const int32_t bound = r + 2;
    const int32_t r_fixed = r * 256;

    for (int32_t dy = -bound; dy <= bound; dy++) {
        for (int32_t dx = -bound; dx <= bound; dx++) {
            const int32_t aa_edge = 256;
            const uint32_t dist_fixed = isqrt32((uint32_t)(dx * dx + dy * dy) * 65536U);
            if ((int32_t)dist_fixed <= r_fixed - aa_edge) {
                gui_module_put_pixel_aa(fb, pitch_pixels, w, h, cx + dx, cy + dy, 255);
            }
            else if ((int32_t)dist_fixed < r_fixed) {
                const uint8_t alpha = (uint8_t)(((r_fixed - (int32_t)dist_fixed) * 255) / aa_edge);
                gui_module_put_pixel_aa(fb, pitch_pixels, w, h, cx + dx, cy + dy, alpha);
            }
        }
    }
}

static void gui_module_draw_smile_face(uint32_t *fb, const uint32_t width, const uint32_t height, const uint32_t pitch_pixels) {
    const int32_t screen_cx = (int32_t)(width / 2);
    const int32_t screen_cy = (int32_t)(height / 2);

    const int32_t min_dim = (int32_t)(width < height ? width : height);
    const int32_t size = min_dim / 9;

    int32_t stroke = size * 16 / 100;
    if (stroke < 3) {
        stroke = 3;
    }
    const int32_t half_stroke = stroke / 2;

    const int32_t arc_r = size * 72 / 100;
    const int32_t limit_x = (arc_r * 574) / 1000;
    const int32_t limit_y = (arc_r * 819) / 1000;

    const int32_t eye_dist_from_arc_center = size * 12 / 100;
    const int32_t eye_y_offset = size * 36 / 100;
    const int32_t eye_r = stroke * 68 / 100;

    const int32_t left_edge = -(arc_r + half_stroke);
    const int32_t right_edge = eye_dist_from_arc_center + eye_r;
    const int32_t optical_shift_x = size * 14 / 100;
    const int32_t arc_cx = screen_cx - (left_edge + right_edge) / 2 + optical_shift_x;

    const int32_t bound = arc_r + stroke + 2;
    const int32_t r_fixed = arc_r * 256;
    const int32_t half_stroke_fixed = half_stroke * 256;
    const int32_t aa_edge = 256;

    for (int32_t dy = -bound; dy <= bound; dy++) {
        for (int32_t dx = -bound; dx <= 0; dx++) {
            const int32_t abs_dy = dy < 0 ? -dy : dy;
            const int32_t abs_dx = -dx;
            if (abs_dx * 819 < abs_dy * 574) {
                continue;
            }

            const uint32_t dist_fixed = isqrt32((uint32_t)(dx * dx + dy * dy) * 65536U);
            int32_t diff = (int32_t)dist_fixed - r_fixed;
            if (diff < 0) {
                diff = -diff;
            }

            if (diff <= half_stroke_fixed - aa_edge) {
                gui_module_put_pixel_aa(fb, pitch_pixels, width, height, arc_cx + dx, screen_cy + dy, 255);
            }
            else if (diff < half_stroke_fixed) {
                const uint8_t alpha = (uint8_t)(((half_stroke_fixed - diff) * 255) / aa_edge);
                gui_module_put_pixel_aa(fb, pitch_pixels, width, height, arc_cx + dx, screen_cy + dy, alpha);
            }
        }
    }

    gui_module_draw_aa_circle(fb, pitch_pixels, width, height, arc_cx - limit_x, screen_cy - limit_y, half_stroke);
    gui_module_draw_aa_circle(fb, pitch_pixels, width, height, arc_cx - limit_x, screen_cy + limit_y, half_stroke);

    const int32_t eye_x = arc_cx + eye_dist_from_arc_center;
    gui_module_draw_aa_circle(fb, pitch_pixels, width, height, eye_x, screen_cy - eye_y_offset, eye_r);
    gui_module_draw_aa_circle(fb, pitch_pixels, width, height, eye_x, screen_cy + eye_y_offset, eye_r);
}


static void gui_module_draw_screen() {
    if (!gui_module.graphics_available || !gui_module.bb) {
        return;
    }

    memset32(gui_module.bb, color_black32, graphics_module_fb_len());
    gui_module_draw_smile_face(gui_module.bb, graphics_module_fb_width(), graphics_module_fb_height(), graphics_module_fb_pitch());
    graphics_module_put_pixels(gui_module.bb);
}
