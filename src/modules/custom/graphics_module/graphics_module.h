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

#endif //SIMPLEOS_GRAPHICS_MODULE_H
