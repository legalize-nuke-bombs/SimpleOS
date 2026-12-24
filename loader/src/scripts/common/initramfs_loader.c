//
// Created by nikita on 20.12.2026.
//

#include "initramfs_loader.h"
#include "modules/disk.h"
#include "modules/memory.h"
#include "modules/printer.h"
#include <efi.h>
#include <shared/cpu.h>
#include <shared/string.h>


static bool initramfs_loader_file_name_from_info(const EFI_FILE_INFO *file_info, char *name) {
    if ((file_info->Attribute & EFI_FILE_DIRECTORY) != 0) {
        return false;
    }
    if (!string16_to_ascii(file_info->FileName, name, DISK_FILE_NAME_SIZE)) {
        return false;
    }
    return strcmp_case_soft(name, "BOOTX64.EFI") != 0;
}


static void *initramfs_loader_allocate_handoff(const uint64_t size) {
    return memory_allocate_heaped(&memory_handoff, size);
}

static void initramfs_loader_count_file(const EFI_FILE_INFO *file_info, void *user) {
    boot_initramfs *initramfs = user;
    char file_name[DISK_FILE_NAME_SIZE];
    if (!initramfs_loader_file_name_from_info(file_info, file_name)) {
        return;
    }
    initramfs->files_num++;
}

static void initramfs_loader_load_file(const EFI_FILE_INFO *file_info, void *user) {
    boot_initramfs *initramfs = user;
    char file_name[DISK_FILE_NAME_SIZE];
    if (!initramfs_loader_file_name_from_info(file_info, file_name) ||
        initramfs->files_num >= initramfs->files_capacity) {
        return;
    }

    char *stored_name = strdup(file_name, initramfs_loader_allocate_handoff);
    if (stored_name == NULL) {
        return;
    }

    void *data = NULL;
    uint64_t data_size = 0;
    if (!disk_file_read_simple(file_info->FileName, &data, &data_size, &memory_handoff)) {
        memory_free_heaped(&memory_handoff, stored_name);
        return;
    }

    initramfs->files[initramfs->files_num] = (boot_file){
        .name = stored_name,
        .data = data,
        .size = data_size,
    };
    initramfs->files_num++;
}


void initramfs_loader_execute(boot_initramfs *initramfs) {
    *initramfs = (boot_initramfs){0};

    disk_directory_for_each(initramfs_loader_count_file, initramfs);
    initramfs->files_capacity = initramfs->files_num;
    initramfs->files_num = 0;

    if (initramfs->files_capacity == 0) {
        return;
    }

    initramfs->files = memory_allocate_heaped(&memory_handoff, initramfs->files_capacity * sizeof(boot_file));
    if (initramfs->files == NULL) {
        printer_println("Failed to allocate initramfs file table.");
        printer_flush();
        return cpu_hard_hlt();
    }
    disk_directory_for_each(initramfs_loader_load_file, initramfs);
}
