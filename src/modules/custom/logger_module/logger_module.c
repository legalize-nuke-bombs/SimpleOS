//
// Created by nikita on 06.12.2026.
//

#include "logger_module.h"
#include "../../../lib/colors.h"
#include "../../../lib/string.h"
#include "../console_module/console_module.h"


const struct module_vtable logger_module_vtable = {
    .name = "logger"
};
struct logger_module {
    struct module base;
} logger_module;


void logger_module_put_char(const char c, const uint8_t color) {
    console_module_put_char(CONSOLE_MODULE_MAIN_TAB, c, color);
}
void logger_module_log(const char* event, const uint8_t color) {
    console_module_print(CONSOLE_MODULE_MAIN_TAB, event, color);
}
void logger_module_logln(const char* event, const uint8_t color) {
    console_module_println(CONSOLE_MODULE_MAIN_TAB, event, color);
}
void logger_module_log_entry(const enum logger_level level, const char *event) {
    const char* name;
    uint8_t color;
    switch (level) {
        case INFO:
            name = "INFO"; color = color_gray8; break;
        case WARN:
            name = "WARN"; color = color_yellow8; break;
        case ERROR:
            name = "ERROR"; color = color_red8; break;
        default:
            name = "UNKNOWN"; color = color_magenta8; break;
    }
    const uint16_t name_len = strlen(name);
    const uint16_t offset = 8 >= name_len ? 8 - name_len : 0;

    logger_module_log("[", color_white8);
    logger_module_log(name, color);
    logger_module_log("]", color_white8);
    for (uint16_t i = 0; i < offset; i++) {
        logger_module_put_char(' ', color_white8);
    }
    logger_module_log(event, color_white8);
    logger_module_put_char('\n', color_white8);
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