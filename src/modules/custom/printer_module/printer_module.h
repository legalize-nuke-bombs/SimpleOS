//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_PRINTER_MODULE_H
#define SIMPLEOS_PRINTER_MODULE_H

/*
 * Printer is used for low-level logging and must be safe to call even if it`s not ready
*/

#include "../../module.h"

extern const struct module_vtable printer_module_vtable;
extern struct printer_module printer_module;

void printer_module_clear();
void printer_module_flush();

void printer_module_put_char(char c);
void printer_module_print(const char *str);
void printer_module_println(const char *str);

#endif //SIMPLEOS_PRINTER_MODULE_H
