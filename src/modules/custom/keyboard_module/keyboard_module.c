#include "keyboard_module.h"
#include "../../../lib/saction.h"
#include "../interruption_handler_module/interruption_handler_module.h"
#include "../logger_module/logger_module.h"
#include "../../../lib/string.h"
#include "../pic_module/pic_module.h"


static void keyboard_module_on_create();
static void keyboard_module_on_destroy();
static void keyboard_module_on_start();
static void keyboard_module_on_stop();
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
} keyboard_module;


static void keyboard_module_on_create() {

}
static void keyboard_module_on_destroy() {

}


static void keyboard_module_handle_pic_input(void *listener, void *context);
static void keyboard_module_on_start() {
    pic_module_keyboard_input_subscribe(&keyboard_module, keyboard_module_handle_pic_input);
}
static void keyboard_module_on_stop() {
    pic_module_keyboard_input_unsubscribe(&keyboard_module);
}



struct saction* keyboard_module_get_on_key_pressed() {
    return &keyboard_module.on_key_pressed;
}



static void keyboard_module_handle_pic_input(void *listener, void *context) {
    const struct pic_keyboard_input_callback_args *cnt = context;
    char buffer[256];
    snprintf(buffer, sizeof(buffer), "Code %u Down %u", cnt->code, cnt->down);
    logger_module_logln(buffer);
    logger_module_flush();
}