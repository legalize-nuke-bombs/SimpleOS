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

void graphics_module_clear_screen(const void *client, uint32_t color);
void graphics_module_present(const void *client);

uint32_t* graphics_module_get_current_buffer(const void *client);
uint32_t graphics_module_fb_width();
uint32_t graphics_module_fb_height();
uint32_t graphics_module_fb_pitch();
uint64_t graphics_module_fb_len();
uint64_t graphics_module_fb_size();

void graphics_module_setup_bb(uint32_t *bb);
void graphics_module_drop_bb(const uint32_t *bb);

void graphics_module_reserve(const void *client, enum gpriority priority, void (*on_available)(), void (*on_revoke)());
void graphics_module_release(const void *client);

#endif //SIMPLEOS_GRAPHICS_MODULE_H
