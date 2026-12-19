//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_DISPLAY_MODULE_H
#define SIMPLEOS_DISPLAY_MODULE_H

/*
 * Display is used for low-level logging and must be safe to call even if it`s not ready
 */

#include "modules/core_module.h"
#include <shared/types.h>
#include <shared/string.h>


#define DISPLAY_MODULE_TABS_NUM 8
#define DISPLAY_MODULE_USER_PRIMARY_TAB 0
#define DISPLAY_MODULE_KERNEL_TAB 1


extern const struct core_module_vtable display_module_vtable;
extern struct display_module display_module;


void display_module_set_tab(uint16_t tab);
uint16_t display_module_get_tab();

void display_module_clear(uint16_t tab);
void display_module_flush(uint16_t tab);

void display_module_put_char(uint16_t tab, char c, uint32_t color);
void display_module_print(uint16_t tab, uint32_t color, const char *message);
void display_module_vprintf(uint16_t tab, uint32_t color, const char *fmt, va_list args);
void display_module_set_bg_color(uint16_t tab, uint32_t color);

#endif //SIMPLEOS_DISPLAY_MODULE_H
