//
// Created by nikita on 06.12.2026.
//

#include "display_module.h"
#include "modules/core/graphics_module/graphics_module.h"
#include "console_tab.h"
#include <shared/colors.h>
#include <shared/cpu.h>
#include <shared/saction.h>
#include <shared/string.h>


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
    struct saction on_tab_switched;
} display_module;


static void display_module_on_create() {
    for (uint64_t i = 0; i < DISPLAY_MODULE_TABS_NUM; i++) {
        console_tab_create(&display_module.tabs[i], color_black32);
    }
    saction_create(&display_module.on_tab_switched);
    display_module_set_tab(DISPLAY_MODULE_USER_PRIMARY_TAB);
}
static void display_module_on_destroy() {
    saction_destroy(&display_module.on_tab_switched);
    for (int64_t i = (int64_t)DISPLAY_MODULE_TABS_NUM - 1; i >= 0; i--) {
        console_tab_destroy(&display_module.tabs[i]);
    }
}

static void display_module_set_tab_internal(uint16_t tab, bool emergency);
static bool display_module_valid_tab(uint16_t tab);


void display_module_set_tab(const uint16_t tab) {
    display_module_set_tab_internal(tab, false);
}
void display_module_set_tab_emergency(const uint16_t tab) {
    display_module_set_tab_internal(tab, true);
}
uint16_t display_module_get_tab() {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const uint16_t tab = display_module.current_tab;
    cpu_interrupts_restore(interrupt_flags);
    return tab;
}
bool display_module_on_tab_switched_subscribe(void *listener, void (*f)(void *listener, void *context)) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = saction_try_subscribe(&display_module.on_tab_switched, listener, f);
    cpu_interrupts_restore(interrupt_flags);
    return result;
}
bool display_module_on_tab_switched_unsubscribe(void *listener) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    const bool result = saction_unsubscribe(&display_module.on_tab_switched, listener);
    cpu_interrupts_restore(interrupt_flags);
    return result;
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
    if (message) {
        display_module_write(tab, color, message, strlen(message));
    }
}
void display_module_write(const uint16_t tab, const uint32_t color, const char *data, const uint64_t size) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (display_module_valid_tab(tab) && (data || size == 0)) {
        for (uint64_t i = 0; i < size; i++) {
            console_tab_put_char(&display_module.tabs[tab], data[i], color);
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


bool display_module_put_pixels(const uint16_t tab, const uint32_t *pixels) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    bool result = pixels && display_module_valid_tab(tab) && display_module.current_tab == tab;
    if (result) {
        result = graphics_module_put_pixels(pixels);
    }
    cpu_interrupts_restore(interrupt_flags);
    return result;
}


static void display_module_set_tab_internal(const uint16_t tab, const bool emergency) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    if (!display_module_valid_tab(tab) || display_module.current_tab == tab) {
        goto done;
    }
    struct display_on_tab_switched_callback_args args = {
        .old_tab = display_module.current_tab,
        .new_tab = tab
    };
    display_module.current_tab = tab;
    console_tab_present(&display_module.tabs[tab]);
    if (!emergency) {
        saction_invoke(&display_module.on_tab_switched, &args);
    }
done:
    cpu_interrupts_restore(interrupt_flags);
}
static bool display_module_valid_tab(const uint16_t tab) {
    return tab < DISPLAY_MODULE_TABS_NUM;
}