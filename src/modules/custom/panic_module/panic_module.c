//
// Created by nikita on 09.12.2026.
//

#include "panic_module.h"
#include "../../../lib/string.h"
#include "../../../core/version.h"
#include "../logger_module/logger_module.h"
#include "../../../lib/colors.h"

#define PANIC_MODULE_RESERVED_BUFFER_SIZE 1024

const struct module_vtable panic_module_vtable = {
    .name = "panic"
};
struct panic_module {
    struct module base;
    char reserved_buffer[PANIC_MODULE_RESERVED_BUFFER_SIZE]; // Stack allocations can be unsafe after unexpected system error
} panic_module;


void panic_module_panic(const enum panic_code code, const char* details) {
    cpu_cli();

    const enum panic_code code_safe = (code >= 0 && code < PANIC_CODES_NUM) ? code : panic_code_invalid;
    const char* details_safe = details ? details : "NULL";

    snprintf(panic_module.reserved_buffer, sizeof(panic_module.reserved_buffer),
        "SimpleOS %s stopped due to unexpected error\n):\n\n\n"
            "Details:\n%s\n%s",
        VERSION_STR, panic_code_names[code_safe], details_safe
    );
    logger_module_clear();
    logger_module_logln(panic_module.reserved_buffer, color_white8);
    logger_module_flush();
    logger_module_focus();
    cpu_hard_hlt();
}