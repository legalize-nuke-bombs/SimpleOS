//
// Created by nikita on 20.12.2026.
//

#pragma once

#include "../../boot_info/boot_framebuffer.h"
#include "core/efi_context.h"

void framebuffer_loader_execute(const efi_context *efi_context, boot_framebuffer *framebuffer);
