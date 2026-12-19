//
// Created by nikita on 06.12.2026.
//

#include "logger_module.h"
#include "../../../lib/colors.h"
#include "../../../lib/string.h"
#include "../display_module/display_module.h"



const struct core_module_vtable logger_module_vtable = {
    .base.name = "logger",
    MODULE_DEPS(&display_module)
};
struct logger_module {
    struct core_module base;
} logger_module;

void logger_module_log(const uint8_t color, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    display_module_vprintf(LOGGER_MODULE_DEFAULT_TAB, color, fmt, args);
    va_end(args);
    display_module_put_char(LOGGER_MODULE_DEFAULT_TAB, '\n', color);
}
void logger_module_logl(const enum logger_level level, const char *fmt, ...) {
    const char *name;
    uint8_t color;
    switch (level) {
        case INFO:    name = "INFO";    color = color_gray8;    break;
        case WARN:    name = "WARN";    color = color_yellow8;  break;
        default:      name = "UNKNOWN"; color = color_yellow8; break;
    }

    const uint16_t name_len = (uint16_t)strlen(name);
    const uint16_t offset = (8 > name_len) ? (8 - name_len) : 0;

    display_module_put_char(LOGGER_MODULE_DEFAULT_TAB, '[', color);
    for (uint16_t i = 0; i < name_len; i++) {
        display_module_put_char(LOGGER_MODULE_DEFAULT_TAB, name[i], color);
    }
    display_module_put_char(LOGGER_MODULE_DEFAULT_TAB, ']', color);
    for (uint16_t i = 0; i < offset; i++) {
        display_module_put_char(LOGGER_MODULE_DEFAULT_TAB, ' ', color);
    }

    va_list args;
    va_start(args, fmt);
    display_module_vprintf(LOGGER_MODULE_DEFAULT_TAB, color_white8, fmt, args);
    va_end(args);

    display_module_put_char(LOGGER_MODULE_DEFAULT_TAB, '\n', color_white8);
}





void logger_module_clear() {
    display_module_clear(LOGGER_MODULE_DEFAULT_TAB);
}
void logger_module_flush() {
    display_module_flush(LOGGER_MODULE_DEFAULT_TAB);
}
void logger_module_focus() {
    display_module_set_tab(LOGGER_MODULE_DEFAULT_TAB);
}