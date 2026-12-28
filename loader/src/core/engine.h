//
// Created by nikita on 20.12.2026.
//

#pragma once

#include "efi_context.h"

void engine_create(const efi_context *efi_context);

_Noreturn void engine_start();
