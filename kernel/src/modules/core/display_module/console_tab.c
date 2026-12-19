//
// Created by nikita on 10.12.2026.
//

#include "console_tab.h"
#include "modules/core/graphics_module/graphics_module.h"
#include "debug_font.h"
#include <shared/colors.h>
#include <shared/limits.h>
#include <shared/memory.h>


void console_tab_create(struct console_tab *this, const uint32_t bg_color, const bool kernel_only) {
    this->bg_color = bg_color;
    this->kernel_only = kernel_only;
}
void console_tab_destroy(struct console_tab *this) {

}

static uint32_t console_tab_tail(const struct console_tab *this) {
    return this->length > CONSOLE_TAB_BUFFER_SIZE ? this->length - CONSOLE_TAB_BUFFER_SIZE : 0;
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


static void console_tab_append_char(struct console_tab *this, const char c, const uint8_t color) {
    this->buffer[this->length % CONSOLE_TAB_BUFFER_SIZE] = (struct console_char){
        .c = c,
        .color = color
    };
    this->length++;
}

static void console_tab_newline(struct console_tab *this) {
    console_tab_append_char(this, '\n', color_white8);
    this->line_start = this->length;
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
    const uint32_t tail = console_tab_tail(this);
    uint32_t first_visible = tail;
    uint32_t lines_found = 0;

    for (uint32_t i = this->length; i > tail; i--) {
        if (this->buffer[(i - 1) % CONSOLE_TAB_BUFFER_SIZE].c == '\n') {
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
    uint32_t line_start = first_visible;

    for (uint32_t i = first_visible; i <= this->length; i++) {
        if (i != this->length && this->buffer[i % CONSOLE_TAB_BUFFER_SIZE].c != '\n') {
            continue;
        }

        uint32_t draw_x = CONSOLE_TAB_PADDING_X;
        for (uint32_t j = line_start; j < i; j++) {
            const struct console_char ch = this->buffer[j % CONSOLE_TAB_BUFFER_SIZE];
            console_tab_draw_debug_char(buffer, fb_width, fb_height, fb_pitch, draw_x, draw_y, ch.c, color32_from_color8(ch.color));
            draw_x += DEBUG_FONT_SIZE + DEBUG_FONT_RECOMMENDED_X_SPACE;
        }

        draw_y += DEBUG_FONT_SIZE + DEBUG_FONT_RECOMMENDED_Y_SPACE;
        line_start = i + 1;
    }
}

void console_tab_clear(struct console_tab *this) {
    this->length = 0;
    this->line_start = 0;
    this->cursor_x = 0;
}

void console_tab_put_char(struct console_tab *this, const char c, const uint32_t color) {
    const uint32_t max_len = console_tab_max_visible_line_length();

    if (c == '\n') {
        console_tab_newline(this);
        return;
    }
    if (c == '\r') {
        if (this->line_start >= console_tab_tail(this)) {
            this->length = this->line_start;
        }
        this->cursor_x = 0;
        return;
    }
    if (this->cursor_x >= max_len) {
        console_tab_newline(this);
    }

    console_tab_append_char(this, c, color);
    this->cursor_x++;
}


struct console_tab_fmt_put_char_context {
    struct console_tab *tab;
    uint8_t color;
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




bool console_tab_try_book(struct console_tab *this, const uint64_t owner_pid) {
    if (this->kernel_only || owner_pid == 0) {
        return false;
    }
    if (this->owner_pid == 0) {
        this->owner_pid = owner_pid;
        return true;
    }
    return this->owner_pid == owner_pid;
}
bool console_tab_try_release(struct console_tab *this, const uint64_t owner_pid) {
    if (owner_pid == 0) {
        return false;
    }
    if (this->owner_pid == owner_pid) {
        this->owner_pid = 0;
        return true;
    }
    return false;
}
bool console_tab_has_access(const struct console_tab *this, const uint64_t owner_pid) {
    if (owner_pid == 0) {
        return false;
    }
    return this->owner_pid == owner_pid;
}