//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_KEYBOARD_H
#define SIMPLEOS_KEYBOARD_H

#include "core/efi_context.h"
#include <shared/types.h>

void keyboard_create(const efi_context *efi_context);
void keyboard_destroy();

bool keyboard_wait_for_key(uint64_t ms, EFI_INPUT_KEY *out);

#endif //SIMPLEOS_KEYBOARD_H
