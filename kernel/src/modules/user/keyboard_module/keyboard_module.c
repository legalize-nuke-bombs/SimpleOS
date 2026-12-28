#include "keyboard_module.h"
#include <shared/saction.h>

#include "keymaps.h"
#include "modules/user/pic_module/pic_module.h"
#include "modules/core/panic_module/panic_module.h"


static void keyboard_module_on_create();
static void keyboard_module_on_destroy();
const struct user_module_vtable keyboard_module_vtable = {
    .base.name = "keyboard",
    .base.on_create = keyboard_module_on_create,
    .base.on_destroy = keyboard_module_on_destroy,
    MODULE_DEPS(&pic_module)
};


struct keyboard_module {
    struct user_module base;

    bool is_key_pressed[PIC_KEY_CODES_NUM];
    bool caps_lock;

    struct saction on_key_pressed;
    struct saction on_key_released;
    struct saction on_key_event;
} keyboard_module;


static void keyboard_module_handle_pic_input(void *listener, void *context);
static void keyboard_module_on_create() {
    saction_create(&keyboard_module.on_key_pressed);
    saction_create(&keyboard_module.on_key_released);
    saction_create(&keyboard_module.on_key_event);

    if (!pic_module_keyboard_input_subscribe(&keyboard_module, keyboard_module_handle_pic_input)) {
        PANIC(keyboard_module_vtable.base.name, "Failed to subscribe to PIC keyboard input");
    }
}
static void keyboard_module_on_destroy() {
    pic_module_keyboard_input_unsubscribe(&keyboard_module);

    saction_destroy(&keyboard_module.on_key_event);
    saction_destroy(&keyboard_module.on_key_released);
    saction_destroy(&keyboard_module.on_key_pressed);
}





static void keyboard_module_handle_pic_input(void *listener, void *context) {
    const struct pic_keyboard_input_callback_args *cnt = context;

    const bool repeat = cnt->down && keyboard_module.is_key_pressed[cnt->code];
    keyboard_module.is_key_pressed[cnt->code] = cnt->down;

    if (cnt->down && !repeat && cnt->code == PIC_KEY_CAPSLOCK) {
        keyboard_module.caps_lock = !keyboard_module.caps_lock;
    }

    const bool shift = keyboard_module.is_key_pressed[PIC_KEY_LSHIFT] | keyboard_module.is_key_pressed[PIC_KEY_RSHIFT];
    char key = shift ? keymap_shifted[cnt->code] : keymap_common[cnt->code];
    if (keyboard_module.caps_lock) {
        if (key >= 'a' && key <= 'z') key -= 32;
        else if (key >= 'A' && key <= 'Z') key += 32;
    }

    if (cnt->down) {
        struct keyboard_key_pressed_callback_args args = {
            .code = cnt->code,
            .key = key,
            .repeat = repeat
        };
        saction_invoke(&keyboard_module.on_key_pressed, &args);
    }
    else {
        struct keyboard_key_released_callback_args args = {
            .code = cnt->code,
            .key = key,
        };
        saction_invoke(&keyboard_module.on_key_released, &args);
    }

    struct keyboard_key_event_callback_args args = {
        .code = cnt->code,
        .key = key,
        .down = cnt->down,
        .repeat = repeat
    };
    saction_invoke(&keyboard_module.on_key_event, &args);
}




bool keyboard_module_key_pressed_subscribe(void *listener, void (*f)(void *listener, void *context)) {
    return saction_try_subscribe(&keyboard_module.on_key_pressed, listener, f);
}
bool keyboard_module_key_released_subscribe(void *listener, void (*f)(void *listener, void *context)) {
    return saction_try_subscribe(&keyboard_module.on_key_released, listener, f);
}
bool keyboard_module_key_event_subscribe(void *listener, void (*f)(void *listener, void *context)) {
    return saction_try_subscribe(&keyboard_module.on_key_event, listener, f);
}

bool keyboard_module_key_pressed_unsubscribe(void *listener) {
    return saction_unsubscribe(&keyboard_module.on_key_pressed, listener);
}
bool keyboard_module_key_released_unsubscribe(void *listener) {
    return saction_unsubscribe(&keyboard_module.on_key_released, listener);
}
bool keyboard_module_key_event_unsubscribe(void *listener) {
    return saction_unsubscribe(&keyboard_module.on_key_event, listener);
}



bool keyboard_module_is_key_pressed(const enum pic_key_code code) {
    if (code >= PIC_KEY_CODES_NUM) {
        return false;
    }
    return keyboard_module.is_key_pressed[code];
}