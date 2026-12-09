//
// Created by nikita on 08.12.2026.
//

#include "crash_handler_module.h"
#include "../graphics_module/graphics_module.h"
#include "../../../lib/colors.h"
#include "../../../lib/string.h"
#include "../../../core/version.h"
#include "../../../lib/cpu.h"
#include "../interruption_handler_module/interruption_handler_module.h"
#include "../logger_module/logger_module.h"


static void crash_handler_module_on_create();
static void crash_handler_module_on_destroy();
static void crash_handler_module_on_start();
static void crash_handler_module_on_stop();
static void crash_handler_module_handle(void *listener, void *context);
const struct module_vtable crash_handler_module_vtable = {
    .name = "crash_handler",
    .on_create = crash_handler_module_on_create,
    .on_destroy = crash_handler_module_on_destroy,
    .on_start = crash_handler_module_on_start,
    .on_stop = crash_handler_module_on_stop
};
struct crash_handler_module {
    struct module base;
    char reserved_buffer[1024];
} crash_handler_module;







static void crash_handler_module_on_create() {

}
static void crash_handler_module_on_destroy() {

}



static void crash_handler_module_on_start() {
    for (uint32_t i = 0; i < 32; i++) {
        if (!interruption_handler_module_try_subscribe(i, &crash_handler_module, crash_handler_module_handle)) {
            char buffer[1024];
            snprintf(buffer, sizeof(buffer), "Crash handler module failed to subscribe to exception %s", interruption_code_names[i]);
            logger_module_logln(buffer);
        }
    }
    logger_module_flush();

}
static void crash_handler_module_on_stop() {
    for (uint32_t i = 0; i < 32; i++) {
        interruption_handler_module_unsubscribe(i, &crash_handler_module);
    }
}



static void crash_handler_module_handle(void *listener, void *context) {
    const struct interruption_handler_module_callback_context *cnt = context;
    snprintf(crash_handler_module.reserved_buffer, sizeof(crash_handler_module.reserved_buffer),
        "SimpleOS %s stopped due to unexpected error\n):\n\n"
            "Exception: %s",
        VERSION_STR, interruption_code_names[cnt->code]
    );
    graphics_module_clear_screen(color_black);
    graphics_module_draw_debug_string(10, 10, crash_handler_module.reserved_buffer, color_white);
    cpu_hard_hlt();
}

