//
// Created by nikita on 06.12.2026.
//

#include "display_module.h"
#include "modules/core/graphics_module/graphics_module.h"
#include "console_tab.h"
#include <shared/colors.h>
#include <shared/cpu.h>


static void display_module_on_create();
static void display_module_on_destroy();
const struct core_module_vtable display_module_vtable = {
    .base.name = "display",
    .base.on_create = display_module_on_create,
    .base.on_destroy = display_module_on_destroy,
    MODULE_DEPS(&graphics_module)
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


bool display_module_put_pixels(const uint16_t tab, const uint32_t *bb) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = bb != NULL && display_module_valid_tab(tab) && display_module.current_tab == tab;
    if (result) {
        graphics_module_put_pixels(bb);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static void display_module_on_create() {
    for (uint64_t i = 0; i < DISPLAY_MODULE_TABS_NUM; i++) {
        console_tab_create(&display_module.tabs[i], color_black32);
    }
    display_module_set_tab(DISPLAY_MODULE_USER_PRIMARY_TAB);
}
static void display_module_on_destroy() {
    for (int64_t i = (int64_t)DISPLAY_MODULE_TABS_NUM - 1; i >= 0; i--) {
        console_tab_destroy(&display_module.tabs[i]);
    }
}
