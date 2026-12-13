//
// Created by nikita on 06.12.2026.
//

#include "console_module.h"
#include "../graphics_module/graphics_module.h"
#include "console_tab.h"




const struct module_vtable console_module_vtable = {
    .name = "console",
    MODULE_DEPS(&graphics_module)
};

struct console_module {
    struct module base;
    struct console_tab tabs[CONSOLE_MODULE_TABS_NUM];
    uint16_t current_tab;
    uint32_t bg_color;
} console_module;



void console_module_set_tab(const uint16_t tab) {
    if (tab >= CONSOLE_MODULE_TABS_NUM) {
        return;
    }
    console_module.current_tab = tab;
    console_tab_present(&console_module.tabs[tab], console_module.bg_color);
}
uint16_t console_module_get_tab() {
    return console_module.current_tab;
}

void console_module_clear(const uint16_t tab) {
    if (tab >= CONSOLE_MODULE_TABS_NUM) {
        return;
    }
    console_tab_clear(&console_module.tabs[tab]);
}

void console_module_flush(const uint16_t tab) {
    if (tab >= CONSOLE_MODULE_TABS_NUM || console_module.current_tab != tab) {
        return;
    }
    console_tab_present(&console_module.tabs[tab], console_module.bg_color);
}

void console_module_put_char(const uint16_t tab, const char c, const uint8_t color) {
    if (tab >= CONSOLE_MODULE_TABS_NUM) {
        return;
    }
    console_tab_put_char(&console_module.tabs[tab], c, color);
}
void console_module_vprintf(const uint16_t tab, const uint8_t color, const char *fmt, const va_list args) {
    if (tab >= CONSOLE_MODULE_TABS_NUM) {
        return;
    }
    console_tab_vprintf(&console_module.tabs[tab], color, fmt, args);
}