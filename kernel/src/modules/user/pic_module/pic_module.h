//
// Created by nikita on 10.12.2026.
//

#ifndef SIMPLEOS_PIC_MODULE_H
#define SIMPLEOS_PIC_MODULE_H

#include "modules/user_module.h"
#include <shared/types.h>
#include "pic_key_code.h"


extern const struct user_module_vtable pic_module_vtable;
extern struct pic_module pic_module;

struct pic_timer_callback_args {
    uint64_t nanoseconds;
    void *interrupted_context;
    void **next_context;
    bool *next_context_is_initial;
};
struct pic_keyboard_input_callback_args {
    enum pic_key_code code;
    bool down;
};

bool pic_module_timer_subscribe(void *listener, void (*f)(void *listener, void *context));
bool pic_module_timer_unsubscribe(void *listener);

bool pic_module_keyboard_input_subscribe(void *listener, void (*f)(void *listener, void *context));
bool pic_module_keyboard_input_unsubscribe(void *listener);

#endif //SIMPLEOS_PIC_MODULE_H
