//
// Created by nikita on 09.12.2026.
//

#include "panic_module.h"
#include "../../../core/version.h"
#include "../logger_module/logger_module.h"
#include "../../../lib/colors.h"
#include "../../../lib/cpu.h"

const struct module_vtable panic_module_vtable = {
    .name = "panic",
    MODULE_DEPS(&logger_module)
};
struct panic_module {
    struct module base;
} panic_module;


void panic_module_panic(const char *place, const char* details) {
    cpu_cli();

    const char* place_safe = place ? place : "NULL";
    const char* details_safe = details ? details : "NULL";

    logger_module_clear();
    logger_module_log(color_white8,
        "SimpleOS %s stopped due to unexpected error\n):\n\n\n"
            "Details:\n%s\n%s",
            VERSION_STR, place_safe, details_safe);
    logger_module_flush();
    logger_module_focus();
    cpu_hard_hlt();
}