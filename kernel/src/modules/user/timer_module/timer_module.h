//
// Created by nikita on 11.12.2026.
//

#ifndef SIMPLEOS_TIMER_MODULE_H
#define SIMPLEOS_TIMER_MODULE_H

#include "modules/user_module.h"
#include <shared/types.h>

extern const struct user_module_vtable timer_module_vtable;
extern struct timer_module timer_module;

struct timer_callback_args {
    uint64_t nanoseconds;
    void *interrupted_context;
    void **next_context;
    bool *next_context_is_initial;
};
bool timer_module_subscribe(void *listener, void (*f)(void *listener, void *context));
bool timer_module_unsubscribe(void *listener);

#endif //SIMPLEOS_TIMER_MODULE_H
