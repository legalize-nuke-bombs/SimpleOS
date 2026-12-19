//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_ENGINE_H
#define SIMPLEOS_ENGINE_H

#include "efi_context.h"

void engine_create(const efi_context *efi_context);

void engine_start();

#endif //SIMPLEOS_ENGINE_H
