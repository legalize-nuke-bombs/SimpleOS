//
// Created by nikita on 20.12.2026.
//

#include "disk.h"
#include <shared/cpu.h>
#include "memory.h"
#include "printer.h"
#include <shared/string.h>


#define DISK_PATH_SIZE 512

static char16_t disk_boot_directory[] = u"\\EFI\\BOOT";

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


static bool disk_file_name_is_valid(const char16_t *file_name) {
    if (file_name == NULL) {
        return false;
    }
    if (string16_equals_ascii(file_name, ".") || string16_equals_ascii(file_name, "..")) {
        return false;
    }
    for (uint64_t i = 0; i < DISK_FILE_NAME_SIZE; i++) {
        const char16_t c = file_name[i];
        if (c == u'\0') {
            return i > 0;
        }
        if (c == u'\\' || c == u'/') {
            return false;
        }
    }
    return false;
}


static bool disk_build_file_path(const char16_t *file_name, char16_t *output) {
    uint64_t offset = 0;
    for (uint64_t i = 0; disk_boot_directory[i] != u'\0'; i++) {
        if (offset + 1 >= DISK_PATH_SIZE) {
            return false;
        }
        output[offset++] = disk_boot_directory[i];
    }
    if (offset + 1 >= DISK_PATH_SIZE) {
        return false;
    }
    output[offset++] = u'\\';

    for (uint64_t i = 0; ; i++) {
        if (offset >= DISK_PATH_SIZE) {
            return false;
        }
        const char16_t c = file_name[i];
        output[offset++] = c;
        if (c == u'\0') {
            return true;
        }
    }
}


static EFI_FILE_HANDLE disk_open_file(const char16_t *file_name, const uint64_t mode) {
    if (!disk_file_name_is_valid(file_name)) {
        return NULL;
    }

    char16_t path[DISK_PATH_SIZE];
    if (!disk_build_file_path(file_name, path)) {
        return NULL;
    }

    EFI_FILE_HANDLE file = NULL;
    const EFI_STATUS status = disk.root->Open(disk.root, &file, path, mode, 0);
    if (EFI_ERROR(status) || file == NULL) {
        return NULL;
    }
    return file;
}


static bool disk_file_is_regular(EFI_FILE_HANDLE file) {
    union {
        EFI_FILE_INFO info;
        uint8_t bytes[4096];
    } buffer;
    EFI_GUID info_guid = EFI_FILE_INFO_ID;
    UINTN info_size = sizeof(buffer);
    const EFI_STATUS status = file->GetInfo(file, &info_guid, &info_size, buffer.bytes);
    return !EFI_ERROR(status) && (buffer.info.Attribute & EFI_FILE_DIRECTORY) == 0;
}


EFI_STATUS disk_directory_for_each(disk_directory_handler file_handler, void *user) {
    if (file_handler == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    EFI_FILE_HANDLE directory = NULL;

    EFI_STATUS status = disk.root->Open(
        disk.root,
        &directory,
        disk_boot_directory,
        EFI_FILE_MODE_READ,
        0
    );
    if (EFI_ERROR(status)) {
        return status;
    }
    if (directory == NULL) {
        return EFI_DEVICE_ERROR;
    }

    union {
        EFI_FILE_INFO info;
        uint8_t bytes[4096];
    } buffer;

    while (true) {
        UINTN result_size = sizeof(buffer);
        status = directory->Read(directory, &result_size, buffer.bytes);
        if (EFI_ERROR(status)) {
            break;
        }
        if (result_size == 0) {
            status = EFI_SUCCESS;
            break;
        }
        const EFI_FILE_INFO *file_info = &buffer.info;
        if (result_size < SIZE_OF_EFI_FILE_INFO || file_info->Size < SIZE_OF_EFI_FILE_INFO ||
            file_info->Size > result_size) {
            status = EFI_DEVICE_ERROR;
            break;
        }
        file_handler(file_info, user);
    }

    directory->Close(directory);
    return status;
}

bool disk_file_read_simple(const char16_t *file_name, void **data, uint64_t *size, memory_scope *scope) {
    if (data == NULL || size == NULL || scope == NULL) {
        return false;
    }
    *data = NULL;
    *size = 0;

    EFI_FILE_HANDLE file = disk_open_file(file_name, EFI_FILE_MODE_READ);
    if (file == NULL) {
        return false;
    }

    EFI_STATUS status = file->SetPosition(file, 0xFFFFFFFFFFFFFFFFULL);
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


bool disk_file_write_simple(const char16_t *file_name, const void *data, const uint64_t size) {
    if (data == NULL && size != 0) {
        return false;
    }

    EFI_FILE_HANDLE file = disk_open_file(file_name, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE);
    if (file != NULL) {
        if (!disk_file_is_regular(file)) {
            file->Close(file);
            return false;
        }
        const EFI_STATUS status = file->Delete(file);
        if (EFI_ERROR(status)) {
            file->Close(file);
            return false;
        }
    }

    file = disk_open_file(
        file_name,
        EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE
    );
    if (file == NULL) {
        return false;
    }

    EFI_STATUS status = file->SetPosition(file, 0);
    UINTN written = size;
    if (!EFI_ERROR(status) && size > 0) {
        status = file->Write(file, &written, (void*)data);
    }
    if (!EFI_ERROR(status) && written != size) {
        status = EFI_DEVICE_ERROR;
    }
    if (!EFI_ERROR(status)) {
        status = file->Flush(file);
    }
    file->Close(file);
    return !EFI_ERROR(status);
}


bool disk_file_copy(const char16_t *source_file_name, const char16_t *destination_file_name) {
    void *data = NULL;
    uint64_t size = 0;
    if (!disk_file_read_simple(source_file_name, &data, &size, &memory_loader)) {
        return false;
    }

    const bool copied = disk_file_write_simple(destination_file_name, data, size);
    const bool released = data == NULL || memory_free_heaped(&memory_loader, data);
    return copied && released;
}


bool disk_file_rename(const char16_t *source_file_name, const char16_t *destination_file_name) {
    if (!disk_file_name_is_valid(destination_file_name)) {
        return false;
    }

    EFI_FILE_HANDLE file = disk_open_file(source_file_name, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE);
    if (file == NULL) {
        return false;
    }

    union {
        EFI_FILE_INFO info;
        uint8_t bytes[4096];
    } buffer;
    EFI_GUID info_guid = EFI_FILE_INFO_ID;
    UINTN info_size = sizeof(buffer);
    EFI_STATUS status = file->GetInfo(file, &info_guid, &info_size, buffer.bytes);
    if (EFI_ERROR(status) || (buffer.info.Attribute & EFI_FILE_DIRECTORY) != 0) {
        file->Close(file);
        return false;
    }
    if (!disk_build_file_path(destination_file_name, buffer.info.FileName)) {
        file->Close(file);
        return false;
    }

    uint64_t file_name_length = 0;
    while (buffer.info.FileName[file_name_length] != u'\0') {
        file_name_length++;
    }
    buffer.info.Size = SIZE_OF_EFI_FILE_INFO + (file_name_length + 1) * sizeof(char16_t);
    status = file->SetInfo(file, &info_guid, (UINTN)buffer.info.Size, buffer.bytes);
    if (!EFI_ERROR(status)) {
        status = file->Flush(file);
    }
    file->Close(file);
    return !EFI_ERROR(status);
}


bool disk_file_touch(const char16_t *file_name) {
    EFI_FILE_HANDLE file = disk_open_file(
        file_name,
        EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE
    );
    if (file == NULL) {
        return false;
    }

    EFI_STATUS status = EFI_UNSUPPORTED;
    if (disk_file_is_regular(file)) {
        status = file->Flush(file);
    }
    file->Close(file);
    return !EFI_ERROR(status);
}


bool disk_file_delete(const char16_t *file_name) {
    EFI_FILE_HANDLE file = disk_open_file(file_name, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE);
    if (file == NULL) {
        return false;
    }
    if (!disk_file_is_regular(file)) {
        file->Close(file);
        return false;
    }

    const EFI_STATUS status = file->Delete(file);
    return !EFI_ERROR(status);
}
