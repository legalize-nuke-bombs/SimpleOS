//
// Created by nikita on 20.12.2026.
//

#include "kernel_loader.h"
#include "modules/memory.h"
#include "modules/printer.h"
#include <shared/string.h>


static void* kernel_loader_allocate_pages(uint64_t size);
static void kernel_loader_free_pages(void *memory, uint64_t size);
static void kernel_loader_print_elf_error(enum elf_status status);


bool kernel_loader_execute(const boot_initramfs *initramfs, struct elf_image *kernel_image) {
    const boot_initramfs_file *kernel = nullptr;
    for (uint64_t i = 0; i < initramfs->files_num; i++) {
        if (strcmp_case_soft(initramfs->files[i].name, KERNEL_FILE_NAME) == 0) {
            kernel = &initramfs->files[i];
            break;
        }
    }
    if (kernel == nullptr) {
        printer_printf("Boot failed: failed to find kernel.elf.\n");
        return false;
    }

    const struct elf_allocator allocator = {
        .allocate = kernel_loader_allocate_pages,
        .free = kernel_loader_free_pages,
    };
    const enum elf_status status = elf_image_create(kernel_image, kernel->data, kernel->size, EFI_PAGE_SIZE, allocator);
    if (status != elf_status_ok) {
        kernel_loader_print_elf_error(status);
        return false;
    }
    return true;
}


static void* kernel_loader_allocate_pages(const uint64_t size) {
    return memory_allocate_paged(&memory_handoff, size);
}
static void kernel_loader_free_pages(void *memory, const uint64_t size) {
    memory_free_paged(&memory_handoff, memory, size);
}
static void kernel_loader_print_elf_error(const enum elf_status status) {
    switch (status) {
        case elf_status_invalid_argument:
            printer_printf("Boot failed: invalid arguments passed to the kernel ELF loader.\n");
            return;
        case elf_status_unsupported_image:
            printer_printf("Boot failed: kernel ELF image is unsupported.\n");
            return;
        case elf_status_invalid_image:
            printer_printf("Boot failed: kernel ELF image is invalid.\n");
            return;
        case elf_status_memory_error:
            printer_printf("Boot failed: out of memory while loading the kernel ELF image.\n");
            return;
        case elf_status_ok:
            return;
    }
}
