//
// Created by nikita on 09.12.2026.
//

#include "interruption_handler_module.h"
#include "../../../lib/types.h"
#include "../../../lib/cpu.h"
#include "../logger_module/logger_module.h"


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
    struct saction on_handled[INTERRUPTION_CODES_NUM];
} interruption_handler_module;




static void interruption_handler_module_on_create() {
    for (uint16_t i = 0; i < INTERRUPTION_CODES_NUM; i++) {
        interruption_handler_module.on_handled[i] = saction_create();
    }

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
    for (int32_t i = INTERRUPTION_CODES_NUM - 1; i >= 0; i--) {
        saction_destroy(&interruption_handler_module.on_handled[i]);
    }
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
    struct interruption_handler_module_callback_context context = {
        .code = interruption_code_divide_error
    };
    saction_invoke(&interruption_handler_module.on_handled[interruption_code_divide_error], &context);
}



bool interruption_handler_module_try_subscribe(const enum interruption_code code, void *listener, void (*f)(void *listener, void *context)) {
    return saction_try_subscribe(&interruption_handler_module.on_handled[code], listener, f);
}
bool interruption_handler_module_unsubscribe(const enum interruption_code code, void *listener) {
    return saction_unsubscribe(&interruption_handler_module.on_handled[code], listener);
}