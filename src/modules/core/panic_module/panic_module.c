//
// Created by nikita on 09.12.2026.
//

#include "panic_module.h"
#include "../../../core/version.h"
#include "../logger_module/logger_module.h"
#include "../../../lib/colors.h"
#include "../../../lib/cpu.h"
#include "../../../lib/string.h"

#define PANIC_DETAILS_SIZE 1024

const struct core_module_vtable panic_module_vtable = {
    .base.name = "panic",
    MODULE_DEPS(&logger_module)
};
struct panic_module {
    struct core_module base;
} panic_module;


void panic_module_panic(const char *place, const char *fmt, ...) {
    cpu_cli();

    char details[PANIC_DETAILS_SIZE];
    const char *details_safe = "NULL";
    if (fmt != NULL) {
        va_list args;
        va_start(args, fmt);
        vsnprintf(details, sizeof(details), fmt, args);
        va_end(args);
        details_safe = details;
    }

    const char* place_safe = place ? place : "NULL";

    logger_module_focus();
    logger_module_log(color_white8,
        "SimpleOS %s stopped due to unexpected error\n):\n\n\n"
            "Details:\n%s\n%s",
            VERSION_STR, place_safe, details_safe);
    logger_module_flush();
    cpu_hard_hlt();
}