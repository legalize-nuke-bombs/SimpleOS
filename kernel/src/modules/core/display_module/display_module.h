//
// Created by nikita on 06.12.2026.
//

#pragma once

/*
 * Display is used for low-level logging and must be safe to call even if it`s not ready
 */

#include "modules/core_module.h"
#include <shared/types.h>
#include <shared/string.h>
#include "display_module_settings.h"


extern const struct core_module_vtable display_module_vtable;
extern struct display_module display_module;


void display_module_set_tab(uint16_t tab);
// Terminal-only switch without task notifications; normal task execution is unsafe afterwards.
void display_module_set_tab_emergency(uint16_t tab);
uint16_t display_module_get_tab();
struct display_on_tab_switched_callback_args {
    uint64_t old_tab;
    uint64_t new_tab;
};
bool display_module_on_tab_switched_subscribe(void *listener, void (*f)(void *listener, void *context));
bool display_module_on_tab_switched_unsubscribe(void *listener);

void display_module_clear(uint16_t tab);
void display_module_flush(uint16_t tab);

void display_module_put_char(uint16_t tab, char c, uint32_t color);
void display_module_print(uint16_t tab, uint32_t color, const char *message);
void display_module_write(uint16_t tab, uint32_t color, const char *data, uint64_t size);
void display_module_vprintf(uint16_t tab, uint32_t color, const char *fmt, va_list args);
void display_module_set_bg_color(uint16_t tab, uint32_t color);
bool display_module_put_pixels(uint16_t tab, const uint32_t *bb);
