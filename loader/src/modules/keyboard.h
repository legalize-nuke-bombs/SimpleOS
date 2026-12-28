//
// Created by nikita on 20.12.2026.
//

#pragma once

#include "core/efi_context.h"
#include <shared/types.h>

void keyboard_create(const efi_context *efi_context);
void keyboard_destroy();

EFI_STATUS keyboard_wait_for_key(EFI_INPUT_KEY *out);
EFI_STATUS keyboard_wait_for_key_timeout(uint64_t ms, EFI_INPUT_KEY *out);
