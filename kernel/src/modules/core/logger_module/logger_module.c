//
// Created by nikita on 06.12.2026.
//

#include "logger_module.h"
#include <shared/colors.h>
#include <shared/string.h>
#include <shared/cpu.h>
#include "modules/core/display_module/display_module.h"
#include "modules/core/clock_dumb_module/clock_dumb_module.h"



const struct core_module_vtable logger_module_vtable = {
    .base.name = "logger",
    MODULE_DEPS(&display_module, &clock_dumb_module)
};
struct logger_module {
    struct core_module base;
} logger_module;

static void logger_module_print_time(uint32_t color);
static void logger_module_vlog(uint32_t color, const char *fmt, va_list args);

void logger_module_log(const uint32_t color, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    logger_module_vlog(color, fmt, args);
    va_end(args);
}
void logger_module_emergency_log(const uint32_t color, const char *fmt, ...) {
    display_module_set_tab_emergency(DISPLAY_MODULE_KERNEL_TAB);
    va_list args;
    va_start(args, fmt);
    logger_module_vlog(color, fmt, args);
    va_end(args);
    logger_module_flush();
}
void logger_module_logl(const enum logger_level level, const char *fmt, ...) {
    const char *name;
    uint32_t color;
    switch (level) {
        case INFO:    name = "INFO";    color = color_gray32;    break;
        case WARN:    name = "WARN";    color = color_yellow32;  break;
        default:      name = "UNKNOWN"; color = color_yellow32; break;
    }

    const uint64_t interrupt_flags = cpu_interrupts_disable();
    logger_module_print_time(color);
    const uint16_t name_len = (uint16_t)strlen(name);
    const uint16_t offset = (8 > name_len) ? (8 - name_len) : 0;

    display_module_put_char(DISPLAY_MODULE_KERNEL_TAB, '[', color);
    for (uint16_t i = 0; i < name_len; i++) {
        display_module_put_char(DISPLAY_MODULE_KERNEL_TAB, name[i], color);
    }
    display_module_put_char(DISPLAY_MODULE_KERNEL_TAB, ']', color);
    for (uint16_t i = 0; i < offset; i++) {
        display_module_put_char(DISPLAY_MODULE_KERNEL_TAB, ' ', color);
    }

    va_list args;
    va_start(args, fmt);
    display_module_vprintf(DISPLAY_MODULE_KERNEL_TAB, color_white32, fmt, args);
    va_end(args);

    display_module_put_char(DISPLAY_MODULE_KERNEL_TAB, '\n', color_white32);
    cpu_interrupts_restore(interrupt_flags);
}





void logger_module_clear() {
    display_module_clear(DISPLAY_MODULE_KERNEL_TAB);
}
void logger_module_flush() {
    display_module_flush(DISPLAY_MODULE_KERNEL_TAB);
}


static void logger_module_vlog(const uint32_t color, const char *fmt, va_list args) {
    const uint64_t interrupt_flags = cpu_interrupts_disable();
    logger_module_print_time(color);
    display_module_vprintf(DISPLAY_MODULE_KERNEL_TAB, color, fmt, args);
    display_module_put_char(DISPLAY_MODULE_KERNEL_TAB, '\n', color);
    cpu_interrupts_restore(interrupt_flags);
}
static void logger_module_print_time(const uint32_t color) {
    clock_time time;
    if (!clock_dumb_get_time(&time)) {
        return;
    }

    char buffer[32];
    snprintf(
        buffer,
        sizeof(buffer),
        "[%04u-%02u-%02u %02u:%02u:%02u.%03u] ",
        (uint32_t)time.year,
        (uint32_t)time.month,
        (uint32_t)time.day,
        (uint32_t)time.hour,
        (uint32_t)time.minute,
        (uint32_t)time.second,
        time.nanosecond / 1000000
    );
    display_module_print(DISPLAY_MODULE_KERNEL_TAB, color, buffer);
}