//
// Created by nikita on 16.12.2026.
//

#include "main.h"

#define PAGE_SIZE 4096
#define COLOR_BLACK 0x00000000
#define COLOR_WHITE 0xFFFFFFFF

static const uint64_t PID = 228;
static const uint64_t TEXT_TAB = 2;
static const uint64_t GRAPHICS_TAB = 0;


static uint32_t isqrt32(uint32_t n) {
    uint32_t root = 0;
    uint32_t bit = 1073741824U;

    while (bit > n) {
        bit /= 4;
    }
    while (bit != 0) {
        if (n >= root + bit) {
            n -= root + bit;
            root = root / 2 + bit;
        }
        else {
            root /= 2;
        }
        bit /= 4;
    }
    return root;
}

static void put_pixel_aa(uint32_t *bb, const uint32_t pitch, const uint32_t width, const uint32_t height, const int32_t x, const int32_t y, const uint8_t alpha) {
    if (alpha == 0 || x < 0 || y < 0 || (uint32_t)x >= width || (uint32_t)y >= height) {
        return;
    }

    const uint32_t idx = (uint32_t)y * pitch + (uint32_t)x;
    if (alpha == 255) {
        bb[idx] = COLOR_WHITE;
        return;
    }

    const uint32_t bg = bb[idx];
    const uint32_t r = (((bg >> 16) & 0xFF) * (255 - alpha) + 255 * alpha) / 255;
    const uint32_t g = (((bg >> 8) & 0xFF) * (255 - alpha) + 255 * alpha) / 255;
    const uint32_t b = ((bg & 0xFF) * (255 - alpha) + 255 * alpha) / 255;
    bb[idx] = 0xFF000000U | (r << 16) | (g << 8) | b;
}

static void draw_aa_circle(uint32_t *bb, const uint32_t pitch, const uint32_t width, const uint32_t height, const int32_t cx, const int32_t cy, const int32_t r) {
    const int32_t bound = r + 2;
    const int32_t r_fixed = r * 256;

    for (int32_t dy = -bound; dy <= bound; dy++) {
        for (int32_t dx = -bound; dx <= bound; dx++) {
            const int32_t aa_edge = 256;
            const uint32_t dist_fixed = isqrt32((uint32_t)(dx * dx + dy * dy) * 65536U);
            if ((int32_t)dist_fixed <= r_fixed - aa_edge) {
                put_pixel_aa(bb, pitch, width, height, cx + dx, cy + dy, 255);
            }
            else if ((int32_t)dist_fixed < r_fixed) {
                const uint8_t alpha = (uint8_t)(((r_fixed - (int32_t)dist_fixed) * 255) / aa_edge);
                put_pixel_aa(bb, pitch, width, height, cx + dx, cy + dy, alpha);
            }
        }
    }
}

static void draw_smile_face(uint32_t *bb, const uint32_t width, const uint32_t height, const uint32_t pitch) {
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
                put_pixel_aa(bb, pitch, width, height, arc_cx + dx, screen_cy + dy, 255);
            }
            else if (diff < half_stroke_fixed) {
                const uint8_t alpha = (uint8_t)(((half_stroke_fixed - diff) * 255) / aa_edge);
                put_pixel_aa(bb, pitch, width, height, arc_cx + dx, screen_cy + dy, alpha);
            }
        }
    }

    draw_aa_circle(bb, pitch, width, height, arc_cx - limit_x, screen_cy - limit_y, half_stroke);
    draw_aa_circle(bb, pitch, width, height, arc_cx - limit_x, screen_cy + limit_y, half_stroke);

    const int32_t eye_x = arc_cx + eye_dist_from_arc_center;
    draw_aa_circle(bb, pitch, width, height, eye_x, screen_cy - eye_y_offset, eye_r);
    draw_aa_circle(bb, pitch, width, height, eye_x, screen_cy + eye_y_offset, eye_r);
}


int main(const api *api) {
    if (!api->display_book_tab(PID, TEXT_TAB)) {
        return 1;
    }
    api->console_print(PID, TEXT_TAB, "Hello world\n", (uint32_t)-1);
    api->console_flush(PID, TEXT_TAB);
    api->display_release_tab(PID, TEXT_TAB);

    if (!api->display_book_tab(PID, GRAPHICS_TAB)) {
        return 1;
    }

    const uint32_t width = api->graphics_width();
    const uint32_t height = api->graphics_height();
    const uint32_t pitch = api->graphics_pitch();
    const uint64_t bb_size = api->graphics_size();
    const uint64_t pages_num = bb_size / PAGE_SIZE + (bb_size % PAGE_SIZE != 0);
    uint32_t *bb = api->memory_reserve_pages(pages_num);
    if (bb == 0) {
        api->display_release_tab(PID, GRAPHICS_TAB);
        return 1;
    }

    for (uint64_t i = 0; i < bb_size / sizeof(uint32_t); i++) {
        bb[i] = COLOR_BLACK;
    }
    draw_smile_face(bb, width, height, pitch);

    for (;;) {
        api->graphics_put_pixels(PID, GRAPHICS_TAB, bb);
    }
}
