#include "clock_dumb_module.h"
#include "modules/core/panic_module/panic_module.h"
#include <shared/memory.h>


const struct core_module_vtable clock_dumb_module_vtable = {
    .base.name = "clock_dumb"
};
struct clock_dumb_module {
    struct core_module base;
    clock_executioner executioner;
} clock_dumb_module;

bool clock_dumb_get_time(clock_time *output) {
    if (output == nullptr) {
        return false;
    }
    if (clock_dumb_module.executioner.get_time == nullptr || !clock_dumb_module.executioner.get_time(output)) {
        memset(output, 0, sizeof(*output));
        return false;
    }
    return true;
}
bool clock_dumb_get_ns(uint64_t *output) {
    if (output == nullptr) {
        return false;
    }
    if (clock_dumb_module.executioner.get_ns == nullptr || !clock_dumb_module.executioner.get_ns(output)) {
        *output = 0;
        return false;
    }
    return true;
}


void clock_dumb_set_executioner(const clock_executioner executioner) {
    if (executioner.get_time == nullptr) {
        PANIC(clock_dumb_module_vtable.base.name, "Passed nullptr get_time executioner");
    }
    if (executioner.get_ns == nullptr) {
        PANIC(clock_dumb_module_vtable.base.name, "Passed nullptr get_ns executioner");
    }

    if (clock_dumb_module.executioner.get_time) {
        PANIC(clock_dumb_module_vtable.base.name, "get_time executioner is already set");
    }
    if (clock_dumb_module.executioner.get_ns) {
        PANIC(clock_dumb_module_vtable.base.name, "get_ns executioner is already set");
    }

    clock_dumb_module.executioner = executioner;
}