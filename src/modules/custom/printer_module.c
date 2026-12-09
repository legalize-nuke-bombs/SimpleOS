//
// Created by nikita on 06.12.2026.
//

#include "printer_module.h"
#include "graphics_module/graphics_module.h"
#include "../../lib/colors.h"
#include "../../lib/string.h"
#include "graphics_module/debug_font.h"

/*
 * Printer is used for low-level logging and must be safe to call even if it`s not ready
*/

#define PRINTER_MODULE_MAX_LINE_NUM 256
#define PRINTER_MODULE_MAX_LINE_LENGTH (256 - 1) // For null terminator

static void printer_module_on_create();
static void printer_module_on_destroy();
const struct module_vtable printer_module_vtable = {
    .name = "printer",
    .on_create = printer_module_on_create,
    .on_destroy = printer_module_on_destroy
};

struct printer_module {
    // TODO Maybe round buffer is slightly better here
    struct module base;
    char buffer[PRINTER_MODULE_MAX_LINE_NUM][PRINTER_MODULE_MAX_LINE_LENGTH + 1];
    uint16_t current_y;
    uint16_t current_x;
} printer_module;


static void printer_module_on_create() {

}
static void printer_module_on_destroy() {

}


void printer_module_clear() {
    printer_module.current_y = 0;
    printer_module.current_x = 0;
    for (uint32_t i = 0; i < PRINTER_MODULE_MAX_LINE_NUM; i++) {
        printer_module.buffer[i][0] = '\0';
    }
}
void printer_module_flush() {
    printer_module.buffer[printer_module.current_y][printer_module.current_x] = '\0';
    uint32_t py = 10;
    graphics_module_clear_screen(color_black);
    for (uint32_t y = 0; y <= printer_module.current_y; y++) {
        graphics_module_draw_debug_string(10, py, printer_module.buffer[y], color_white);
        py += (debug_font_height + 3);
    }
}


void printer_module_put_char(const char c) {
    if (c == '\n') {
        printer_module.buffer[printer_module.current_y][printer_module.current_x] = '\0';
        printer_module.current_y++;
        printer_module.current_x = 0;
        while (printer_module.current_y >= PRINTER_MODULE_MAX_LINE_NUM) {
            for (uint32_t i = 1; i < PRINTER_MODULE_MAX_LINE_NUM; i++) {
                snprintf(printer_module.buffer[i - 1], sizeof(printer_module.buffer[i - 1]), "%s", printer_module.buffer[i]);
            }
            printer_module.current_y--;
        }
        return;
    }
    if (printer_module.current_x >= PRINTER_MODULE_MAX_LINE_LENGTH) {
        return;
    }
    printer_module.buffer[printer_module.current_y][printer_module.current_x] = c;
    printer_module.current_x++;
}
void printer_module_print(const char *str) {
    while (true) {
        const char ch = *str;
        if (ch == '\0') {
            break;
        }
        printer_module_put_char(ch);
        str++;
    }
}
void printer_module_println(const char *str) {
    printer_module_print(str);
    printer_module_put_char('\n');
}