//
// Created by nikita on 10.12.2026.
//

#include "power_module.h"
#include "../keyboard_module/keyboard_module.h"
#include "../../../lib/types.h"
#include "../../../core/engine.h"


static void power_module_on_create();
static void power_module_on_destroy();
const struct user_module_vtable power_module_vtable = {
    .base.name = "power",
    .base.on_create = power_module_on_create,
    .base.on_destroy = power_module_on_destroy,
    MODULE_DEPS(&keyboard_module)
};
struct power_module {
    struct user_module base;
} power_module;


static void power_module_handle_key_pressed(void *listener, void *context);

static void power_module_on_create() {
    keyboard_module_key_pressed_subscribe(&power_module, power_module_handle_key_pressed);
}
static void power_module_on_destroy() {
    keyboard_module_key_pressed_unsubscribe(&power_module);
}


static void power_module_handle_key_pressed(void *listener, void *context) {
    const struct keyboard_key_pressed_callback_args *cnt = context;

    // TODO REMOVE (DEBUG)
    {
        if (cnt->code == KEY_INSERT) {
            volatile uint64_t a = 0;
            volatile uint64_t b = 0;
            volatile uint64_t c = a / b;
        }
    }

    if (cnt->code != KEY_DELETE || !keyboard_module_is_key_pressed(KEY_LCTRL) || !keyboard_module_is_key_pressed(KEY_LALT)) {
        return;
    }

    engine_mark_stop();
}