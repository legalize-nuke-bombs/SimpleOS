#pragma once

#include <loader/boot_info.h>
#include "core/efi_context.h"
#include <shared/elf/elf.h>

bool boot_attempt_execute(const efi_context *efi_context, boot_info *info, struct elf_image *kernel_image);
