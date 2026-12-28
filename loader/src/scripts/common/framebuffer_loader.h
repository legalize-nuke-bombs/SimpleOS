//
// Created by nikita on 20.12.2026.
//

#pragma once

#include <loader/boot_framebuffer.h>
#include "core/efi_context.h"

bool framebuffer_loader_execute(const efi_context *efi_context, boot_framebuffer *framebuffer);
