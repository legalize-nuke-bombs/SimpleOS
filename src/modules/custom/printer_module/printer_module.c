//
// Created by nikita on 06.12.2026.
//

#include "printer_module.h"
#include "../graphics_module/graphics_module.h"
#include "../graphics_module/debug_font.h"
#include "../../../lib/colors.h"

#define PRINTER_MODULE_MAX_LINES 128
#define PRINTER_MODULE_MAX_LINE_LENGTH (512 - 1) // For null terminator
#define PRINTER_MODULE_PADDING_X 10
#define PRINTER_MODULE_PADDING_Y 10
#define PRINTER_MODULE_LINE_SPACING 3

static void printer_module_on_create();
static void printer_module_on_destroy();

const struct module_vtable printer_module_vtable = {
    .name = "printer",
    .on_create = printer_module_on_create,
    .on_destroy = printer_module_on_destroy
};

struct printer_module {
    struct module base;
    char lines[PRINTER_MODULE_MAX_LINES][PRINTER_MODULE_MAX_LINE_LENGTH + 1];
    uint32_t first_line_index;
    uint32_t lines_count;
    uint32_t cursor_x;
    uint32_t max_visible_lines;
    uint32_t max_line_length;
} printer_module;

static uint32_t printer_module_current_line_index() {
    return (printer_module.first_line_index + printer_module.lines_count) % PRINTER_MODULE_MAX_LINES;
}

static void printer_module_on_create() {
    const uint32_t screen_width = graphics_module_fb_width();
    const uint32_t screen_height = graphics_module_fb_height();

    if (screen_height > PRINTER_MODULE_PADDING_Y * 2) {
        const uint32_t lines = (screen_height - PRINTER_MODULE_PADDING_Y * 2) / (debug_font_height + PRINTER_MODULE_LINE_SPACING);
        printer_module.max_visible_lines = (lines > 0 && lines < PRINTER_MODULE_MAX_LINES) ? lines : PRINTER_MODULE_MAX_LINES;
    }

    if (screen_width > PRINTER_MODULE_PADDING_X * 2) {
        const uint32_t cols = (screen_width - PRINTER_MODULE_PADDING_X * 2) / debug_font_width;
        printer_module.max_line_length = (cols > 0 && cols < PRINTER_MODULE_MAX_LINE_LENGTH) ? cols : PRINTER_MODULE_MAX_LINE_LENGTH;
    }
}

static void printer_module_on_destroy() {

}

static void printer_module_newline() {
    printer_module.lines[printer_module_current_line_index()][printer_module.cursor_x] = '\0';
    printer_module.cursor_x = 0;

    if (printer_module.lines_count + 1 < PRINTER_MODULE_MAX_LINES) {
        printer_module.lines_count++;
    }
    else {
        printer_module.first_line_index = (printer_module.first_line_index + 1) % PRINTER_MODULE_MAX_LINES;
    }

    printer_module.lines[printer_module_current_line_index()][0] = '\0';
}

void printer_module_clear() {
    printer_module.first_line_index = 0;
    printer_module.lines_count = 0;
    printer_module.cursor_x = 0;
    printer_module.lines[0][0] = '\0';
}

void printer_module_flush() {
    printer_module.lines[printer_module_current_line_index()][printer_module.cursor_x] = '\0';

    const uint32_t visible_limit = printer_module.max_visible_lines ? printer_module.max_visible_lines : PRINTER_MODULE_MAX_LINES;
    const uint32_t total_lines = printer_module.lines_count + 1;
    const uint32_t skip = (total_lines > visible_limit) ? (total_lines - visible_limit) : 0;

    graphics_module_clear_screen(color_black);
    uint32_t draw_y = PRINTER_MODULE_PADDING_Y;

    for (uint32_t i = skip; i < total_lines; i++) {
        const uint32_t line_index = (printer_module.first_line_index + i) % PRINTER_MODULE_MAX_LINES;
        graphics_module_draw_debug_string(PRINTER_MODULE_PADDING_X, draw_y, printer_module.lines[line_index], color_white);
        draw_y += debug_font_height + PRINTER_MODULE_LINE_SPACING;
    }
}

void printer_module_put_char(const char c) {
    const uint32_t max_len = printer_module.max_line_length ? printer_module.max_line_length : PRINTER_MODULE_MAX_LINE_LENGTH;

    if (c == '\n') {
        printer_module_newline();
        return;
    }
    if (c == '\r') {
        printer_module.cursor_x = 0;
        return;
    }
    if (printer_module.cursor_x >= max_len) {
        printer_module_newline();
    }

    printer_module.lines[printer_module_current_line_index()][printer_module.cursor_x++] = c;
}

void printer_module_print(const char *str) {
    if (str == NULL) return;
    while (*str) {
        printer_module_put_char(*str++);
    }
}

void printer_module_println(const char *str) {
    if (str == NULL) return;
    printer_module_print(str);
    printer_module_newline();
}
