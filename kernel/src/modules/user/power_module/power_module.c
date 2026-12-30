//
// Created by nikita on 10.12.2026.
//

#include "power_module.h"
#include "modules/user/keyboard_module/keyboard_module.h"
#include <shared/types.h>
#include "core/engine.h"
#include "modules/core/panic_module/panic_module.h"
#include <kernel/power/reset.h>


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
    if (!keyboard_module_key_pressed_subscribe(&power_module, power_module_handle_key_pressed)) {
        PANIC(power_module_vtable.base.name, "Failed to subscribe to keyboard key pressed events");
    }
}
static void power_module_on_destroy() {
    keyboard_module_key_pressed_unsubscribe(&power_module);
}


static void power_module_handle_key_pressed(void *listener, void *context) {
    struct keyboard_key_pressed_callback_args *cnt = context;

    const bool ctrl = keyboard_module_is_key_pressed(PIC_KEY_LCTRL) || keyboard_module_is_key_pressed(PIC_KEY_RCTRL);
    const bool alt = keyboard_module_is_key_pressed(PIC_KEY_LALT) || keyboard_module_is_key_pressed(PIC_KEY_RALT);
    if (!ctrl || !alt) {
        return;
    }

    if (cnt->code != PIC_KEY_BACKSPACE && cnt->code != PIC_KEY_DELETE) {
        return;
    }
    cnt->handled = true;
    if (cnt->repeat) {
        return;
    }
    engine_mark_stop(cnt->code == PIC_KEY_BACKSPACE ? SIMPLEOS_RESET_SHUTDOWN : SIMPLEOS_RESET_COLD);
}