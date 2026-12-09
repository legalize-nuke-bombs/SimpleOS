//
// Created by nikita on 09.12.2026.
//

#include "panic_module.h"
#include "../../../lib/string.h"
#include "../../../core/version.h"
#include "../logger_module/logger_module.h"
#include "../../../lib/cpu.h"

#define PANIC_MODULE_RESERVED_BUFFER_SIZE 1024

const struct module_vtable panic_module_vtable = {
    .name = "panic"
};
struct panic_module {
    struct module base;
    char reserved_buffer[PANIC_MODULE_RESERVED_BUFFER_SIZE]; // Stack allocations can be unsafe after unexpected system error
} panic_module;


void panic_module_panic(const struct panic_reason *reason) {
    cpu_cli();
    snprintf(panic_module.reserved_buffer, sizeof(panic_module.reserved_buffer),
        "SimpleOS %s stopped due to unexpected error\n):\n\n\n"
            "Details:\n%s\n%s",
        VERSION_STR, panic_code_names[reason->code], reason->details
    );
    logger_module_clear();
    logger_module_logln(panic_module.reserved_buffer);
    logger_module_flush();
    cpu_hard_hlt();
}