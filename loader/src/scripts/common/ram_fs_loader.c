//
// Created by nikita on 20.12.2026.
//

#include "ram_fs_loader.h"
#include "modules/disk.h"
#include "modules/memory.h"
#include "modules/printer.h"
#include <efi.h>
#include <shared/cpu.h>
#include <shared/string.h>


static bool ram_fs_loader_file_name_from_info(const EFI_FILE_INFO *file_info, char *name) {
    if ((file_info->Attribute & EFI_FILE_DIRECTORY) != 0) {
        return false;
    }
    if (!string16_to_ascii(file_info->FileName, name, DISK_FILE_NAME_SIZE)) {
        return false;
    }
    return strcmp_case_soft(name, "BOOTX64.EFI") != 0;
}


static void *ram_fs_loader_allocate_handoff(const uint64_t size) {
    return memory_allocate_heaped(&memory_handoff, size);
}

static void ram_fs_loader_count_file(const EFI_FILE_INFO *file_info, void *user) {
    boot_ram_fs *ram_fs = user;
    char file_name[DISK_FILE_NAME_SIZE];
    if (!ram_fs_loader_file_name_from_info(file_info, file_name)) {
        return;
    }
    ram_fs->files_num++;
}

static void ram_fs_loader_load_file(const EFI_FILE_INFO *file_info, void *user) {
    boot_ram_fs *ram_fs = user;
    char file_name[DISK_FILE_NAME_SIZE];
    if (!ram_fs_loader_file_name_from_info(file_info, file_name) ||
        ram_fs->files_num >= ram_fs->files_capacity) {
        return;
    }

    char *stored_name = strdup(file_name, ram_fs_loader_allocate_handoff);
    if (stored_name == NULL) {
        return;
    }

    void *data = NULL;
    uint64_t data_size = 0;
    if (!disk_file_read_simple(file_info->FileName, &data, &data_size, &memory_handoff)) {
        memory_free_heaped(&memory_handoff, stored_name);
        return;
    }

    ram_fs->files[ram_fs->files_num] = (boot_file){
        .name = stored_name,
        .data = data,
        .size = data_size,
    };
    ram_fs->files_num++;
}


void ram_fs_loader_execute(boot_ram_fs *ram_fs) {
    *ram_fs = (boot_ram_fs){0};

    disk_directory_for_each(ram_fs_loader_count_file, ram_fs);
    ram_fs->files_capacity = ram_fs->files_num;
    ram_fs->files_num = 0;

    if (ram_fs->files_capacity == 0) {
        return;
    }

    ram_fs->files = memory_allocate_heaped(&memory_handoff, ram_fs->files_capacity * sizeof(boot_file));
    if (ram_fs->files == NULL) {
        printer_println("Failed to allocate RAM FS file table.");
        printer_flush();
        return cpu_hard_hlt();
    }
    disk_directory_for_each(ram_fs_loader_load_file, ram_fs);
}
