//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_PRINTER_H
#define SIMPLEOS_PRINTER_H

#include "core/efi_context.h"
#include <shared/types.h>

void printer_create(const efi_context *efi_context);
void printer_destroy();

void printer_clear();
bool printer_get_size(uint64_t *columns, uint64_t *rows);
void printer_set_cursor_position(uint64_t column, uint64_t row);
void printer_set_cursor_visible(bool visible);

void printer_flush();

void printer_put_char(char c);
void printer_put_charw(char16_t c);

void printer_print(const char *str);
void printer_println(const char *str);

void printer_printw(const char16_t *str);
void printer_printwln(const char16_t *str);

#endif //SIMPLEOS_PRINTER_H
