#include "clock_dumb_module.h"
#include "modules/core/panic_module/panic_module.h"


static bool clock_dumb_unavailable(clock_time *output);


const struct core_module_vtable clock_dumb_module_vtable = {
    .base.name = "clock_dumb"
};
struct clock_dumb_module {
    struct core_module base;
    clock_executioner executioner;
} clock_dumb_module = {
    .executioner = clock_dumb_unavailable
};


bool clock_dumb_get_time(clock_time *output) {
    if (output == NULL || clock_dumb_module.executioner == NULL) {
        return false;
    }
    return clock_dumb_module.executioner(output);
}
void clock_dumb_set_executioner(const clock_executioner executioner) {
    if (executioner == NULL || clock_dumb_module.executioner != clock_dumb_unavailable) {
        PANIC(clock_dumb_module_vtable.base.name, "Executioner is already set");
    }
    clock_dumb_module.executioner = executioner;
}


static bool clock_dumb_unavailable(clock_time *output) {
    return false;
}
