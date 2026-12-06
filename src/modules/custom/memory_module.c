//
// Created by nikita on 06.12.2026.
//

#include "memory_module.h"
#include <efi.h>
#include "../../core/engine.h"
#include "../../core/engine_context.h"


static void memory_module_on_create();
static void memory_module_on_destroy();
const struct module_vtable memory_module_vtable = {
    .name = "memory",
    .on_create = memory_module_on_create,
    .on_destroy = memory_module_on_destroy
};
struct memory_module {
    struct module base;
    EFI_BOOT_SERVICES *boot_services;
    uint64_t allocations_num;
    uint64_t frees_num;
} memory_module;



static void memory_module_on_create() {
    const struct engine_context *context = engine_get_context();
    memory_module.boot_services = context->system_table->BootServices;
}
static void memory_module_on_destroy() {

}



void* memory_module_alloc(const uint64_t size) {
    if (memory_module.boot_services == NULL) {
        return NULL;
    }
    void *result = NULL;
    const EFI_STATUS status = memory_module.boot_services->AllocatePool(EfiLoaderData, size, &result);
    if (EFI_ERROR(status)) {
        return NULL;
    }
    memory_module.allocations_num++;
    return result;
}
void memory_module_free(void *ptr) {
    if (ptr == NULL || memory_module.boot_services == NULL) {
        return;
    }
    memory_module.boot_services->FreePool(ptr);
    memory_module.frees_num++;
}



uint64_t memory_module_allocations_num() {
    return memory_module.allocations_num;
}
uint64_t memory_module_frees_num() {
    return memory_module.frees_num;
}
uint64_t memory_module_active_allocations_num() {
    if (memory_module.allocations_num >= memory_module.frees_num) {
        return memory_module.allocations_num - memory_module.frees_num;
    }
    return 0;
}