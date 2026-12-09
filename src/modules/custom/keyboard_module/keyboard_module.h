//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_KEYBOARD_MODULE_H
#define SIMPLEOS_KEYBOARD_MODULE_H

#include "../../module.h"

extern const struct module_vtable keyboard_module_vtable;
extern struct keyboard_module keyboard_module;

struct keyboard_module_on_key_pressed_callback_data {

};
struct saction* keyboard_module_get_on_key_pressed();

#endif //SIMPLEOS_KEYBOARD_MODULE_H
