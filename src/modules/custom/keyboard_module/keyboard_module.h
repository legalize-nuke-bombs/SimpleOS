//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_KEYBOARD_MODULE_H
#define SIMPLEOS_KEYBOARD_MODULE_H

#include "../../module.h"
#include "../pic_module/pic_key_code.h"

extern const struct module_vtable keyboard_module_vtable;
extern struct keyboard_module keyboard_module;

struct keyboard_key_pressed_callback_args {
    enum pic_key_code code;
    bool repeat;
};
struct keyboard_key_released_callback_args {
    enum pic_key_code code;
};
struct keyboard_key_event_callback_args {
    enum pic_key_code code;
    bool down;
    bool repeat;
};

#endif //SIMPLEOS_KEYBOARD_MODULE_H
