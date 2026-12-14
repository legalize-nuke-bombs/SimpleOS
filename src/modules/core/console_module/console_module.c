//
// Created by nikita on 06.12.2026.
//

#include "console_module.h"
#include "../graphics_module/graphics_module.h"
#include "console_tab.h"



const struct core_module_vtable console_module_vtable = {
    .base.name = "console",
    MODULE_DEPS(&graphics_module)
};

struct console_module {
    struct core_module base;
    struct console_tab tabs[CONSOLE_MODULE_TABS_NUM];
    uint16_t current_tab;
    uint32_t bg_color;
    bool graphics_available;
} console_module;


static void console_module_on_graphics_available() {
    console_module.graphics_available = true;
    console_module_flush(console_module.current_tab);
}
static void console_module_on_graphics_revoke() {
    console_module.graphics_available = false;
}


static bool console_module_virtual_tab(const uint16_t tab) {
    return tab < CONSOLE_MODULE_TABS_NUM;
}
static bool console_module_real_tab(const uint16_t tab) {
    return (tab != CONSOLE_MODULE_NO_TAB && tab < CONSOLE_MODULE_TABS_NUM);
}



void console_module_set_tab(const uint16_t tab) {
    if (!console_module_virtual_tab(tab)) {
        return;
    }
    console_module.current_tab = tab;
    if (console_module.current_tab == CONSOLE_MODULE_NO_TAB) {
        graphics_module_release(&console_module);
    }
    else {
        graphics_module_reserve(&console_module, gpriority_console, console_module_on_graphics_available, console_module_on_graphics_revoke);
    }
    console_module_flush(console_module.current_tab);
}
uint16_t console_module_get_tab() {
    return console_module.current_tab;
}

void console_module_clear(const uint16_t tab) {
    if (!console_module_real_tab(tab)) {
        return;
    }
    console_tab_clear(&console_module.tabs[tab]);
}

void console_module_flush(const uint16_t tab) {
    if (!console_module_real_tab(tab) || console_module.current_tab != tab || !console_module.graphics_available) {
        return;
    }
    console_tab_present(&console_module.tabs[tab], &console_module, console_module.bg_color);
}

void console_module_put_char(const uint16_t tab, const char c, const uint8_t color) {
    if (!console_module_real_tab(tab)) {
        return;
    }
    console_tab_put_char(&console_module.tabs[tab], c, color);
}
void console_module_vprintf(const uint16_t tab, const uint8_t color, const char *fmt, const va_list args) {
    if (!console_module_real_tab(tab)) {
        return;
    }
    console_tab_vprintf(&console_module.tabs[tab], color, fmt, args);
}