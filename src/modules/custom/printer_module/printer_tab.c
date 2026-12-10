//
// Created by nikita on 10.12.2026.
//

#include "printer_tab.h"
#include "../graphics_module/graphics_module.h"
#include "../graphics_module/debug_font.h"
#include "../../../lib/colors.h"


static uint32_t printer_tab_max_visible_lines() {
    const uint32_t screen_height = graphics_module_fb_height();
    if (screen_height <= PRINTER_TAB_PADDING_Y * 2) {
        return 1;
    }

    const uint32_t lines = (screen_height - PRINTER_TAB_PADDING_Y * 2) / (debug_font_height + PRINTER_TAB_LINE_SPACING);
    return lines > 0 ? lines : 1;
}

static uint32_t printer_tab_max_visible_line_length() {
    const uint32_t screen_width = graphics_module_fb_width();
    if (screen_width <= PRINTER_TAB_PADDING_X * 2) {
        return 1;
    }

    const uint32_t cols = (screen_width - PRINTER_TAB_PADDING_X * 2) / debug_font_width;
    return cols > 0 ? cols : 1;
}

static void printer_tab_make_space(struct printer_tab *this) {
    if (this->length < PRINTER_TAB_BUFFER_SIZE) {
        return;
    }

    uint32_t drop = PRINTER_TAB_BUFFER_SIZE / 4;
    while (drop < this->line_start && this->buffer[drop - 1] != '\n') {
        drop++;
    }
    if (drop > this->line_start) {
        drop = this->line_start;
    }
    if (drop == 0) {
        this->length = 0;
        this->cursor_x = 0;
        return;
    }

    this->length -= drop;
    for (uint32_t i = 0; i < this->length; i++) {
        this->buffer[i] = this->buffer[i + drop];
    }
    this->line_start -= drop;
}

static void printer_tab_append_char(struct printer_tab *this, const char c) {
    printer_tab_make_space(this);
    this->buffer[this->length++] = c;
}

static void printer_tab_newline(struct printer_tab *this) {
    printer_tab_append_char(this, '\n');
    this->line_start = this->length;
    this->cursor_x = 0;
}

void printer_tab_flush(struct printer_tab *this) {
    const uint32_t visible_limit = printer_tab_max_visible_lines();
    uint32_t first_visible = 0;
    uint32_t lines_found = 0;

    for (uint32_t i = this->length; i > 0; i--) {
        if (this->buffer[i - 1] == '\n') {
            lines_found++;
            if (lines_found == visible_limit) {
                first_visible = i;
                break;
            }
        }
    }

    graphics_module_clear_screen(color_black);
    uint32_t draw_y = PRINTER_TAB_PADDING_Y;
    uint32_t line_start = first_visible;

    for (uint32_t i = first_visible; i <= this->length; i++) {
        if (i != this->length && this->buffer[i] != '\n') {
            continue;
        }

        uint32_t draw_x = PRINTER_TAB_PADDING_X;
        for (uint32_t j = line_start; j < i; j++) {
            graphics_module_draw_debug_char(draw_x, draw_y, this->buffer[j], color_white);
            draw_x += debug_font_width + 1;
        }

        draw_y += debug_font_height + PRINTER_TAB_LINE_SPACING;
        line_start = i + 1;
    }
}

void printer_tab_clear(struct printer_tab *this) {
    this->length = 0;
    this->line_start = 0;
    this->cursor_x = 0;
}

void printer_tab_put_char(struct printer_tab *this, const char c) {
    const uint32_t max_len = printer_tab_max_visible_line_length();

    if (c == '\n') {
        printer_tab_newline(this);
        return;
    }
    if (c == '\r') {
        this->length = this->line_start;
        this->cursor_x = 0;
        return;
    }
    if (this->cursor_x >= max_len) {
        printer_tab_newline(this);
    }

    printer_tab_append_char(this, c);
    this->cursor_x++;
}

void printer_tab_print(struct printer_tab *this, const char *str) {
    if (str == NULL) return;
    while (*str) {
        printer_tab_put_char(this, *str);
        str++;
    }
}

void printer_tab_println(struct printer_tab *this, const char *str) {
    if (str == NULL) return;
    printer_tab_print(this, str);
    printer_tab_put_char(this, '\n');
}
