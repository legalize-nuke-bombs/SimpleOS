//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_LOGGER_MODULE_H
#define SIMPLEOS_LOGGER_MODULE_H

#include "../../core_module.h"
#include "logger_level.h"
#include "../../../lib/types.h"

#define LOGGER_MODULE_DEFAULT_TAB 1

extern const struct core_module_vtable logger_module_vtable;
extern struct logger_module logger_module;

#define LOG(level, fmt, ...) do { \
    logger_module_logl((level), (fmt), ##__VA_ARGS__); \
    logger_module_flush(); \
} while (0)

void logger_module_log(uint8_t color, const char *fmt, ...);
void logger_module_logl(enum logger_level level, const char *fmt, ...);

void logger_module_clear();
void logger_module_flush();
void logger_module_focus();

#endif //SIMPLEOS_LOGGER_MODULE_H
