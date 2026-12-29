//
// Created by nikita on 08.12.2026.
//

#pragma once

/*
 * Graphics is used for low-level logging and must be safe to call even if it`s not ready
 */

#include "modules/core_module.h"
#include <shared/types.h>

extern const struct core_module_vtable graphics_module_vtable;
extern struct graphics_module graphics_module;

// Direct framebuffer access is reserved for display text output and panic.
uint32_t* graphics_module_direct_fb();
bool graphics_module_put_pixels(const uint32_t *pixels);

uint32_t graphics_module_fb_width();
uint32_t graphics_module_fb_height();
uint32_t graphics_module_fb_pitch();
uint64_t graphics_module_fb_len();
uint64_t graphics_module_fb_size();
