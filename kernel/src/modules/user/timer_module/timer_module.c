//
// Created by nikita on 11.12.2026.
//

#include "timer_module.h"
#include <shared/saction.h>
#include "modules/user/pic_module/pic_module.h"
#include "modules/core/panic_module/panic_module.h"


static void timer_module_on_create();
static void timer_module_on_destroy();
static void timer_module_handle_pit(void *listener, void *context);


const struct user_module_vtable timer_module_vtable = {
    .base.name = "timer",
    .base.on_create = timer_module_on_create,
    .base.on_destroy = timer_module_on_destroy,
    MODULE_DEPS(&pic_module)
};
struct timer_module {
    struct user_module base;
    struct saction on_tick;
} timer_module;


static void timer_module_on_create() {
    saction_create(&timer_module.on_tick);
    if (!pic_module_timer_subscribe(&timer_module, timer_module_handle_pit)) {
        PANIC(timer_module_vtable.base.name, "Failed to subscribe to PIC timer");
    }
}
static void timer_module_on_destroy() {
    pic_module_timer_unsubscribe(&timer_module);
    saction_destroy(&timer_module.on_tick);
}


bool timer_module_subscribe(void *listener, void (*handler)(void *listener, void *context)) {
    return saction_try_subscribe(&timer_module.on_tick, listener, handler);
}
bool timer_module_unsubscribe(void *listener) {
    return saction_unsubscribe(&timer_module.on_tick, listener);
}


static void timer_module_handle_pit(void *listener, void *context) {
    const struct pic_timer_callback_args *source_args = context;
    struct timer_callback_args args = {
        .period_ns = source_args->period_ns,
        .interrupted_frame = source_args->interrupted_frame,
        .next_frame = source_args->next_frame,
        .next_frame_is_initial = source_args->next_frame_is_initial,
    };
    saction_invoke(&timer_module.on_tick, &args);
}
