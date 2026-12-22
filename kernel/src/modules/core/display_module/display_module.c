//
// Created by nikita on 06.12.2026.
//

#include "display_module.h"
#include "modules/core/graphics_module/graphics_module.h"
#include "console_tab.h"
#include "modules/core/api_module/api_module.h"
#include <shared/colors.h>
#include <shared/cpu.h>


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
} display_module;


static bool display_module_valid_tab(const uint64_t tab) {
    return tab < DISPLAY_MODULE_TABS_NUM;
}


void display_module_set_tab(const uint16_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (display_module_valid_tab(tab)) {
        display_module.current_tab = tab;
        console_tab_present(&display_module.tabs[tab]);
    }
    cpu_interrupts_restore(interrupt_flags);
}
uint16_t display_module_get_tab() {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint16_t tab = display_module.current_tab;
    cpu_interrupts_restore(interrupt_flags);
    return tab;
}

void display_module_clear(const uint16_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (display_module_valid_tab(tab)) {
        console_tab_clear(&display_module.tabs[tab]);
    }
    cpu_interrupts_restore(interrupt_flags);
}

void display_module_flush(const uint16_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (display_module_valid_tab(tab) && display_module.current_tab == tab) {
        console_tab_present(&display_module.tabs[tab]);
    }
    cpu_interrupts_restore(interrupt_flags);
}

void display_module_put_char(const uint16_t tab, const char c, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (display_module_valid_tab(tab)) {
        console_tab_put_char(&display_module.tabs[tab], c, color);
    }
    cpu_interrupts_restore(interrupt_flags);
}
void display_module_print(const uint16_t tab, const uint32_t color, const char *message) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (display_module_valid_tab(tab)) {
        while (*message != '\0') {
            console_tab_put_char(&display_module.tabs[tab], *message, color);
            message++;
        }
    }
    cpu_interrupts_restore(interrupt_flags);
}
void display_module_vprintf(const uint16_t tab, const uint32_t color, const char *fmt, va_list args) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (display_module_valid_tab(tab)) {
        console_tab_vprintf(&display_module.tabs[tab], color, fmt, args);
    }
    cpu_interrupts_restore(interrupt_flags);
}
void display_module_set_bg_color(const uint16_t tab, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (display_module_valid_tab(tab)) {
        console_tab_set_bg_color(&display_module.tabs[tab], color);
    }
    cpu_interrupts_restore(interrupt_flags);
}


static bool API display_module_api_book_tab(const uint64_t pid, const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = display_module_valid_tab(tab) && console_tab_try_book(&display_module.tabs[tab], pid);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static bool API display_module_api_release_tab(const uint64_t pid, const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = display_module_valid_tab(tab) && console_tab_try_release(&display_module.tabs[tab], pid);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static bool API display_module_api_console_print(const uint64_t pid, const uint64_t tab, const char *message, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    bool result = false;
    if (display_module_valid_tab(tab) && console_tab_has_access(&display_module.tabs[tab], pid)) {
        display_module_print(tab, color, message);
        result = true;
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static bool API display_module_api_console_set_bg_color(const uint64_t pid, const uint64_t tab, const uint32_t color) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    bool result = false;
    if (display_module_valid_tab(tab) && console_tab_has_access(&display_module.tabs[tab], pid)) {
        display_module_set_bg_color(tab, color);
        result = true;
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
static bool API display_module_api_console_flush(const uint64_t pid, const uint64_t tab) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    bool result = false;
    if (display_module_valid_tab(tab) && console_tab_has_access(&display_module.tabs[tab], pid)) {
        display_module_flush(tab);
        result = true;
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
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
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    bool result = false;
    if (bb != NULL && display_module_valid_tab(tab) && display_module.current_tab == tab &&
        console_tab_has_access(&display_module.tabs[tab], pid)) {
        graphics_module_put_pixels(bb);
        result = true;
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}

static void display_module_on_create() {
    for (uint64_t i = 0; i < DISPLAY_MODULE_TABS_NUM; i++) {
        console_tab_create(&display_module.tabs[i], color_black32, i == DISPLAY_MODULE_KERNEL_TAB);
    }

    api *api = api_module_get_api();
    api->display_book_tab = display_module_api_book_tab;
    api->display_release_tab = display_module_api_release_tab;
    api->console_print = display_module_api_console_print;
    api->console_set_bg_color = display_module_api_console_set_bg_color;
    api->console_flush = display_module_api_console_flush;
    api->graphics_width = display_module_api_graphics_width;
    api->graphics_height = display_module_api_graphics_height;
    api->graphics_pitch = display_module_api_graphics_pitch;
    api->graphics_size = display_module_api_graphics_size;
    api->graphics_put_pixels = display_module_api_graphics_put_pixels;

    display_module_set_tab(DISPLAY_MODULE_USER_PRIMARY_TAB);
}
static void display_module_on_destroy() {
    api *api = api_module_get_api();
    api->display_book_tab = NULL;
    api->display_release_tab = NULL;
    api->console_print = NULL;
    api->console_set_bg_color = NULL;
    api->console_flush = NULL;
    api->graphics_width = NULL;
    api->graphics_height = NULL;
    api->graphics_pitch = NULL;
    api->graphics_size = NULL;
    api->graphics_put_pixels = NULL;

    for (int64_t i = (int64_t)DISPLAY_MODULE_TABS_NUM - 1; i >= 0; i--) {
        console_tab_destroy(&display_module.tabs[i]);
    }
}
