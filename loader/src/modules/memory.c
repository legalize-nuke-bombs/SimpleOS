//
// Created by nikita on 20.12.2026.
//

#include "memory.h"
#include <shared/cpu.h>
#include "printer.h"

memory_scope memory_loader;
memory_scope memory_handoff;

static struct {
    EFI_BOOT_SERVICES *boot_services;
} memory;

void memory_create(const efi_context *efi_context) {
    memory.boot_services = efi_context->system_table->BootServices;
    memory_loader = (memory_scope){0};
    memory_handoff = (memory_scope){0};
}
void memory_destroy() {
    if (memory_loader.allocated_pages != memory_loader.released_pages ||
        memory_loader.allocations_heap != memory_loader.frees_heap) {
        printer_println("Loader memory leak detected.");
        printer_flush();
        cpu_hard_hlt();
    }
    memory.boot_services = NULL;
}

void* memory_allocate_paged(memory_scope *scope, const uint64_t size) {
    if (scope == NULL || size == 0 || memory.boot_services == NULL) {
        return NULL;
    }
    const uint64_t pages = (size / MPAGE_SIZE) + (size % MPAGE_SIZE > 0);
    EFI_PHYSICAL_ADDRESS addr = 0;
    const EFI_STATUS status = memory.boot_services->AllocatePages(
        AllocateAnyPages,
        EfiLoaderData,
        pages,
        &addr
    );
    if (EFI_ERROR(status)) {
        return NULL;
    }
    scope->allocated_pages += pages;
    return (void*)addr;
}
bool memory_free_paged(memory_scope *scope, void *ptr, const uint64_t size) {
    if (scope == NULL || ptr == NULL || size == 0 || memory.boot_services == NULL) {
        return false;
    }
    const uint64_t pages = (size / MPAGE_SIZE) + (size % MPAGE_SIZE > 0);
    const EFI_STATUS status = memory.boot_services->FreePages((EFI_PHYSICAL_ADDRESS)ptr, pages);
    if (EFI_ERROR(status)) {
        return false;
    }
    scope->released_pages += pages;
    return true;
}

void *memory_allocate_heaped(memory_scope *scope, const uint64_t size) {
    if (scope == NULL || size == 0 || memory.boot_services == NULL) {
        return NULL;
    }
    void *ptr = NULL;
    const EFI_STATUS status = memory.boot_services->AllocatePool(
        EfiLoaderData,
        (UINTN)size,
        &ptr
    );
    if (EFI_ERROR(status)) {
        return NULL;
    }
    scope->allocations_heap++;
    return ptr;
}
bool memory_free_heaped(memory_scope *scope, void *ptr) {
    if (scope == NULL || ptr == NULL || memory.boot_services == NULL) {
        return false;
    }
    const EFI_STATUS status = memory.boot_services->FreePool(ptr);
    if (EFI_ERROR(status)) {
        return false;
    }
    scope->frees_heap++;
    return true;
}
