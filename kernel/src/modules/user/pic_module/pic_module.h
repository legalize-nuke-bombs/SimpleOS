//
// Created by nikita on 10.12.2026.
//

#pragma once

#include "modules/user_module.h"
#include <shared/types.h>
#include <kernel/input/pic_key_code.h>


extern const struct user_module_vtable pic_module_vtable;
extern struct pic_module pic_module;

struct pic_timer_callback_args {
    uint64_t period_ns; // Nominal PIT period; IRQ coalescing may skip periods.
    void *interrupted_frame;
    void **next_frame;
    bool *next_frame_is_initial;
};
struct pic_keyboard_input_callback_args {
    enum pic_key_code code;
    bool down;
};

bool pic_module_timer_subscribe(void *listener, void (*handler)(void *listener, void *context));
bool pic_module_timer_unsubscribe(void *listener);

bool pic_module_keyboard_input_subscribe(void *listener, void (*handler)(void *listener, void *context));
bool pic_module_keyboard_input_unsubscribe(void *listener);
