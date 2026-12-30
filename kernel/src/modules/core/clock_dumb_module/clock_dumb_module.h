#pragma once

#include "modules/core_module.h"
#include <kernel/clock/clock_time.h>

extern const struct core_module_vtable clock_dumb_module_vtable;
extern struct clock_dumb_module clock_dumb_module;


typedef struct clock_executioner {
    bool (*get_time)(clock_time *output);
    bool (*get_ns)(uint64_t *output);
} clock_executioner;

// On failure both getters return false and clear the output.
bool clock_dumb_get_time(clock_time *output);
// Monotonic nanoseconds elapsed since provider initialization.
bool clock_dumb_get_ns(uint64_t *output);
void clock_dumb_set_executioner(const clock_executioner executioner);
