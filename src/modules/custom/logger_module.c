//
// Created by nikita on 06.12.2026.
//

#include "logger_module.h"

#include "efi_printer_module.h"


const struct module_vtable logger_module_vtable = {
    .name = "logger"
};
struct logger_module {
    struct module base;
} logger_module;


void logger_module_log(const char* event) {
    efi_printer_module_print(event);
}
void logger_module_flush() {
    efi_printer_module_flush();
}