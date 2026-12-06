//
// Created by nikita on 06.12.2026.
//

#include "vm_module.h"
#include "vm_process.h"
#include "../../../lib/glist.h"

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



static void vm_module_on_tick() {
    for (uint64_t i = 0; i < glist_count(&vm_module.processes); i++) {
        struct vm_process *process = glist_get(&vm_module.processes, i);
        const enum vm_process_status status = vm_process_tick(process);
        if (status != vm_process_status_running) {
            vm_process_destroy(process);
            struct vm_process *last = glist_back(&vm_module.processes);
            glist_set(&vm_module.processes, i, last);
            glist_pop_back(&vm_module.processes);
            i--;
        }
    }
}