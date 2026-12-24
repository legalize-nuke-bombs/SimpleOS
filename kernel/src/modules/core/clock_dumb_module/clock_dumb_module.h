#pragma once

#include "modules/core_module.h"
#include "clock_time.h"

extern const struct core_module_vtable clock_dumb_module_vtable;
extern struct clock_dumb_module clock_dumb_module;

typedef bool (*clock_executioner)(clock_time *output);

bool clock_dumb_get_time(clock_time *output);
void clock_dumb_set_executioner(clock_executioner executioner);
