//
// Created by nikita on 06.12.2026.
//

#include "logger_module.h"
#include "../printer_module/printer_module.h"


const struct module_vtable logger_module_vtable = {
    .name = "logger"
};
struct logger_module {
    struct module base;
} logger_module;


void logger_module_log(const char* event) {
    printer_module_print(event);
}
void logger_module_logln(const char* event) {
    printer_module_println(event);
}

void logger_module_clear() {
    printer_module_clear();
}
void logger_module_flush() {
    printer_module_flush();
}