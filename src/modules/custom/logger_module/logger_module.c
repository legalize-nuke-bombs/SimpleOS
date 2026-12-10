//
// Created by nikita on 06.12.2026.
//

#include "logger_module.h"
#include "../console_module/console_module.h"


const struct module_vtable logger_module_vtable = {
    .name = "logger"
};
struct logger_module {
    struct module base;
} logger_module;


void logger_module_log(const char* event) {
    console_module_print(CONSOLE_MODULE_MAIN_TAB, event);
}
void logger_module_logln(const char* event) {
    console_module_println(CONSOLE_MODULE_MAIN_TAB, event);
}
void logger_module_log_entry(const enum logger_level level, const char *event) {
    switch (level) {
        case INFO:
            logger_module_log("[INFO]    "); break;
        case WARN:
            logger_module_log("[WARN]    "); break;
        case ERROR:
            logger_module_log("[ERROR]   "); break;
        default:
            logger_module_log("[UNKNOWN] "); break;
    }
    logger_module_logln(event);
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