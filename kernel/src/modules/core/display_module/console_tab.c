//
// Created by nikita on 10.12.2026.
//

#include "console_tab.h"
#include "modules/core/graphics_module/graphics_module.h"
#include "debug_font.h"
#include <shared/colors.h>
#include <shared/limits.h>
#include <shared/memory.h>


void console_tab_create(struct console_tab *this, const uint32_t bg_color) {
    console_chars_create(&this->chars);
    this->line_start = 0;
    this->cursor_x = 0;
    this->bg_color = bg_color;
}
void console_tab_destroy(struct console_tab *this) {

}

static uint32_t console_tab_max_visible_lines() {
    const uint32_t screen_height = graphics_module_fb_height();
    if (screen_height <= CONSOLE_TAB_PADDING_Y * 2) {
        return 1;
    }

    const uint32_t lines = (screen_height - CONSOLE_TAB_PADDING_Y * 2) / (DEBUG_FONT_SIZE + DEBUG_FONT_RECOMMENDED_Y_SPACE);
    return lines > 0 ? lines : 1;
}
static uint32_t console_tab_max_visible_line_length() {
    const uint32_t screen_width = graphics_module_fb_width();
    if (screen_width == 0) {
        return UINT32_MAX;
    }
    if (screen_width <= CONSOLE_TAB_PADDING_X * 2) {
        return 1;
    }

    const uint32_t char_step = DEBUG_FONT_SIZE + DEBUG_FONT_RECOMMENDED_X_SPACE;
    const uint32_t cols = (screen_width - CONSOLE_TAB_PADDING_X * 2) / char_step;
    return cols > 0 ? cols : 1;
}


static void console_tab_append_char(struct console_tab *this, const char c, const uint8_t color, const bool automatic_newline) {
    if (console_chars_full(&this->chars)) {
        console_chars_pop_front(&this->chars);
    }
    console_chars_push(&this->chars, &(struct console_char){
        .c = c,
        .color = color,
        .automatic_newline = automatic_newline
    });
}

static void console_tab_newline(struct console_tab *this, const bool automatic) {
    console_tab_append_char(this, '\n', color_white8, automatic);
    this->line_start = console_chars_end(&this->chars);
    this->cursor_x = 0;
}

static void console_tab_draw_debug_char(uint32_t *buffer, const uint32_t fb_width, const uint32_t fb_height, const uint32_t fb_pitch, const uint32_t x, const uint32_t y, const char c, const uint32_t color) {
    if (!buffer || c < 32 || c > 126) {
        return;
    }

    if (x + DEBUG_FONT_SIZE > fb_width || y + DEBUG_FONT_SIZE > fb_height) {
        return;
    }

    const uint8_t *glyph = debug_font[(uint8_t)c];
    uint32_t index = y * fb_pitch + x;

    for (uint32_t row = 0; row < DEBUG_FONT_SIZE; row++) {
        const uint8_t line = glyph[row];
        for (uint32_t col = 0; col < DEBUG_FONT_SIZE; col++) {
            if (line & (1 << col)) {
                buffer[index + col] = color;
            }
        }
        index += fb_pitch;
    }
}

void console_tab_present(const struct console_tab *this) {
    uint32_t *buffer = graphics_module_direct_fb();
    const uint32_t fb_width = graphics_module_fb_width();
    const uint32_t fb_height = graphics_module_fb_height();
    const uint32_t fb_pitch = graphics_module_fb_pitch();

    const uint32_t visible_limit = console_tab_max_visible_lines();
    const uint64_t begin = console_chars_begin(&this->chars);
    const uint64_t end = console_chars_end(&this->chars);
    uint64_t first_visible = begin;
    uint32_t lines_found = 0;

    for (uint64_t i = end; i > begin; i--) {
        if (console_chars_get(&this->chars, i - 1)->c == '\n') {
            lines_found++;
            if (lines_found == visible_limit) {
                first_visible = i;
                break;
            }
        }
    }

    if (buffer) {
        memset32(buffer, this->bg_color, graphics_module_fb_len());
    }
    uint32_t draw_y = CONSOLE_TAB_PADDING_Y;
    uint64_t line_start = first_visible;

    for (uint64_t i = first_visible; i <= end; i++) {
        if (i != end && console_chars_get(&this->chars, i)->c != '\n') {
            continue;
        }

        uint32_t draw_x = CONSOLE_TAB_PADDING_X;
        for (uint64_t j = line_start; j < i; j++) {
            const struct console_char ch = *console_chars_get(&this->chars, j);
            console_tab_draw_debug_char(buffer, fb_width, fb_height, fb_pitch, draw_x, draw_y, ch.c, color32_from_color8(ch.color));
            draw_x += DEBUG_FONT_SIZE + DEBUG_FONT_RECOMMENDED_X_SPACE;
        }

        draw_y += DEBUG_FONT_SIZE + DEBUG_FONT_RECOMMENDED_Y_SPACE;
        line_start = i + 1;
    }
}

void console_tab_clear(struct console_tab *this) {
    console_chars_clear(&this->chars);
    this->line_start = 0;
    this->cursor_x = 0;
}

void console_tab_put_char(struct console_tab *this, const char c, const uint32_t color) {
    const uint32_t max_len = console_tab_max_visible_line_length();

    if (c == '\r') {
        return;
    }
    if (c == '\n') {
        console_tab_newline(this, false);
        return;
    }
    if (c == '\b') {
        const uint64_t begin = console_chars_begin(&this->chars);
        const uint64_t end = console_chars_end(&this->chars);
        if (this->cursor_x > 0) {
            if (end > begin && end > this->line_start) {
                console_chars_resize(&this->chars, (end - 1) - begin);
            }
            this->cursor_x--;
            return;
        }

        const struct console_char *previous = console_chars_get(&this->chars, end - 1);
        if (previous == NULL || previous->c != '\n' || !previous->automatic_newline) {
            return;
        }
        console_chars_pop_back(&this->chars);

        uint64_t line_start = end - 1;
        while (line_start > begin && console_chars_get(&this->chars, line_start - 1)->c != '\n') {
            line_start--;
        }
        this->line_start = line_start;
        this->cursor_x = (uint32_t)(end - 1 - line_start);
        return;
    }
    if (this->cursor_x >= max_len) {
        console_tab_newline(this, true);
    }

    console_tab_append_char(this, c, color8_from_color32(color), false);
    this->cursor_x++;
}


struct console_tab_fmt_put_char_context {
    struct console_tab *tab;
    uint32_t color;
};
static void console_tab_handle_fmt_put_char(const char c, void *context) {
    const struct console_tab_fmt_put_char_context *cnt = context;
    console_tab_put_char(cnt->tab, c, cnt->color);
}
void console_tab_vprintf(struct console_tab *this, const uint32_t color, const char *fmt, va_list args) {
    if (fmt == NULL) return;
    struct console_tab_fmt_put_char_context ctx = { .tab = this, .color = color };
    vfctprintf(console_tab_handle_fmt_put_char, &ctx, fmt, args);
}

void console_tab_set_bg_color(struct console_tab *this, const uint32_t color) {
    this->bg_color = color;
}
