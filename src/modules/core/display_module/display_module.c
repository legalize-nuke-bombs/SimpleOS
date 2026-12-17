//
// Created by nikita on 06.12.2026.
//

#include "display_module.h"
#include "../graphics_module/graphics_module.h"
#include "console_tab.h"
#include "lib/cpu.h"
#include "modules/core/api_module/api_module.h"


static void display_module_on_create();
static void display_module_on_destroy();
const struct core_module_vtable display_module_vtable = {
    .base.name = "display",
    .base.on_create = display_module_on_create,
    .base.on_destroy = display_module_on_destroy,
    MODULE_DEPS(&graphics_module, &api_module)
};

struct display_module {
    struct core_module base;
    struct console_tab tabs[DISPLAY_MODULE_TABS_NUM];
    uint16_t current_tab;
    uint32_t bg_color;
} display_module;


static bool display_module_valid_tab(const uint64_t tab) {
    return tab < DISPLAY_MODULE_TABS_NUM;
}


void display_module_set_tab(const uint16_t tab) {
    if (!display_module_valid_tab(tab)) {
        return;
    }
    display_module.current_tab = tab;
    display_module_flush(display_module.current_tab);
}
uint16_t display_module_get_tab() {
    return display_module.current_tab;
}

void display_module_clear(const uint16_t tab) {
    if (!display_module_valid_tab(tab)) {
        return;
    }
    console_tab_clear(&display_module.tabs[tab]);
}

void display_module_flush(const uint16_t tab) {
    if (!display_module_valid_tab(tab) || display_module.current_tab != tab) {
        return;
    }
    console_tab_present(&display_module.tabs[tab], display_module.bg_color);
}

void display_module_put_char(const uint16_t tab, const char c, const uint32_t color) {
    if (!display_module_valid_tab(tab)) {
        return;
    }
    console_tab_put_char(&display_module.tabs[tab], c, color);
}
void display_module_print(const uint16_t tab, const uint32_t color, const char *message) {
    if (!display_module_valid_tab(tab)) {
        return;
    }
    while (*message != '\0') {
        display_module_put_char(tab, *message, color);
        message++;
    }
}
void display_module_vprintf(const uint16_t tab, const uint32_t color, const char *fmt, const va_list args) {
    if (!display_module_valid_tab(tab)) {
        return;
    }
    console_tab_vprintf(&display_module.tabs[tab], color, fmt, args);
}


// TODO Current race fix is bad and temporary
static bool API display_module_api_book_tab(const uint64_t pid, const uint64_t tab) {
    cpu_cli();
    if (!display_module_valid_tab(tab)) {
        cpu_sti();
        return false;
    }
    const bool result = console_tab_try_book(&display_module.tabs[tab], pid);
    cpu_sti();
    return result;
}
static bool API display_module_api_release_tab(const uint64_t pid, const uint64_t tab) {
    cpu_cli();
    if (!display_module_valid_tab(tab)) {
        cpu_sti();
        return false;
    }
    const bool result = console_tab_try_release(&display_module.tabs[tab], pid);
    cpu_sti();
    return result;
}
static bool API display_module_api_console_print(const uint64_t pid, const uint64_t tab, const char *message, const uint32_t color) {
    cpu_cli();
    if (!display_module_valid_tab(tab) || !console_tab_has_access(&display_module.tabs[tab], pid)) {
        cpu_sti();
        return false;
    }
    display_module_print(tab, color, message);
    cpu_sti();
    return true;
}
static bool API display_module_api_console_flush(const uint64_t pid, const uint64_t tab) {
    cpu_cli();
    if (!display_module_valid_tab(tab) || !console_tab_has_access(&display_module.tabs[tab], pid)) {
        cpu_sti();
        return false;
    }
    display_module_flush(tab);
    cpu_sti();
    return true;
}

static uint32_t API display_module_api_graphics_width() {
    return graphics_module_fb_width();
}
static uint32_t API display_module_api_graphics_height() {
    return graphics_module_fb_height();
}
static uint32_t API display_module_api_graphics_pitch() {
    return graphics_module_fb_pitch();
}
static uint64_t API display_module_api_graphics_size() {
    return graphics_module_fb_size();
}
static bool API display_module_api_graphics_put_pixels(const uint64_t pid, const uint64_t tab, const uint32_t *bb) {
    cpu_cli();
    if (bb == NULL || !display_module_valid_tab(tab) || display_module.current_tab != tab ||
        !console_tab_has_access(&display_module.tabs[tab], pid)) {
        cpu_sti();
        return false;
    }
    graphics_module_put_pixels(bb);
    cpu_sti();
    return true;
}

static void display_module_on_create() {
    api *api = api_module_get_api();
    api->display_book_tab = display_module_api_book_tab;
    api->display_release_tab = display_module_api_release_tab;
    api->console_print = display_module_api_console_print;
    api->console_flush = display_module_api_console_flush;
    api->graphics_width = display_module_api_graphics_width;
    api->graphics_height = display_module_api_graphics_height;
    api->graphics_pitch = display_module_api_graphics_pitch;
    api->graphics_size = display_module_api_graphics_size;
    api->graphics_put_pixels = display_module_api_graphics_put_pixels;

    display_module_set_tab(0);
}
static void display_module_on_destroy() {
    api *api = api_module_get_api();
    api->display_book_tab = NULL;
    api->display_release_tab = NULL;
    api->console_print = NULL;
    api->console_flush = NULL;
    api->graphics_width = NULL;
    api->graphics_height = NULL;
    api->graphics_pitch = NULL;
    api->graphics_size = NULL;
    api->graphics_put_pixels = NULL;
}
