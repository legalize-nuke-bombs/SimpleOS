//
// Created by nikita on 20.12.2026.
//

#include "kernel_loader.h"
#include "../../boot_info/boot_initramfs.h"
#include <shared/string.h>
#include "modules/memory.h"
#include "modules/printer.h"
#include <shared/cpu.h>


#define KERNEL_FILE_NAME "kernel.elf"


static void *malloc(const uint64_t size) {
    return memory_allocate_paged(&memory_handoff, size);
}
static void free(void *memory, const uint64_t size) {
    if (!memory_free_paged(&memory_handoff, memory, size)) {
        cpu_hard_hlt();
    }
}


void kernel_loader_execute(const boot_initramfs *initramfs, struct elf_image *kernel_image) {
    const boot_file *kernel = NULL;
    for (uint64_t i = 0; i < initramfs->files_num; i++) {
        if (strcmp(initramfs->files[i].name, KERNEL_FILE_NAME) == 0) {
            kernel = &initramfs->files[i];
            break;
        }
    }
    if (kernel == NULL) {
        printer_println("Failed to find kernel");
        printer_flush();
        return cpu_hard_hlt();
    }

    const struct elf_allocator allocator = {
        .allocate = malloc,
        .free = free,
    };
    if (elf_image_create(kernel_image, kernel->data, kernel->size, MPAGE_SIZE, allocator) != elf_status_ok) {
        printer_println("Failed to parse kernel file");
        printer_flush();
        return cpu_hard_hlt();
    }
}