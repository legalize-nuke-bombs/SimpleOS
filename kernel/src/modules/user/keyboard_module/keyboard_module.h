//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_KEYBOARD_MODULE_H
#define SIMPLEOS_KEYBOARD_MODULE_H

#include "modules/user_module.h"
#include "modules/user/pic_module/pic_key_code.h"

extern const struct user_module_vtable keyboard_module_vtable;
extern struct keyboard_module keyboard_module;

struct keyboard_key_pressed_callback_args {
    enum pic_key_code code;
    char key;
    bool repeat;
};
struct keyboard_key_released_callback_args {
    enum pic_key_code code;
    char key;
};
struct keyboard_key_event_callback_args {
    enum pic_key_code code;
    char key;
    bool down;
    bool repeat;
};



bool keyboard_module_key_pressed_subscribe(void *listener, void (*f)(void *listener, void *context));
bool keyboard_module_key_released_subscribe(void *listener, void (*f)(void *listener, void *context));
bool keyboard_module_key_event_subscribe(void *listener, void (*f)(void *listener, void *context));

bool keyboard_module_key_pressed_unsubscribe(void *listener);
bool keyboard_module_key_released_unsubscribe(void *listener);
bool keyboard_module_key_event_unsubscribe(void *listener);



bool keyboard_module_is_key_pressed(enum pic_key_code code);


#endif //SIMPLEOS_KEYBOARD_MODULE_H
