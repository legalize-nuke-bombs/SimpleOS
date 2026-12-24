//
// Created by nikita on 20.12.2026.
//

#pragma once

#include "core/efi_context.h"

void power_create(const efi_context *efi_context);
void power_destroy();

bool power_off();
bool power_reboot();
