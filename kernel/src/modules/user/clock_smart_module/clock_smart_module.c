#include "clock_smart_module.h"
#include "modules/core/clock_dumb_module/clock_dumb_module.h"
#include "modules/user/timer_module/timer_module.h"
#include "modules/core/logger_module/logger_module.h"
#include "core/engine.h"
#include "core/engine_boot_context.h"


static void clock_smart_module_on_create();
static void clock_smart_module_on_destroy();
const struct user_module_vtable clock_smart_module_vtable = {
    .base.name = "clock_smart",
    .base.on_create = clock_smart_module_on_create,
    .base.on_destroy = clock_smart_module_on_destroy,
    MODULE_DEPS(&timer_module)
};
struct clock_smart_module {
    struct user_module base;
    clock_time base_time;
    uint64_t elapsed_nanoseconds;
} clock_smart_module;


static bool clock_smart_get_time(clock_time *output);
static bool clock_smart_get_ns(uint64_t *output);
static void clock_smart_handle_tick(void *listener, void *context);


static void clock_smart_module_on_create() {
    const boot_get_time get_time = engine_get_boot_context()->info->runtime.get_time;
    if (get_time == NULL) {
        LOG(WARN, "Clock smart module firmware GetTime is unavailable");
        return;
    }

    boot_time firmware = {0};
    const uint64_t status = get_time(&firmware, NULL);
    if (status != 0) {
        LOG(WARN, "Clock smart module firmware GetTime failed status=%llu", status);
        return;
    }

    const clock_time base_time = {
        .year = firmware.year,
        .month = firmware.month,
        .day = firmware.day,
        .hour = firmware.hour,
        .minute = firmware.minute,
        .second = firmware.second,
        .nanosecond = firmware.nanosecond,
        .timezone = firmware.timezone,
        .daylight = firmware.daylight,
    };
    if (!clock_time_is_valid(&base_time)) {
        LOG(WARN, "Clock smart module firmware returned invalid calendar time");
        return;
    }

    clock_smart_module.base_time = base_time;
    clock_smart_module.elapsed_nanoseconds = 0;
    if (!timer_module_subscribe(&clock_smart_module, clock_smart_handle_tick)) {
        LOG(WARN, "Clock smart module failed to subscribe to timer");
        return;
    }
    clock_dumb_set_executioner((clock_executioner){
        .get_time = clock_smart_get_time,
        .get_ns = clock_smart_get_ns,
    });
    LOG(INFO, "Clock smart module calendar clock initialized");
}
static void clock_smart_module_on_destroy() {
    timer_module_unsubscribe(&clock_smart_module);
}


static bool clock_smart_get_time(clock_time *output) {
    *output = clock_smart_module.base_time;
    clock_time_add_nanoseconds(output, clock_smart_module.elapsed_nanoseconds);
    return true;
}
static bool clock_smart_get_ns(uint64_t *output) {
    *output = clock_smart_module.elapsed_nanoseconds;
    return true;
}


static void clock_smart_handle_tick(void *listener, void *context) {
    const struct timer_callback_args *args = context;
    clock_smart_module.elapsed_nanoseconds += args->nanoseconds;
}
