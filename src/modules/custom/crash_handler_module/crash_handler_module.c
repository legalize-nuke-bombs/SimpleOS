//
// Created by nikita on 08.12.2026.
//

#include "crash_handler_module.h"
#include "../graphics_module/graphics_module.h"
#include "../../../lib/colors.h"
#include "../../../lib/time.h"
#include "../../../lib/string.h"
#include "../../../core/version.h"

static void crash_handler_module_on_create();
static void crash_handler_module_on_destroy();
const struct module_vtable crash_handler_module_vtable = {
    .name = "crash_handler_module",
    .on_create = crash_handler_module_on_create,
    .on_destroy = crash_handler_module_on_destroy
};
struct crash_handler_module {
    struct module base;
} crash_handler_module;







static void crash_handler_module_on_create() {

}
static void crash_handler_module_on_destroy() {

}




static const char* cpu_exception_names[32] = {
    "#DE Divide Error",
    "#DB Debug Exception",
    "NMI Interrupt",
    "#BP Breakpoint",
    "#OF Overflow",
    "#BR BOUND Range Exceeded",
    "#UD Invalid Opcode",
    "#NM Device Not Available",
    "#DF Double Fault",
    "Coprocessor Segment Overrun",
    "#TS Invalid TSS",
    "#NP Segment Not Present",
    "#SS Stack-Segment Fault",
    "#GP General Protection Fault",
    "#PF Page Fault",
    "Reserved (15)",
    "#MF x87 FPU Floating-Point Error",
    "#AC Alignment Check",
    "#MC Machine Check",
    "#XM SIMD Floating-Point Exception",
    "#VE Virtualization Exception",
    "#CP Control Protection Exception",
    "Reserved (22)", "Reserved (23)", "Reserved (24)", "Reserved (25)",
    "Reserved (26)", "Reserved (27)",
    "#HV Hypervisor Injection Exception",
    "#VC VMM Communication Exception",
    "#SX Security Exception",
    "Reserved (31)"
};

static void crash_handler_handle_exception() {
    char buf[256];
    snprintf(buf, sizeof(buf),
        "SimpleOS %s stopped due to unexpected error\n):\n",
        VERSION_STR
    );
    graphics_module_clear_screen(color_black);
    graphics_module_draw_debug_string(10, 10, buf, color_white);
    time_hard_sleep();
}

