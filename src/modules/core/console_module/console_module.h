//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_CONSOLE_MODULE_H
#define SIMPLEOS_CONSOLE_MODULE_H

/*
 * Console is used for low-level logging and must be safe to call even if it`s not ready
*/

#include "../../core_module.h"
#include "../../../lib/types.h"
#include "../../../lib/string.h"


#define CONSOLE_MODULE_NO_TAB 0
#define CONSOLE_MODULE_MAIN_TAB 1
#define CONSOLE_MODULE_TABS_NUM 8


extern const struct core_module_vtable console_module_vtable;
extern struct console_module console_module;


void console_module_set_tab(uint16_t tab);
uint16_t console_module_get_tab();

void console_module_clear(uint16_t tab);
void console_module_flush(uint16_t tab);

void console_module_put_char(uint16_t tab, char c, uint32_t color);
void console_module_print(uint16_t tab, uint32_t color, const char *message);
void console_module_vprintf(uint16_t tab, uint32_t color, const char *fmt, va_list args);

#endif //SIMPLEOS_CONSOLE_MODULE_H
