//
// Created by nikita on 06.12.2026.
//

#include "logger_module.h"
#include "../../../lib/colors.h"
#include "../../../lib/string.h"
#include "../console_module/console_module.h"
#include "../../../lib/string.h"



const struct core_module_vtable logger_module_vtable = {
    .base.name = "logger",
    MODULE_DEPS(&console_module)
};
struct logger_module {
    struct core_module base;
} logger_module;

void logger_module_log(const uint8_t color, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    console_module_vprintf(CONSOLE_MODULE_MAIN_TAB, color, fmt, args);
    va_end(args);
    console_module_put_char(CONSOLE_MODULE_MAIN_TAB, '\n', color);
}
void logger_module_logl(const enum logger_level level, const char *fmt, ...) {
    const char *name;
    uint8_t color;
    switch (level) {
        case INFO:    name = "INFO";    color = color_gray8;    break;
        case WARN:    name = "WARN";    color = color_yellow8;  break;
        case ERROR:   name = "ERROR";   color = color_red8;     break;
        default:      name = "UNKNOWN"; color = color_magenta8; break;
    }

    const uint16_t name_len = (uint16_t)strlen(name);
    const uint16_t offset = (8 > name_len) ? (8 - name_len) : 0;

    console_module_put_char(CONSOLE_MODULE_MAIN_TAB, '[', color);
    for (uint16_t i = 0; i < name_len; i++) {
        console_module_put_char(CONSOLE_MODULE_MAIN_TAB, name[i], color);
    }
    console_module_put_char(CONSOLE_MODULE_MAIN_TAB, ']', color);
    for (uint16_t i = 0; i < offset; i++) {
        console_module_put_char(CONSOLE_MODULE_MAIN_TAB, ' ', color);
    }

    va_list args;
    va_start(args, fmt);
    console_module_vprintf(CONSOLE_MODULE_MAIN_TAB, color_white8, fmt, args);
    va_end(args);

    console_module_put_char(CONSOLE_MODULE_MAIN_TAB, '\n', color_white8);
}





void logger_module_clear() {
    console_module_clear(CONSOLE_MODULE_MAIN_TAB);
}
void logger_module_flush() {
    console_module_flush(CONSOLE_MODULE_MAIN_TAB);
}
void logger_module_focus() {
    console_module_set_tab(CONSOLE_MODULE_MAIN_TAB);
}