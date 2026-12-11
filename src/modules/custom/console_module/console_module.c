//
// Created by nikita on 06.12.2026.
//

#include "console_module.h"
#include "../graphics_module/graphics_module.h"
#include "console_tab.h"




static void console_module_on_create();
static void console_module_on_destroy();

const struct module_vtable console_module_vtable = {
    .name = "console",
    .on_create = console_module_on_create,
    .on_destroy = console_module_on_destroy
};

struct console_module {
    struct module base;
    struct console_tab tabs[CONSOLE_MODULE_TABS_NUM];
    uint16_t current_tab;
    uint32_t bg_color;
} console_module;


static void console_module_on_create() {

}
static void console_module_on_destroy() {

}


void console_module_set_tab(const uint16_t tab) {
    if (console_module.current_tab == tab) {
        return;
    }
    console_module.current_tab = tab;
    if (console_module.current_tab >= CONSOLE_MODULE_TABS_NUM) {
        return;
    }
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
void console_module_print(const uint16_t tab, const char *str, const uint8_t color) {
    if (tab >= CONSOLE_MODULE_TABS_NUM) {
        return;
    }
    console_tab_print(&console_module.tabs[tab], str, color);
}
void console_module_println(const uint16_t tab, const char *str, const uint8_t color) {
    if (tab >= CONSOLE_MODULE_TABS_NUM) {
        return;
    }
    console_tab_println(&console_module.tabs[tab], str, color);
}


