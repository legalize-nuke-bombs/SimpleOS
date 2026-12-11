//
// Created by nikita on 09.12.2026.
//

#include "panic_module.h"
#include "../../../core/version.h"
#include "../logger_module/logger_module.h"
#include "../../../lib/colors.h"

const struct module_vtable panic_module_vtable = {
    .name = "panic"
};
struct panic_module {
    struct module base;
} panic_module;


void panic_module_panic(const enum panic_code code, const char* details) {
    cpu_cli();

    const enum panic_code code_safe = (code >= 0 && code < PANIC_CODES_NUM) ? code : panic_code_invalid;
    const char* details_safe = details ? details : "NULL";

    logger_module_clear();
    logger_module_log(color_white8,
        "SimpleOS %s stopped due to unexpected error\n):\n\n\n"
            "Details:\n%s\n%s",
            VERSION_STR, panic_code_names[code_safe], details_safe);
    logger_module_flush();
    logger_module_focus();
    cpu_hard_hlt();
}