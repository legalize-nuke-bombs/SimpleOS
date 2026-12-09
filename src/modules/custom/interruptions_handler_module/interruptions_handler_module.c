//
// Created by nikita on 09.12.2026.
//

#include "interruptions_handler_module.h"
#include "../../../lib/types.h"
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





static void interruptions_handler_module_on_create();
static void interruptions_handler_module_on_destroy();
static void interruptions_handler_module_on_start();
static void interruptions_handler_module_on_stop();
static __attribute__((interrupt, optimize("O2"))) void interruptions_handler_handle(void *frame);
const struct module_vtable interruptions_handler_module_vtable = {
    .name = "interruptions_handler",
    .on_create = interruptions_handler_module_on_create,
    .on_destroy = interruptions_handler_module_on_destroy,
    .on_start = interruptions_handler_module_on_start,
    .on_stop = interruptions_handler_module_on_stop
};
struct interruptions_handler_module {
    struct module base;
    struct idt_entry idt[4];
} interruptions_handler_module;




static uint16_t idt_get_code_selector() {
    uint16_t selector;
    __asm__ volatile("mov %%cs, %0" : "=r"(selector));
    return selector;
}



static void interruptions_handler_module_on_create() {
    const uint64_t address = (uint64_t)interruptions_handler_handle;

    interruptions_handler_module.idt[3] = (struct idt_entry){
        .offset_low = address & 0xFFFF,
        .selector = idt_get_code_selector(),
        .ist = 0,
        .attributes = 0x8E,
        .offset_middle = (address >> 16) & 0xFFFF,
        .offset_high = (address >> 32) & 0xFFFFFFFF,
        .reserved = 0
    };
}
static void interruptions_handler_module_on_destroy() {

}




static void interruptions_handler_module_on_start() {
    const struct idt_descriptor descriptor = {
        .limit = sizeof(interruptions_handler_module.idt) - 1,
        .base = (uint64_t)interruptions_handler_module.idt
    };

    __asm__ volatile("cli");
    __asm__ volatile("lidt %0" : : "m"(descriptor) : "memory");
}
static void interruptions_handler_module_on_stop() {

}




static __attribute__((interrupt, optimize("O2"))) void interruptions_handler_handle(void *frame) {
    (void)frame;
    logger_module_logln("Interruption handled");
    logger_module_flush();
}