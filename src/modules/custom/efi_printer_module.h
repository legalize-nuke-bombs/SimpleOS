//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_EFI_PRINTER_MODULE_H
#define SIMPLEOS_EFI_PRINTER_MODULE_H

#include "../module.h"
#include "../../lib/types.h"

extern const struct module_vtable efi_printer_module_vtable;
extern struct efi_printer_module efi_printer_module;

void efi_printer_module_clear();
void efi_printer_module_flush();

void efi_printer_module_put_char(char c);
void efi_printer_module_put_char16(char16_t c);

void efi_printer_module_print(const char *str);
void efi_printer_module_print16(const char16_t *str);

void efi_printer_module_println(const char *str);
void efi_printer_module_println16(const char16_t *str);

#endif //SIMPLEOS_EFI_PRINTER_MODULE_H
