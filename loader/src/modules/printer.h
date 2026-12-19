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
void printer_print(char16_t *string);

#endif //SIMPLEOS_PRINTER_H
