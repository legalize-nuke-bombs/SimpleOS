//
// Created by nikita on 11.12.2026.
//

#include "timer_module.h"
#include "../../../lib/saction.h"
#include "../pic_module/pic_module.h"


static void timer_module_on_create();
static void timer_module_on_destroy();
static void timer_module_on_start();
static void timer_module_on_stop();
const struct module_vtable timer_module_vtable = {
    .name = "timer",
    .on_create = timer_module_on_create,
    .on_destroy = timer_module_on_destroy,
    .on_start = timer_module_on_start,
    .on_stop = timer_module_on_stop,
    MODULE_DEPS(&pic_module)
};
struct timer_module {
    struct module base;
    struct saction on_tick;
} timer_module;



static void timer_module_on_create() {
    saction_create(&timer_module.on_tick);
}
static void timer_module_on_destroy() {
    saction_destroy(&timer_module.on_tick);
}


static void timer_module_handle_pit(void *listener, void *context);
static void timer_module_on_start() {
    pic_module_timer_subscribe(&timer_module, timer_module_handle_pit);
}
static void timer_module_on_stop() {
    pic_module_timer_unsubscribe(&timer_module);
}



static void timer_module_handle_pit(void *listener, void *context) {
    const struct pic_timer_callback_args *cnt = context;
    struct timer_callback_args args = {
        .nanoseconds = cnt->nanoseconds
    };
    saction_invoke(&timer_module.on_tick, &args);
}


bool timer_module_subscribe(void *listener, void (*f)(void *listener, void *context)) {
    return saction_try_subscribe(&timer_module.on_tick, listener, f);
}
bool timer_module_unsubscribe(void *listener) {
    return saction_unsubscribe(&timer_module.on_tick, listener);
}