//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_GRAPHICS_MODULE_H
#define SIMPLEOS_GRAPHICS_MODULE_H

#include "../../module.h"
#include "../../../lib/types.h"

extern const struct module_vtable graphics_module_vtable;
extern struct graphics_module graphics_module;

void graphics_module_clear_screen(uint32_t color);

void graphics_module_draw_debug_char8(uint32_t x, uint32_t y, char c, uint32_t color);
void graphics_module_draw_debug_string(uint32_t x, uint32_t y, const char *s, uint32_t color);

#endif //SIMPLEOS_GRAPHICS_MODULE_H
