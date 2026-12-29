#include "keyboard_module.h"
#include <shared/saction.h>
#include <shared/memory.h>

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
    bool is_key_handled[PIC_KEY_CODES_NUM];
    bool caps_lock;

    struct saction on_key_pressed;
    struct saction on_key_released;
    struct saction on_key_event;
} keyboard_module;


static void keyboard_module_handle_pic_input(void *listener, void *context);

static void keyboard_module_on_create() {
    memset(keyboard_module.is_key_pressed, 0, sizeof(keyboard_module.is_key_pressed));
    memset(keyboard_module.is_key_handled, 0, sizeof(keyboard_module.is_key_handled));
    keyboard_module.caps_lock = false;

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
    const uint32_t index = (uint32_t)code;
    if (index == PIC_KEY_NONE || index >= PIC_KEY_CODES_NUM || index == PIC_KEY_FAKE_LSHIFT || index == PIC_KEY_FAKE_RSHIFT) {
        return false;
    }
    return keyboard_module.is_key_pressed[index];
}


static void keyboard_module_handle_pic_input(void *listener, void *context) {
    struct keyboard_module *this = listener;
    const struct pic_keyboard_input_callback_args *cnt = context;
    const uint32_t code = (uint32_t)cnt->code;
    if (code == PIC_KEY_NONE || code >= PIC_KEY_CODES_NUM || code == PIC_KEY_FAKE_LSHIFT || code == PIC_KEY_FAKE_RSHIFT) {
        return;
    }

    const bool was_pressed = this->is_key_pressed[code];
    if (!cnt->down && !was_pressed) {
        return;
    }
    const bool repeat = cnt->down && was_pressed;
    this->is_key_pressed[code] = cnt->down;

    if (cnt->down && !repeat && cnt->code == PIC_KEY_CAPSLOCK) {
        this->caps_lock = !this->caps_lock;
    }

    char key = '\0';
    const bool shift = this->is_key_pressed[PIC_KEY_LSHIFT] || this->is_key_pressed[PIC_KEY_RSHIFT];
    const bool ctrl = this->is_key_pressed[PIC_KEY_LCTRL] || this->is_key_pressed[PIC_KEY_RCTRL];
    const bool alt = this->is_key_pressed[PIC_KEY_LALT] || this->is_key_pressed[PIC_KEY_RALT];
    if (cnt->down && !ctrl && !alt) {
        key = shift ? keymap_shifted[code] : keymap_common[code];
        if (this->caps_lock) {
            if (key >= 'a' && key <= 'z') {
                key -= 'a' - 'A';
            }
            else if (key >= 'A' && key <= 'Z') {
                key += 'a' - 'A';
            }
        }
    }

    bool handled = this->is_key_handled[code];
    if (cnt->down) {
        struct keyboard_key_pressed_callback_args args = {
            .code = cnt->code,
            .key = key,
            .repeat = repeat,
            .handled = false,
        };
        saction_invoke(&this->on_key_pressed, &args);
        handled = handled || args.handled;
        this->is_key_handled[code] = handled;
    }
    else {
        struct keyboard_key_released_callback_args args = {
            .code = cnt->code,
            .key = key,
        };
        saction_invoke(&this->on_key_released, &args);
        this->is_key_handled[code] = false;
    }
    if (handled) {
        return;
    }

    struct keyboard_key_event_callback_args args = {
        .code = cnt->code,
        .key = key,
        .down = cnt->down,
        .repeat = repeat,
    };
    saction_invoke(&this->on_key_event, &args);
}
