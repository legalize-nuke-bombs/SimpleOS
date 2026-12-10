//
// Created by nikita on 06.12.2026.
//

#include "printer_module.h"
#include "../graphics_module/graphics_module.h"
#include "printer_tab.h"




static void printer_module_on_create();
static void printer_module_on_destroy();

const struct module_vtable printer_module_vtable = {
    .name = "printer",
    .on_create = printer_module_on_create,
    .on_destroy = printer_module_on_destroy
};

struct printer_module {
    struct module base;
    struct printer_tab tabs[PRINTER_MODULE_TABS_NUM];
    uint16_t current_tab;
} printer_module;


static void printer_module_on_create() {

}
static void printer_module_on_destroy() {

}


void printer_module_set_tab(const uint16_t tab) {
    if (printer_module.current_tab == tab) {
        return;
    }
    printer_module.current_tab = tab;
    if (printer_module.current_tab >= PRINTER_MODULE_TABS_NUM) {
        return;
    }
    printer_tab_flush(&printer_module.tabs[tab]);
}
uint16_t printer_module_get_tab() {
    return printer_module.current_tab;
}

void printer_module_clear(const uint16_t tab) {
    if (tab >= PRINTER_MODULE_TABS_NUM) {
        return;
    }
    printer_tab_clear(&printer_module.tabs[tab]);
}

void printer_module_flush(const uint16_t tab) {
    if (tab >= PRINTER_MODULE_TABS_NUM || printer_module.current_tab != tab) {
        return;
    }
    printer_tab_flush(&printer_module.tabs[tab]);
}

void printer_module_put_char(const uint16_t tab, const char c) {
    if (tab >= PRINTER_MODULE_TABS_NUM) {
        return;
    }
    printer_tab_put_char(&printer_module.tabs[tab], c);
}
void printer_module_print(const uint16_t tab, const char *str) {
    if (tab >= PRINTER_MODULE_TABS_NUM) {
        return;
    }
    printer_tab_print(&printer_module.tabs[tab], str);
}
void printer_module_println(const uint16_t tab, const char *str) {
    if (tab >= PRINTER_MODULE_TABS_NUM) {
        return;
    }
    printer_tab_println(&printer_module.tabs[tab], str);
}


