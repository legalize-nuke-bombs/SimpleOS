//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_PRINTER_MODULE_H
#define SIMPLEOS_PRINTER_MODULE_H

/*
 * Printer is used for low-level logging and must be safe to call even if it`s not ready
*/

#include "../../module.h"
#include "../../../lib/types.h"
#include "../../../lib/limits.h"


#define PRINTER_MODULE_TABS_NUM 8
#define PRINTER_MODULE_MAIN_TAB 0
#define PRINTER_MODULE_NO_TAB UINT16_MAX


extern const struct module_vtable printer_module_vtable;
extern struct printer_module printer_module;


void printer_module_set_tab(uint16_t tab);
uint16_t printer_module_get_tab();

void printer_module_clear(uint16_t tab);
void printer_module_flush(uint16_t tab);

void printer_module_put_char(uint16_t tab, char c);
void printer_module_print(uint16_t tab, const char *str);
void printer_module_println(uint16_t tab, const char *str);

#endif //SIMPLEOS_PRINTER_MODULE_H
