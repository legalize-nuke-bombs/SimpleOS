//
// Created by nikita on 20.12.2026.
//

#include "memory.h"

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
bool memory_destroy() {
    memory.boot_services = nullptr;
    return memory_loader.allocated_pages == memory_loader.released_pages &&
           memory_loader.allocations_heap == memory_loader.frees_heap;
}

void* memory_allocate_paged(memory_scope *scope, const uint64_t size) {
    if (scope == nullptr || size == 0 || memory.boot_services == nullptr) {
        return nullptr;
    }
    const uint64_t pages = (size / EFI_PAGE_SIZE) + (size % EFI_PAGE_SIZE > 0);
    EFI_PHYSICAL_ADDRESS addr = 0;
    const EFI_STATUS status = memory.boot_services->AllocatePages(
        AllocateAnyPages,
        EfiLoaderData,
        pages,
        &addr
    );
    if (EFI_ERROR(status)) {
        return nullptr;
    }
    scope->allocated_pages += pages;
    return (void*)addr;
}
bool memory_free_paged(memory_scope *scope, void *ptr, const uint64_t size) {
    if (scope == nullptr || ptr == nullptr || size == 0 || memory.boot_services == nullptr) {
        return false;
    }
    const uint64_t pages = (size / EFI_PAGE_SIZE) + (size % EFI_PAGE_SIZE > 0);
    const EFI_STATUS status = memory.boot_services->FreePages((EFI_PHYSICAL_ADDRESS)ptr, pages);
    if (EFI_ERROR(status)) {
        return false;
    }
    scope->released_pages += pages;
    return true;
}

void *memory_allocate_heaped(memory_scope *scope, const uint64_t size) {
    if (scope == nullptr || size == 0 || memory.boot_services == nullptr) {
        return nullptr;
    }
    void *ptr = nullptr;
    const EFI_STATUS status = memory.boot_services->AllocatePool(
        EfiLoaderData,
        (UINTN)size,
        &ptr
    );
    if (EFI_ERROR(status)) {
        return nullptr;
    }
    scope->allocations_heap++;
    return ptr;
}
bool memory_free_heaped(memory_scope *scope, void *ptr) {
    if (scope == nullptr || ptr == nullptr || memory.boot_services == nullptr) {
        return false;
    }
    const EFI_STATUS status = memory.boot_services->FreePool(ptr);
    if (EFI_ERROR(status)) {
        return false;
    }
    scope->frees_heap++;
    return true;
}
