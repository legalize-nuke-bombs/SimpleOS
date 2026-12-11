//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_LOGGER_MODULE_H
#define SIMPLEOS_LOGGER_MODULE_H

#include "../../module.h"
#include "logger_level.h"
#include "../../../lib/types.h"

extern const struct module_vtable logger_module_vtable;
extern struct logger_module logger_module;

#define LOG(level, event) {logger_module_log_entry(level, event); logger_module_flush(); }

void logger_module_put_char(char c, uint8_t color);
void logger_module_log(const char* event, uint8_t color);
void logger_module_logln(const char* event, uint8_t color);
void logger_module_log_entry(enum logger_level level, const char *event);

void logger_module_clear();
void logger_module_flush();
void logger_module_focus();

#endif //SIMPLEOS_LOGGER_MODULE_H
