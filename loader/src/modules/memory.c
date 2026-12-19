//
// Created by nikita on 20.12.2026.
//

#include "memory.h"

#include "cpu.h"
#include "printer.h"
#include "string.h"

static struct {
    EFI_BOOT_SERVICES *boot_services;
    uint64_t allocated;
    uint64_t released;
} memory;

void memory_create(const efi_context *efi_context) {
    memory.boot_services = efi_context->system_table->BootServices;
}
void memory_destroy() {
    if (memory.allocated == memory.released) {
        return;
    }
    const uint64_t buffer_len = 256;
    char buffer[buffer_len];
    snprintf(buffer, sizeof(buffer), "Memory leak detected. Allocated %llu pages, released %llu pages\r\n", memory.allocated, memory.released);
    char16_t buffer2[buffer_len];
    for (uint64_t i = 0; i < buffer_len; i++) {
        buffer2[i] = buffer[i];
    }
    printer_print(buffer2);
    cpu_hlt();
}

void* memory_allocate(const uint64_t size) {
    if (size == 0) {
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
    memory.allocated += pages;
    return (void*)addr;
}
void memory_free(void *ptr, const uint64_t size) {
    if (ptr == NULL || size == 0) {
        return;
    }
    const uint64_t pages = (size / MPAGE_SIZE) + (size % MPAGE_SIZE > 0);
    const EFI_STATUS status = memory.boot_services->FreePages((EFI_PHYSICAL_ADDRESS)ptr, pages);
    if (EFI_ERROR(status)) {
        return;
    }
    memory.released += pages;
}