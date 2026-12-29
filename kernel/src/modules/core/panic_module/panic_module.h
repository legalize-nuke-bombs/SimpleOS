//
// Created by nikita on 09.12.2026.
//

#pragma once

#include "modules/core_module.h"

#define PANIC(module_name, fmt, ...) panic_module_panic((module_name), (fmt) __VA_OPT__(,) __VA_ARGS__)

extern const struct core_module_vtable panic_module_vtable;
extern struct panic_module panic_module;

_Noreturn void panic_module_panic(const char *module_name, const char *fmt, ...) __attribute__((format(__printf__, 2, 3)));
