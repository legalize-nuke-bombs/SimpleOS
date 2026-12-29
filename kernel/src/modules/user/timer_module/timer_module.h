//
// Created by nikita on 11.12.2026.
//

#pragma once

#include "modules/user_module.h"
#include <shared/types.h>

extern const struct user_module_vtable timer_module_vtable;
extern struct timer_module timer_module;

struct timer_callback_args {
    uint64_t period_ns; // Nominal PIT period; IRQ coalescing may skip periods.
    void *interrupted_frame;
    void **next_frame;
    bool *next_frame_is_initial;
};
bool timer_module_subscribe(void *listener, void (*handler)(void *listener, void *context));
bool timer_module_unsubscribe(void *listener);
