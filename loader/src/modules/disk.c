//
// Created by nikita on 20.12.2026.
//

#include "disk.h"
#include <shared/cpu.h>
#include "memory.h"
#include "printer.h"


static struct {
    EFI_FILE_HANDLE root;
} disk;

static void disk_creation_error() {
    printer_println("Failed to create disk. Kernel can not be loaded.");
    printer_flush();
    cpu_hard_hlt();
}

void disk_create(const efi_context *efi_context) {
    const EFI_HANDLE image_handle = efi_context->image_handle;
    const EFI_BOOT_SERVICES *boot_services = efi_context->system_table->BootServices;

    EFI_GUID loaded_image_guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
    EFI_LOADED_IMAGE_PROTOCOL *loaded_image = NULL;

    EFI_STATUS status = boot_services->HandleProtocol(
        image_handle,
        &loaded_image_guid,
        (void**)&loaded_image
    );
    if (EFI_ERROR(status)) {
        return disk_creation_error();
    }

    EFI_GUID file_system_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *file_system = NULL;

    status = boot_services->HandleProtocol(
        loaded_image->DeviceHandle,
        &file_system_guid,
        (void**)&file_system
    );
    if (EFI_ERROR(status)) {
        return disk_creation_error();
    }

    status = file_system->OpenVolume(file_system, &disk.root);
    if (EFI_ERROR(status) || disk.root == NULL) {
        return disk_creation_error();
    }
}
void disk_destroy() {
    if (disk.root != NULL) {
        disk.root->Close(disk.root);
        disk.root = NULL;
    }
}


void disk_directory_for_each(char16_t *path, disk_directory_handler file_handler, void *user) {
    if (path == NULL || file_handler == NULL) {
        return;
    }
    EFI_FILE_HANDLE directory = NULL;

    EFI_STATUS status = disk.root->Open(
        disk.root,
        &directory,
        path,
        EFI_FILE_MODE_READ,
        0
    );
    if (EFI_ERROR(status)) {
        return;
    }

    union {
        EFI_FILE_INFO info;
        uint8_t bytes[4096];
    } buffer;

    while (true) {
        UINTN result_size = sizeof(buffer);
        status = directory->Read(directory, &result_size, buffer.bytes);
        if (EFI_ERROR(status) || result_size == 0) {
            break;
        }
        const EFI_FILE_INFO *file_info = &buffer.info;
        if (file_info->Size == 0 || file_info->Size > result_size) {
            break;
        }
        file_handler(file_info, user);
    }

    directory->Close(directory);
}

bool disk_file_read_simple(char16_t *path, void **data, uint64_t *size, memory_scope *scope) {
    if (path == NULL || data == NULL || size == NULL || scope == NULL) {
        return false;
    }
    *data = NULL;
    *size = 0;

    EFI_FILE_HANDLE file = NULL;
    EFI_STATUS status = disk.root->Open(
        disk.root,
        &file,
        path,
        EFI_FILE_MODE_READ,
        0
    );
    if (EFI_ERROR(status)) {
        return false;
    }

    status = file->SetPosition(file, 0xFFFFFFFFFFFFFFFFULL);
    if (!EFI_ERROR(status)) {
        status = file->GetPosition(file, size);
    }
    if (!EFI_ERROR(status)) {
        status = file->SetPosition(file, 0);
    }
    if (EFI_ERROR(status)) {
        file->Close(file);
        *size = 0;
        return false;
    }

    *data = memory_allocate_heaped(scope, *size);
    if (*data == NULL && *size) {
        file->Close(file);
        *size = 0;
        return false;
    }

    UINTN read_size = *size;
    status = file->Read(file, &read_size, *data);
    file->Close(file);

    if (EFI_ERROR(status) || *size != read_size) {
        memory_free_heaped(scope, *data);
        *data = NULL;
        *size = 0;
        return false;
    }
    return true;
}
