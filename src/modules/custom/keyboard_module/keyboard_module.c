#include "keyboard_module.h"
#include "../../../lib/saction.h"
#include "../interruption_handler_module/interruption_handler_module.h"
#include "../logger_module/logger_module.h"
#include "../pic_module/pic_module.h"
#include "../../../lib/cpu.h"
#include "../../../lib/string.h"
#include "../random_module/random_module.h"


static void keyboard_module_on_create();
static void keyboard_module_on_destroy();
static void keyboard_module_on_start();
static void keyboard_module_on_stop();
static void keyboard_module_handle_irq0(const struct interruption_handler_args *args);
static void keyboard_module_handle_irq1(const struct interruption_handler_args *args);
const struct module_vtable keyboard_module_vtable = {
    .name = "keyboard",
    .on_create = keyboard_module_on_create,
    .on_destroy = keyboard_module_on_destroy,
    .on_start = keyboard_module_on_start,
    .on_stop = keyboard_module_on_stop
};


struct keyboard_module {
    struct module base;
    struct saction on_key_pressed;
    uint64_t irq0_count;
} keyboard_module;


static void keyboard_module_on_create() {

}
static void keyboard_module_on_destroy() {

}

static void keyboard_module_on_start() {
    interruption_handler_module_set_custom_handler(interruption_code_irq_0, keyboard_module_handle_irq0);
    interruption_handler_module_set_custom_handler(interruption_code_irq_1, keyboard_module_handle_irq1);
}
static void keyboard_module_on_stop() {

}



struct saction* keyboard_module_get_on_key_pressed() {
    return &keyboard_module.on_key_pressed;
}



static void keyboard_module_handle_irq0(const struct interruption_handler_args *args) {
    // TODO Remove this handler
    // Keyboard does not obviously own irq0
    pic_module_send_eoi(0);
    keyboard_module.irq0_count++;
    if (keyboard_module.irq0_count % 1024 == 0) {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "Irq0 calls: %llu", keyboard_module.irq0_count);
        logger_module_logln(buffer);
        logger_module_flush();
        uint64_t output; random_module_next_secure(&output);
    }
}
static void keyboard_module_handle_irq1(const struct interruption_handler_args *args) {
    const uint8_t scan_code = cpu_inb(0x60);
    pic_module_send_eoi(1);
    char buffer[128];
    snprintf(buffer, sizeof(buffer), "Scancode: %u", scan_code);
    logger_module_logln(buffer);
    logger_module_flush();
}