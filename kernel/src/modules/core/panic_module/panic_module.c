//
// Created by nikita on 09.12.2026.
//

#include "panic_module.h"
#include "core/name.h"
#include "modules/core/logger_module/logger_module.h"
#include <shared/colors.h>
#include <shared/cpu.h>
#include <shared/memory.h>
#include <shared/string.h>

#define PANIC_DETAILS_SIZE 1024

const struct core_module_vtable panic_module_vtable = {
    .base.name = "panic",
    MODULE_DEPS(&logger_module)
};
struct panic_module {
    struct core_module base;
} panic_module;


_Noreturn void panic_module_panic(const char *module_name, const char *fmt, ...) {
    cpu_cli();

    char details[PANIC_DETAILS_SIZE];
    const char *details_safe = "(no details)";
    if (fmt != nullptr) {
        va_list args;
        va_start(args, fmt);
        const int written = vsnprintf(details, sizeof(details), fmt, args);
        va_end(args);
        if (written < 0) {
            details_safe = "Formatting failed";
        } else {
            if ((uint64_t)written >= sizeof(details)) {
                static const char marker[] = "... [truncated]";
                memcpy(details + sizeof(details) - sizeof(marker), marker, sizeof(marker));
            }
            details_safe = details;
        }
    }

    const char *module_name_safe = module_name ? module_name : "(unknown)";
    logger_module_emergency_log(color_white32,
        NAME " %s stopped due to unexpected error\n\n"
            "Module: %s\n"
            "Details:\n%s",
            VERSION_STR, module_name_safe, details_safe);
    cpu_hard_hlt();
}
