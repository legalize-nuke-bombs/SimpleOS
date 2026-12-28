//
// Created by nikita on 10.12.2026.
//

#include "display_tab_switcher_module.h"
#include "modules/user/keyboard_module/keyboard_module.h"
#include <shared/types.h>
#include "modules/core/display_module/display_module.h"
#include "modules/core/panic_module/panic_module.h"


static void display_tab_switcher_module_on_create();
static void display_tab_switcher_module_on_destroy();
const struct user_module_vtable display_tab_switcher_module_vtable = {
    .base.name = "display_tab_switcher",
    .base.on_create = display_tab_switcher_module_on_create,
    .base.on_destroy = display_tab_switcher_module_on_destroy,
    MODULE_DEPS(&keyboard_module)
};
struct display_tab_switcher_module {
    struct user_module base;
} display_tab_switcher_module;


static void display_tab_switcher_handle_key_pressed(void *listener, void *context);

static void display_tab_switcher_module_on_create() {
    if (!keyboard_module_key_pressed_subscribe(&display_tab_switcher_module, display_tab_switcher_handle_key_pressed)) {
        PANIC(display_tab_switcher_module_vtable.base.name, "Failed to subscribe to keyboard key pressed events");
    }
}
static void display_tab_switcher_module_on_destroy() {
    keyboard_module_key_pressed_unsubscribe(&display_tab_switcher_module);
}


static void display_tab_switcher_handle_key_pressed(void *listener, void *context) {
    struct keyboard_key_pressed_callback_args *cnt = context;
    if (cnt->repeat || !keyboard_module_is_key_pressed(PIC_KEY_LCTRL) || !keyboard_module_is_key_pressed(PIC_KEY_LALT)) {
        return;
    }
    uint16_t tab;
    switch (cnt->code) {
        case PIC_KEY_F1:
            tab = 0;
            break;
        case PIC_KEY_F2:
            tab = 1;
            break;
        case PIC_KEY_F3:
            tab = 2;
            break;
        case PIC_KEY_F4:
            tab = 3;
            break;
        case PIC_KEY_F5:
            tab = 4;
            break;
        case PIC_KEY_F6:
            tab = 5;
            break;
        case PIC_KEY_F7:
            tab = 6;
            break;
        case PIC_KEY_F8:
            tab = 7;
            break;
        default:
            return;
    }
    display_module_set_tab(tab);
}
