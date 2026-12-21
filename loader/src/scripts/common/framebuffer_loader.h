//
// Created by nikita on 20.12.2026.
//

#ifndef SIMPLEOS_FRAMEBUFFER_LOADER_H
#define SIMPLEOS_FRAMEBUFFER_LOADER_H

#include "loader/boot_info/boot_framebuffer.h"
#include "core/efi_context.h"

void framebuffer_loader_execute(const efi_context *efi_context, boot_framebuffer *framebuffer);

#endif //SIMPLEOS_FRAMEBUFFER_LOADER_H
