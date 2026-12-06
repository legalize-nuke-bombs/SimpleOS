//
// Created by nikita on 06.12.2026.
//

#include "vm_module.h"
#include "vm_process.h"
#include "../efi_printer_module.h"
#include "../../../lib/glist.h"
#include "../../../lib/string.h"

static void vm_module_on_create();
static void vm_module_on_destroy();
static void vm_module_on_tick();

const struct module_vtable vm_module_vtable = {
    .name = "vm",
    .on_create = vm_module_on_create,
    .on_destroy = vm_module_on_destroy,
    .on_tick = vm_module_on_tick
};
struct vm_module {
    struct module base;
    struct glist processes;
} vm_module;


static void vm_module_on_create() {
    vm_module.processes = glist_create();
}
static void vm_module_on_destroy() {
    for (uint64_t i = 0; i < glist_count(&vm_module.processes); i++) {
        struct vm_process *process = glist_get(&vm_module.processes, i);
        vm_process_destroy(process);
    }
    glist_destroy(&vm_module.processes);
}

void vm_module_start_process(const char16_t* name, const char* script) {
    if (glist_add(&vm_module.processes, NULL)) {
        glist_set_back(&vm_module.processes, vm_process_create(name, script));
    }
}



static void vm_module_on_tick() {
    for (uint64_t i = 0; i < glist_count(&vm_module.processes); i++) {
        struct vm_process *process = glist_get(&vm_module.processes, i);
        const struct vm_process_state state = vm_process_tick(process);

        const enum vm_process_status status = state.status;
        if (status == vm_process_status_compile_error) {
            efi_printer_module_print("Process ");
            efi_printer_module_print16(vm_process_get_name(process));
            efi_printer_module_println(" was terminated due to a compilation error");
            efi_printer_module_flush();
        }
        else if (status == vm_process_status_done) {
            efi_printer_module_print("Process ");
            efi_printer_module_print16(vm_process_get_name(process));
            efi_printer_module_print(" finished with exit code ");
            char buffer[32];
            string_from_uint64_t(state.exit_code, buffer);
            efi_printer_module_println(buffer);
            efi_printer_module_flush();
        }
        if (status != vm_process_status_running) {
            vm_process_destroy(process);
            struct vm_process *last = glist_back(&vm_module.processes);
            glist_set(&vm_module.processes, i, last);
            glist_pop_back(&vm_module.processes);
            i--;
        }
    }
}