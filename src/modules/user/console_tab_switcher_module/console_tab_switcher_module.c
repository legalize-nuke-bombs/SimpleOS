//
// Created by nikita on 10.12.2026.
//

#include "console_tab_switcher_module.h"
#include "../keyboard_module/keyboard_module.h"
#include "../../../lib/types.h"
#include "../../core/console_module/console_module.h"


static void console_tab_switcher_module_on_create();
static void console_tab_switcher_module_on_destroy();
const struct user_module_vtable console_tab_switcher_module_vtable = {
    .base.name = "console_tab_switcher",
    .base.on_create = console_tab_switcher_module_on_create,
    .base.on_destroy = console_tab_switcher_module_on_destroy,
    MODULE_DEPS(&keyboard_module)
};
struct console_tab_switcher_module {
    struct user_module base;
} console_tab_switcher_module;




static void console_tab_switcher_handle_key_pressed(void *listener, void *context);

static void console_tab_switcher_module_on_create() {
    keyboard_module_key_pressed_subscribe(&console_tab_switcher_module, console_tab_switcher_handle_key_pressed);
}
static void console_tab_switcher_module_on_destroy() {
    keyboard_module_key_pressed_unsubscribe(&console_tab_switcher_module);
}




static void console_tab_switcher_handle_key_pressed(void *listener, void *context) {
    struct keyboard_key_pressed_callback_args *cnt = context;
    if (cnt->repeat || !keyboard_module_is_key_pressed(KEY_LCTRL) || !keyboard_module_is_key_pressed(KEY_LALT)) {
        return;
    }
    uint16_t tab;
    switch (cnt->code) {
        case KEY_F1:
            tab = CONSOLE_MODULE_NO_TAB;
            break;
        case KEY_F2:
            tab = 1;
            break;
        case KEY_F3:
            tab = 2;
            break;
        case KEY_F4:
            tab = 3;
            break;
        case KEY_F5:
            tab = 4;
            break;
        case KEY_F6:
            tab = 5;
            break;
        case KEY_F7:
            tab = 6;
            break;
        case KEY_F8:
            tab = 7;
            break;
        default:
            return;
    }
    console_module_set_tab(tab);
}