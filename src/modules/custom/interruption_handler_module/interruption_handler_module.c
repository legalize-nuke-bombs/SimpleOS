//
// Created by nikita on 09.12.2026.
//

#include "interruption_handler_module.h"
#include "../../../lib/types.h"
#include "../../../lib/cpu.h"
#include "../../../lib/string.h"
#include "../logger_module/logger_module.h"
#include "../../../core/version.h"

#define INTERRUPTION_HANDLER_RESERVED_BUFFER_SIZE 1024


struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t attributes;
    uint16_t offset_middle;
    uint32_t offset_high;
    uint32_t reserved;
} __attribute__((packed));

struct idt_descriptor {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));





static void interruption_handler_module_on_create();
static void interruption_handler_module_on_destroy();
static void interruption_handler_module_on_start();
static void interruption_handler_module_on_stop();
static void interruption_handler_panic(enum interruption_code code);
static __attribute__((interrupt, sysv_abi)) void interruption_handler_handle_divide_error(void *frame);
const struct module_vtable interruption_handler_module_vtable = {
    .name = "interruptions_handler",
    .on_create = interruption_handler_module_on_create,
    .on_destroy = interruption_handler_module_on_destroy,
    .on_start = interruption_handler_module_on_start,
    .on_stop = interruption_handler_module_on_stop
};
struct interruption_handler_module {
    struct module base;
    struct idt_entry idt[4];
    void (*custom_handlers[INTERRUPTION_CODES_NUM])(const struct interruption_handler_args *args);
    char reserved_buffer[INTERRUPTION_HANDLER_RESERVED_BUFFER_SIZE]; // Stack allocations can be unsafe after unexpected system error
} interruption_handler_module;




static void interruption_handler_module_on_create() {
    const uint64_t address = (uint64_t)interruption_handler_handle_divide_error;
    interruption_handler_module.idt[interruption_code_divide_error] = (struct idt_entry){
        .offset_low = address & 0xFFFF,
        .selector = cpu_code_selector(),
        .ist = 0,
        .attributes = 0x8E,
        .offset_middle = (address >> 16) & 0xFFFF,
        .offset_high = (address >> 32) & 0xFFFFFFFF,
        .reserved = 0
    };
}
static void interruption_handler_module_on_destroy() {

}




static void interruption_handler_module_on_start() {
    const struct idt_descriptor descriptor = {
        .limit = sizeof(interruption_handler_module.idt) - 1,
        .base = (uint64_t)interruption_handler_module.idt
    };
    cpu_cli();
    __asm__ volatile("lidt %0" : : "m"(descriptor) : "memory");
}
static void interruption_handler_module_on_stop() {

}




static __attribute__((interrupt, sysv_abi)) void interruption_handler_handle_divide_error(void *frame) {
    void (*custom_handler)(const struct interruption_handler_args *args) = interruption_handler_module.custom_handlers[interruption_code_divide_error];
    if (custom_handler == NULL) {
        interruption_handler_panic(interruption_code_divide_error);
    }
    const struct interruption_handler_args args = {
        .code = interruption_code_divide_error
    };
    custom_handler(&args);
}


static void interruption_handler_panic(const enum interruption_code code) {
    snprintf(interruption_handler_module.reserved_buffer, sizeof(interruption_handler_module.reserved_buffer),
        "SimpleOS %s stopped due to unexpected error\n):\n\n\n"
            "Exception: %d %s",
        VERSION_STR, code, interruption_code_names[code]
    );
    logger_module_clear();
    logger_module_logln(interruption_handler_module.reserved_buffer);
    logger_module_flush();
    cpu_hard_hlt();
}



bool interruption_handler_module_set_custom_handler(const enum interruption_code code, void (*f)(const struct interruption_handler_args *args)) {
    if (interruption_handler_module.custom_handlers[code]) {
        snprintf(interruption_handler_module.reserved_buffer, sizeof(interruption_handler_module.reserved_buffer), "Interruption handler failed to set custom handler for exception %d %s: slot is already in use", code, interruption_code_names[code]);
        logger_module_logln(interruption_handler_module.reserved_buffer);
        logger_module_flush();
        return false;
    }
    interruption_handler_module.custom_handlers[code] = f;
    return true;
}