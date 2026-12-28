//
// Created by nikita on 20.12.2026.
//

#include "initramfs_loader.h"
#include "modules/disk.h"
#include "modules/memory.h"
#include "modules/printer.h"
#include <shared/string.h>


typedef struct {
    boot_initramfs initramfs;
    uint64_t files_capacity;
    bool failed;
} initramfs_loader_context;


static bool initramfs_loader_file_name_from_info(const EFI_FILE_INFO *file_info, char *name);
static bool initramfs_loader_count_file(const EFI_FILE_INFO *file_info, void *user);
static bool initramfs_loader_load_file(const EFI_FILE_INFO *file_info, void *user);


bool initramfs_loader_execute(boot_initramfs *initramfs) {
    *initramfs = (boot_initramfs){0};
    initramfs_loader_context context = {0};

    EFI_STATUS status = disk_directory_for_each(initramfs_loader_count_file, &context);
    if (EFI_ERROR(status)) {
        printer_print("Boot failed: failed to list initramfs files, status=0x");
        printer_print_hex(status);
        printer_println(".");
        return false;
    }

    context.files_capacity = context.initramfs.files_num;
    if (context.files_capacity == 0) {
        return true;
    }
    if (context.files_capacity > UINT64_MAX / sizeof(boot_initramfs_file)) {
        printer_println("Boot failed: too many initramfs files.");
        return false;
    }

    context.initramfs.files = memory_allocate_heaped(&memory_handoff, context.files_capacity * sizeof(boot_initramfs_file));
    if (context.initramfs.files == NULL) {
        printer_println("Boot failed: out of memory for the initramfs file table.");
        return false;
    }
    context.initramfs.files_num = 0;

    status = disk_directory_for_each(initramfs_loader_load_file, &context);
    if (EFI_ERROR(status)) {
        if (!context.failed) {
            printer_print("Boot failed: failed while loading initramfs files, status=0x");
            printer_print_hex(status);
            printer_println(".");
        }
        context.failed = true;
    }
    else if (!context.failed && context.initramfs.files_num != context.files_capacity) {
        printer_println("Boot failed: initramfs directory changed between passes.");
        context.failed = true;
    }
    if (context.failed) {
        initramfs_loader_cleanup(&context.initramfs);
        return false;
    }

    *initramfs = context.initramfs;
    return true;
}
void initramfs_loader_cleanup(boot_initramfs *initramfs) {
    if (initramfs == NULL) {
        return;
    }
    if (initramfs->files != NULL) {
        for (uint64_t i = 0; i < initramfs->files_num; i++) {
            boot_initramfs_file *file = &initramfs->files[i];
            if (file->data != NULL) {
                memory_free_heaped(&memory_handoff, (void*)file->data);
            }
            if (file->name != NULL) {
                memory_free_heaped(&memory_handoff, (void*)file->name);
            }
        }
        memory_free_heaped(&memory_handoff, initramfs->files);
    }
    *initramfs = (boot_initramfs){0};
}


static bool initramfs_loader_file_name_from_info(const EFI_FILE_INFO *file_info, char *name) {
    if (file_info->Attribute & EFI_FILE_DIRECTORY) {
        return false;
    }
    if (!string16_to_ascii(file_info->FileName, name, DISK_FILE_NAME_CAPACITY)) {
        return false;
    }
    return strcmp_case_soft(name, "BOOTX64.EFI") != 0;
}
static bool initramfs_loader_count_file(const EFI_FILE_INFO *file_info, void *user) {
    initramfs_loader_context *context = user;
    char file_name[DISK_FILE_NAME_CAPACITY];
    if (!initramfs_loader_file_name_from_info(file_info, file_name)) {
        return true;
    }
    context->initramfs.files_num++;
    return true;
}
static bool initramfs_loader_load_file(const EFI_FILE_INFO *file_info, void *user) {
    initramfs_loader_context *context = user;
    if (context->failed) {
        return false;
    }

    char file_name[DISK_FILE_NAME_CAPACITY];
    if (!initramfs_loader_file_name_from_info(file_info, file_name)) {
        return true;
    }
    if (context->initramfs.files_num >= context->files_capacity) {
        printer_print("Boot failed: new initramfs file appeared between passes: ");
        printer_println(file_name);
        context->failed = true;
        return false;
    }

    char *stored_name = memory_allocate_heaped(&memory_handoff, strlen(file_name) + 1);
    if (stored_name == NULL) {
        printer_print("Boot failed: out of memory for initramfs file name: ");
        printer_println(file_name);
        context->failed = true;
        return false;
    }
    stpcpy(stored_name, file_name);

    void *data = NULL;
    uint64_t data_size = 0;
    if (!disk_file_read_alloc(file_info->FileName, &data, &data_size, &memory_handoff)) {
        context->initramfs.files[context->initramfs.files_num] = (boot_initramfs_file){
            .name = stored_name,
            .data = data,
            .size = data_size,
        };
        context->initramfs.files_num++;
        printer_print("Boot failed: failed to read initramfs file: ");
        printer_println(file_name);
        context->failed = true;
        return false;
    }

    context->initramfs.files[context->initramfs.files_num] = (boot_initramfs_file){
        .name = stored_name,
        .data = data,
        .size = data_size,
    };
    context->initramfs.files_num++;
    return true;
}
