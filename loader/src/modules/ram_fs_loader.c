//
// Created by nikita on 20.12.2026.
//

#include "ram_fs_loader.h"
#include "disk.h"
#include "memory.h"
#include "printer.h"
#include <shared/cpu.h>
#include <shared/memory.h>
#include <shared/string.h>

#define RAM_FS_LOADER_FILE_NAME_SIZE 256
#define RAM_FS_LOADER_PATH_SIZE 512

static char16_t directory_path[] = u"\\EFI\\BOOT";


static bool wide_to_ascii(const char16_t *input, char *output, const uint64_t capacity) {
    if (input == NULL || output == NULL || capacity == 0) {
        return false;
    }
    for (uint64_t i = 0; i < capacity; i++) {
        if (input[i] > 127) {
            return false;
        }
        output[i] = (char)input[i];
        if (input[i] == u'\0') {
            return true;
        }
    }
    output[capacity - 1] = '\0';
    return false;
}

static bool build_file_path(const char16_t *file_name, char16_t *output, const uint64_t capacity) {
    uint64_t offset = 0;
    for (uint64_t i = 0; directory_path[i] != u'\0'; i++) {
        if (offset + 1 >= capacity) {
            return false;
        }
        output[offset++] = directory_path[i];
    }
    if (offset + 1 >= capacity) {
        return false;
    }
    output[offset++] = u'\\';

    for (uint64_t i = 0; ; i++) {
        if (offset >= capacity) {
            return false;
        }
        const char16_t c = file_name[i];
        output[offset++] = c;
        if (c == u'\0') {
            return true;
        }
    }
}

static char ascii_lower(const char c) {
    return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c;
}

static bool is_loader_image(const char *name) {
    static const char loader_name[] = "BOOTX64.EFI";
    uint64_t i = 0;
    while (name[i] != '\0' && loader_name[i] != '\0') {
        if (ascii_lower(name[i]) != ascii_lower(loader_name[i])) {
            return false;
        }
        i++;
    }
    return name[i] == loader_name[i];
}

static bool file_name_from_info(const EFI_FILE_INFO *file_info, char *name) {
    if ((file_info->Attribute & EFI_FILE_DIRECTORY) != 0 || file_info->FileSize == 0) {
        return false;
    }
    if (!wide_to_ascii(file_info->FileName, name, RAM_FS_LOADER_FILE_NAME_SIZE)) {
        return false;
    }
    return !is_loader_image(name);
}


static void *ram_fs_loader_allocate_handoff(const uint64_t size) {
    return memory_allocate_heaped(&memory_handoff, size);
}

static void ram_fs_loader_count_file(const EFI_FILE_INFO *file_info, void *user) {
    char file_name[RAM_FS_LOADER_FILE_NAME_SIZE];
    if (!file_name_from_info(file_info, file_name)) {
        return;
    }
    ((boot_ram_fs*)user)->files_num++;
}

static void ram_fs_loader_load_file(const EFI_FILE_INFO *file_info, void *user) {
    boot_ram_fs *ram_fs = user;
    char file_name[RAM_FS_LOADER_FILE_NAME_SIZE];
    if (!file_name_from_info(file_info, file_name) ||
        ram_fs->files_num >= ram_fs->files_capacity) {
        return;
    }

    char16_t path[RAM_FS_LOADER_PATH_SIZE];
    if (!build_file_path(file_info->FileName, path, sizeof(path) / sizeof(path[0]))) {
        return;
    }

    char *stored_name = strdup(file_name, ram_fs_loader_allocate_handoff);
    if (stored_name == NULL) {
        return;
    }

    void *data = NULL;
    uint64_t data_size = 0;
    if (!disk_file_read_simple(path, &data, &data_size, &memory_handoff)) {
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

void ram_fs_loader_create(const efi_context *efi_context, boot_info *boot_info) {
    boot_ram_fs *ram_fs = &boot_info->ram_fs;
    *ram_fs = (boot_ram_fs){0};

    disk_directory_for_each(directory_path, ram_fs_loader_count_file, ram_fs);
    ram_fs->files_capacity = ram_fs->files_num;
    ram_fs->files_num = 0;

    if (ram_fs->files_capacity == 0) {
        printer_print(u"RAM FS is empty.\r\n");
        return;
    }

    ram_fs->files = memory_allocate_heaped(&memory_handoff, ram_fs->files_capacity * sizeof(boot_file));
    if (ram_fs->files == NULL) {
        printer_print(u"Failed to allocate RAM FS file table.\r\n");
        cpu_hard_hlt();
    }
    memset(ram_fs->files, 0, ram_fs->files_capacity * sizeof(boot_file));

    disk_directory_for_each(directory_path, ram_fs_loader_load_file, ram_fs);
    printer_print(u"RAM FS loaded.\r\n");
}
void ram_fs_loader_destroy() {

}
