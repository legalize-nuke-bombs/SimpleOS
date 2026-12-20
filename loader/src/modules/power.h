//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_POWER_H
#define SIMPLEOS_POWER_H

#include "core/efi_context.h"

void power_create(const efi_context *efi_context);
void power_destroy();

bool power_off();
bool power_reboot();

#endif //SIMPLEOS_POWER_H
