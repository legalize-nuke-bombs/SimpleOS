#pragma once

#include <loader/boot_runtime.h>
#include "core/efi_context.h"

bool runtime_loader_execute(const efi_context *efi_context, boot_runtime *runtime);
