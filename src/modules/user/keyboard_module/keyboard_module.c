#include "keyboard_module.h"
#include "../../../lib/saction.h"
#include "../../core/interruption_handler_module/interruption_handler_module.h"
#include "../pic_module/pic_module.h"


static void keyboard_module_on_create();
static void keyboard_module_on_destroy();
static void keyboard_module_on_start();
static void keyboard_module_on_stop();
const struct module_vtable keyboard_module_vtable = {
    .name = "keyboard",
    .on_create = keyboard_module_on_create,
    .on_destroy = keyboard_module_on_destroy,
    .on_start = keyboard_module_on_start,
    .on_stop = keyboard_module_on_stop,
    MODULE_DEPS(&pic_module)
};


struct keyboard_module {
    struct module base;
    bool is_key_pressed[PIC_KEY_CODES_NUM];
    struct saction on_key_pressed;
    struct saction on_key_released;
    struct saction on_key_event;
} keyboard_module;


static void keyboard_module_on_create() {
    saction_create(&keyboard_module.on_key_pressed);
    saction_create(&keyboard_module.on_key_released);
    saction_create(&keyboard_module.on_key_event);
}
static void keyboard_module_on_destroy() {
    saction_destroy(&keyboard_module.on_key_event);
    saction_destroy(&keyboard_module.on_key_released);
    saction_destroy(&keyboard_module.on_key_pressed);
}


static void keyboard_module_handle_pic_input(void *listener, void *context);
static void keyboard_module_on_start() {
    pic_module_keyboard_input_subscribe(&keyboard_module, keyboard_module_handle_pic_input);
}
static void keyboard_module_on_stop() {
    pic_module_keyboard_input_unsubscribe(&keyboard_module);
}




static void keyboard_module_handle_pic_input(void *listener, void *context) {
    const struct pic_keyboard_input_callback_args *cnt = context;

    const bool repeat = cnt->down && keyboard_module.is_key_pressed[cnt->code];
    keyboard_module.is_key_pressed[cnt->code] = cnt->down;

    if (cnt->down) {
        struct keyboard_key_pressed_callback_args args = {
            .code = cnt->code,
            .repeat = repeat
        };
        saction_invoke(&keyboard_module.on_key_pressed, &args);
    }
    else {
        struct keyboard_key_released_callback_args args = {
            .code = cnt->code
        };
        saction_invoke(&keyboard_module.on_key_released, &args);
    }

    struct keyboard_key_event_callback_args args = {
        .code = cnt->code,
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