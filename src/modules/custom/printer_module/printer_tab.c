//
// Created by nikita on 10.12.2026.
//

#include "printer_tab.h"
#include "../graphics_module/graphics_module.h"
#include "../graphics_module/debug_font.h"
#include "../../../lib/colors.h"




static uint32_t printer_tab_current_line_index(const struct printer_tab *this) {
    return (this->first_line_index + this->lines_count) % PRINTER_TAB_MAX_LINES;
}



static uint32_t printer_tab_max_visible_lines() {
    const uint32_t screen_height = graphics_module_fb_height();
    if (screen_height > PRINTER_TAB_PADDING_Y * 2) {
        const uint32_t lines = (screen_height - PRINTER_TAB_PADDING_Y * 2) / (debug_font_height + PRINTER_TAB_LINE_SPACING);
        return (lines > 0 && lines < PRINTER_TAB_MAX_LINES) ? lines : PRINTER_TAB_MAX_LINES;
    }
    return PRINTER_TAB_MAX_LINES;
}

static uint32_t printer_tab_max_visible_line_length() {
    const uint32_t screen_width = graphics_module_fb_width();
    if (screen_width > PRINTER_TAB_PADDING_X * 2) {
        const uint32_t cols = (screen_width - PRINTER_TAB_PADDING_X * 2) / debug_font_width;
        return (cols > 0 && cols < PRINTER_TAB_MAX_LINE_LENGTH) ? cols : PRINTER_TAB_MAX_LINE_LENGTH;
    }
    return PRINTER_TAB_MAX_LINE_LENGTH;
}

void printer_tab_flush(struct printer_tab *this) {
    this->lines[printer_tab_current_line_index(this)][this->cursor_x] = '\0';

    const uint32_t visible_limit = printer_tab_max_visible_lines();
    const uint32_t total_lines = this->lines_count + 1;
    const uint32_t skip = (total_lines > visible_limit) ? (total_lines - visible_limit) : 0;

    graphics_module_clear_screen(color_black);
    uint32_t draw_y = PRINTER_TAB_PADDING_Y;

    for (uint32_t i = skip; i < total_lines; i++) {
        const uint32_t line_index = (this->first_line_index + i) % PRINTER_TAB_MAX_LINES;
        graphics_module_draw_debug_string(PRINTER_TAB_PADDING_X, draw_y, this->lines[line_index], color_white);
        draw_y += debug_font_height + PRINTER_TAB_LINE_SPACING;
    }
}







void printer_tab_clear(struct printer_tab *this) {
    this->first_line_index = 0;
    this->lines_count = 0;
    this->cursor_x = 0;
    this->lines[0][0] = '\0';
}



static void printer_tab_newline(struct printer_tab *this) {
    this->lines[printer_tab_current_line_index(this)][this->cursor_x] = '\0';
    this->cursor_x = 0;

    if (this->lines_count + 1 < PRINTER_TAB_MAX_LINES) {
        this->lines_count++;
    }
    else {
        this->first_line_index = (this->first_line_index + 1) % PRINTER_TAB_MAX_LINES;
    }

    this->lines[printer_tab_current_line_index(this)][0] = '\0';
}

void printer_tab_put_char(struct printer_tab *this, char c) {
    const uint32_t max_len = printer_tab_max_visible_line_length();

    if (c == '\n') {
        printer_tab_newline(this);
        return;
    }
    if (c == '\r') {
        this->cursor_x = 0;
        return;
    }
    if (this->cursor_x >= max_len) {
        printer_tab_newline(this);
    }

    this->lines[printer_tab_current_line_index(this)][this->cursor_x] = c;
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

