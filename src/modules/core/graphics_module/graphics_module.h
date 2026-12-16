//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_GRAPHICS_MODULE_H
#define SIMPLEOS_GRAPHICS_MODULE_H

/*
 * Graphics is used for low-level logging and must be safe to call even if it`s not ready
*/

#include "../../core_module.h"
#include "../../../lib/types.h"
#include "gpriority.h"

extern const struct core_module_vtable graphics_module_vtable;
extern struct graphics_module graphics_module;

// Direct framebuffer access is reserved for the core console and panic output.
uint32_t* graphics_module_direct_fb();
void graphics_module_put_pixels(const uint32_t *bb);

uint32_t graphics_module_fb_width();
uint32_t graphics_module_fb_height();
uint32_t graphics_module_fb_pitch();
uint64_t graphics_module_fb_len();
uint64_t graphics_module_fb_size();

void graphics_module_reserve(const void *client, enum gpriority priority, void (*on_available)(), void (*on_revoke)());
void graphics_module_release(const void *client);

#endif //SIMPLEOS_GRAPHICS_MODULE_H
