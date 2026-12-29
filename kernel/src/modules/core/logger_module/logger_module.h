//
// Created by nikita on 06.12.2026.
//

#pragma once

#include "modules/core_module.h"
#include "logger_level.h"
#include <shared/types.h>

extern const struct core_module_vtable logger_module_vtable;
extern struct logger_module logger_module;

#define LOG(level, fmt, ...) logger_module_log((level), (fmt) __VA_OPT__(,) __VA_ARGS__)

void logger_module_log(enum logger_level level, const char *fmt, ...) __attribute__((format(__printf__, 2, 3)));
void logger_module_emergency_log(uint32_t color, const char *fmt, ...) __attribute__((format(__printf__, 2, 3)));
