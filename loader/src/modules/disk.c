//
// Created by nikita on 20.12.2026.
//

#include "disk.h"
#include <shared/string.h>


#define DISK_FILE_INFO_CAPACITY 4096
#define DISK_COPY_BUFFER_CAPACITY (16 * 1024)


typedef union disk_file_info_buffer {
    EFI_FILE_INFO info;
    uint8_t bytes[DISK_FILE_INFO_CAPACITY];
} disk_file_info_buffer;


static const char16_t disk_boot_directory[] = u"\\EFI\\BOOT";

static struct {
    EFI_FILE_HANDLE root;
    EFI_FILE_HANDLE boot_directory;
} disk;


static EFI_STATUS disk_open_file(const char16_t *file_name, uint64_t mode, EFI_FILE_HANDLE *file);
static EFI_STATUS disk_file_open_for_write(const char16_t *file_name, EFI_FILE_HANDLE *file);
static EFI_STATUS disk_file_get_info(EFI_FILE_HANDLE file, disk_file_info_buffer *buffer);
static EFI_STATUS disk_file_get_regular_info(EFI_FILE_HANDLE file, disk_file_info_buffer *buffer);
static EFI_STATUS disk_file_prepare_write(EFI_FILE_HANDLE file);
static EFI_STATUS disk_file_write_all(EFI_FILE_HANDLE file, const void *data, uint64_t size);
static bool disk_file_info_is_valid(const EFI_FILE_INFO *file_info, uint64_t result_size);
static bool disk_file_name_is_valid(const char16_t *file_name);


EFI_STATUS disk_create(const efi_context *efi_context) {
    if (disk.root || disk.boot_directory) {
        return EFI_ALREADY_STARTED;
    }

    const EFI_HANDLE image_handle = efi_context->image_handle;
    const EFI_BOOT_SERVICES *boot_services = efi_context->system_table->BootServices;

    EFI_GUID loaded_image_guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
    EFI_LOADED_IMAGE_PROTOCOL *loaded_image = nullptr;
    EFI_STATUS status = boot_services->OpenProtocol(
        image_handle,
        &loaded_image_guid,
        (void**)&loaded_image,
        image_handle,
        nullptr,
        EFI_OPEN_PROTOCOL_GET_PROTOCOL
    );
    if (EFI_ERROR(status)) {
        return status;
    }
    if (loaded_image == nullptr) {
        return EFI_DEVICE_ERROR;
    }

    EFI_GUID file_system_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *file_system = nullptr;
    status = boot_services->OpenProtocol(
        loaded_image->DeviceHandle,
        &file_system_guid,
        (void**)&file_system,
        image_handle,
        nullptr,
        EFI_OPEN_PROTOCOL_GET_PROTOCOL
    );
    if (EFI_ERROR(status)) {
        return status;
    }
    if (file_system == nullptr) {
        return EFI_DEVICE_ERROR;
    }

    status = file_system->OpenVolume(file_system, &disk.root);
    if (EFI_ERROR(status)) {
        disk.root = nullptr;
        return status;
    }
    if (disk.root == nullptr) {
        return EFI_DEVICE_ERROR;
    }

    status = disk.root->Open(
        disk.root,
        &disk.boot_directory,
        (char16_t*)disk_boot_directory,
        EFI_FILE_MODE_READ,
        0
    );
    if (EFI_ERROR(status)) {
        disk.boot_directory = nullptr;
        disk_destroy();
        return status;
    }
    if (disk.boot_directory == nullptr) {
        disk_destroy();
        return EFI_DEVICE_ERROR;
    }
    return EFI_SUCCESS;
}
void disk_destroy() {
    if (disk.boot_directory) {
        disk.boot_directory->Close(disk.boot_directory);
        disk.boot_directory = nullptr;
    }
    if (disk.root) {
        disk.root->Close(disk.root);
        disk.root = nullptr;
    }
}


EFI_STATUS disk_directory_for_each(disk_directory_handler file_handler, void *user) {
    if (file_handler == nullptr) {
        return EFI_INVALID_PARAMETER;
    }
    if (disk.root == nullptr || disk.boot_directory == nullptr) {
        return EFI_NOT_STARTED;
    }

    EFI_FILE_HANDLE directory = nullptr;
    EFI_STATUS status = disk.root->Open(
        disk.root,
        &directory,
        (char16_t*)disk_boot_directory,
        EFI_FILE_MODE_READ,
        0
    );
    if (EFI_ERROR(status)) {
        return status;
    }
    if (directory == nullptr) {
        return EFI_DEVICE_ERROR;
    }

    disk_file_info_buffer buffer;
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
        if (result_size > sizeof(buffer) || !disk_file_info_is_valid(&buffer.info, result_size)) {
            status = EFI_VOLUME_CORRUPTED;
            break;
        }
        if (string16_equals_ascii(buffer.info.FileName, ".") ||
            string16_equals_ascii(buffer.info.FileName, "..")) {
            continue;
        }
        if (!file_handler(&buffer.info, user)) {
            status = EFI_ABORTED;
            break;
        }
    }

    directory->Close(directory);
    return status;
}


EFI_STATUS disk_file_get_size(const char16_t *file_name, uint64_t *size) {
    if (size == nullptr) {
        return EFI_INVALID_PARAMETER;
    }
    *size = 0;

    EFI_FILE_HANDLE file = nullptr;
    EFI_STATUS status = disk_open_file(file_name, EFI_FILE_MODE_READ, &file);
    if (EFI_ERROR(status)) {
        return status;
    }

    disk_file_info_buffer buffer;
    status = disk_file_get_regular_info(file, &buffer);
    if (!EFI_ERROR(status)) {
        *size = buffer.info.FileSize;
    }
    file->Close(file);
    return status;
}
EFI_STATUS disk_file_read(const char16_t *file_name, void *buffer, const uint64_t capacity, uint64_t *size) {
    if (size == nullptr || (buffer == nullptr && capacity > 0)) {
        return EFI_INVALID_PARAMETER;
    }
    *size = 0;

    EFI_FILE_HANDLE file = nullptr;
    EFI_STATUS status = disk_open_file(file_name, EFI_FILE_MODE_READ, &file);
    if (EFI_ERROR(status)) {
        return status;
    }

    disk_file_info_buffer info;
    status = disk_file_get_regular_info(file, &info);
    if (EFI_ERROR(status)) {
        file->Close(file);
        return status;
    }

    const uint64_t file_size = info.info.FileSize;
    *size = file_size;
    if (file_size > capacity) {
        file->Close(file);
        return EFI_BUFFER_TOO_SMALL;
    }
    if (file_size == 0) {
        file->Close(file);
        return EFI_SUCCESS;
    }

    UINTN read_size = file_size;
    status = file->Read(file, &read_size, buffer);
    file->Close(file);
    *size = read_size;
    if (EFI_ERROR(status)) {
        return status;
    }
    return read_size == file_size ? EFI_SUCCESS : EFI_DEVICE_ERROR;
}


EFI_STATUS disk_file_write(const char16_t *file_name, const void *data, const uint64_t size) {
    if (data == nullptr && size) {
        return EFI_INVALID_PARAMETER;
    }

    EFI_FILE_HANDLE file = nullptr;
    EFI_STATUS status = disk_file_open_for_write(file_name, &file);
    if (EFI_ERROR(status)) {
        return status;
    }

    status = disk_file_prepare_write(file);
    if (!EFI_ERROR(status)) {
        status = disk_file_write_all(file, data, size);
    }
    if (!EFI_ERROR(status)) {
        status = file->Flush(file);
    }
    file->Close(file);
    return status;
}


EFI_STATUS disk_file_copy(const char16_t *source_file_name, const char16_t *destination_file_name) {
    char source_ascii[DISK_FILE_NAME_CAPACITY];
    char destination_ascii[DISK_FILE_NAME_CAPACITY];
    if (!string16_to_ascii(source_file_name, source_ascii, sizeof(source_ascii)) ||
        !string16_to_ascii(destination_file_name, destination_ascii, sizeof(destination_ascii))) {
        return EFI_INVALID_PARAMETER;
    }
    if (strcmp_case_soft(source_ascii, destination_ascii) == 0) {
        return EFI_SUCCESS;
    }

    EFI_FILE_HANDLE source = nullptr;
    EFI_STATUS status = disk_open_file(source_file_name, EFI_FILE_MODE_READ, &source);
    if (EFI_ERROR(status)) {
        return status;
    }

    disk_file_info_buffer info;
    status = disk_file_get_regular_info(source, &info);
    if (EFI_ERROR(status)) {
        source->Close(source);
        return status;
    }

    EFI_FILE_HANDLE destination = nullptr;
    status = disk_file_open_for_write(destination_file_name, &destination);
    if (EFI_ERROR(status)) {
        source->Close(source);
        return status;
    }

    status = disk_file_prepare_write(destination);
    uint8_t buffer[DISK_COPY_BUFFER_CAPACITY];
    while (!EFI_ERROR(status)) {
        UINTN read_size = sizeof(buffer);
        status = source->Read(source, &read_size, buffer);
        if (EFI_ERROR(status) || read_size == 0) {
            break;
        }
        status = disk_file_write_all(destination, buffer, read_size);
    }
    if (!EFI_ERROR(status)) {
        status = destination->Flush(destination);
    }

    destination->Close(destination);
    source->Close(source);
    return status;
}


EFI_STATUS disk_file_rename(const char16_t *source_file_name, const char16_t *destination_file_name) {
    if (!disk_file_name_is_valid(destination_file_name)) {
        return EFI_INVALID_PARAMETER;
    }

    EFI_FILE_HANDLE file = nullptr;
    EFI_STATUS status = disk_open_file(source_file_name, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, &file);
    if (EFI_ERROR(status)) {
        return status;
    }

    disk_file_info_buffer buffer;
    status = disk_file_get_regular_info(file, &buffer);
    if (EFI_ERROR(status)) {
        file->Close(file);
        return status;
    }

    uint64_t name_size = 0;
    while (true) {
        const char16_t c = destination_file_name[name_size];
        buffer.info.FileName[name_size++] = c;
        if (c == u'\0') {
            break;
        }
    }
    buffer.info.Size = SIZE_OF_EFI_FILE_INFO + name_size * sizeof(char16_t);

    status = file->SetInfo(file, &(EFI_GUID)EFI_FILE_INFO_ID, (UINTN)buffer.info.Size, buffer.bytes);
    if (!EFI_ERROR(status)) {
        status = file->Flush(file);
    }
    file->Close(file);
    return status;
}


EFI_STATUS disk_file_create_empty(const char16_t *file_name) {
    EFI_FILE_HANDLE file = nullptr;
    EFI_STATUS status = disk_file_open_for_write(file_name, &file);
    if (EFI_ERROR(status)) {
        return status;
    }

    disk_file_info_buffer buffer;
    status = disk_file_get_regular_info(file, &buffer);
    if (!EFI_ERROR(status)) {
        status = file->Flush(file);
    }
    file->Close(file);
    return status;
}


EFI_STATUS disk_file_delete(const char16_t *file_name) {
    EFI_FILE_HANDLE file = nullptr;
    EFI_STATUS status = disk_open_file(file_name, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, &file);
    if (EFI_ERROR(status)) {
        return status;
    }

    disk_file_info_buffer buffer;
    status = disk_file_get_regular_info(file, &buffer);
    if (EFI_ERROR(status)) {
        file->Close(file);
        return status;
    }

    return file->Delete(file);
}


static EFI_STATUS disk_open_file(const char16_t *file_name, const uint64_t mode, EFI_FILE_HANDLE *file) {
    if (file == nullptr) {
        return EFI_INVALID_PARAMETER;
    }
    *file = nullptr;
    if (disk.boot_directory == nullptr) {
        return EFI_NOT_STARTED;
    }
    if (!disk_file_name_is_valid(file_name)) {
        return EFI_INVALID_PARAMETER;
    }

    const EFI_STATUS status = disk.boot_directory->Open(
        disk.boot_directory,
        file,
        (char16_t*)file_name,
        mode,
        0
    );
    if (!EFI_ERROR(status) && *file == nullptr) {
        return EFI_DEVICE_ERROR;
    }
    return status;
}
static EFI_STATUS disk_file_open_for_write(const char16_t *file_name, EFI_FILE_HANDLE *file) {
    const EFI_STATUS status = disk_open_file(file_name, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, file);
    if (!EFI_ERROR(status)) {
        return status;
    }
    return disk_open_file(file_name, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, file);
}
static EFI_STATUS disk_file_get_info(EFI_FILE_HANDLE file, disk_file_info_buffer *buffer) {
    EFI_GUID info_guid = EFI_FILE_INFO_ID;
    UINTN info_size = sizeof(*buffer);
    const EFI_STATUS status = file->GetInfo(file, &info_guid, &info_size, buffer->bytes);
    if (EFI_ERROR(status)) {
        return status;
    }
    if (info_size > sizeof(*buffer) || !disk_file_info_is_valid(&buffer->info, info_size)) {
        return EFI_VOLUME_CORRUPTED;
    }
    return EFI_SUCCESS;
}
static EFI_STATUS disk_file_get_regular_info(EFI_FILE_HANDLE file, disk_file_info_buffer *buffer) {
    const EFI_STATUS status = disk_file_get_info(file, buffer);
    if (EFI_ERROR(status)) {
        return status;
    }
    if (buffer->info.Attribute & EFI_FILE_DIRECTORY) {
        return EFI_UNSUPPORTED;
    }
    return EFI_SUCCESS;
}
static EFI_STATUS disk_file_prepare_write(EFI_FILE_HANDLE file) {
    disk_file_info_buffer buffer;
    EFI_STATUS status = disk_file_get_regular_info(file, &buffer);
    if (EFI_ERROR(status)) {
        return status;
    }

    buffer.info.FileSize = 0;
    status = file->SetInfo(file, &(EFI_GUID)EFI_FILE_INFO_ID, (UINTN)buffer.info.Size, buffer.bytes);
    if (EFI_ERROR(status)) {
        return status;
    }
    return file->SetPosition(file, 0);
}
static EFI_STATUS disk_file_write_all(EFI_FILE_HANDLE file, const void *data, const uint64_t size) {
    if (size == 0) {
        return EFI_SUCCESS;
    }

    UINTN written = size;
    const EFI_STATUS status = file->Write(file, &written, (void*)data);
    if (EFI_ERROR(status)) {
        return status;
    }
    return written == size ? EFI_SUCCESS : EFI_DEVICE_ERROR;
}
static bool disk_file_info_is_valid(const EFI_FILE_INFO *file_info, const uint64_t result_size) {
    if (file_info->Size < SIZE_OF_EFI_FILE_INFO + sizeof(char16_t) ||
        file_info->Size > result_size) {
        return false;
    }

    const uint64_t name_size = file_info->Size - SIZE_OF_EFI_FILE_INFO;
    if (name_size % sizeof(char16_t) > 0) {
        return false;
    }
    const uint64_t name_capacity = name_size / sizeof(char16_t);
    if (file_info->FileName[name_capacity - 1] != u'\0') {
        return false;
    }
    for (uint64_t i = 0; i + 1 < name_capacity; i++) {
        if (file_info->FileName[i] == u'\0') {
            return false;
        }
    }
    return true;
}
static bool disk_file_name_is_valid(const char16_t *file_name) {
    if (file_name == nullptr) {
        return false;
    }

    for (uint64_t i = 0; i < DISK_FILE_NAME_CAPACITY; i++) {
        const char16_t c = file_name[i];
        if (c == u'\0') {
            return i > 0 && file_name[0] != u' ' && file_name[i - 1] != u' ' && file_name[i - 1] != u'.';
        }
        if (c < u' ' || c == u'"' || c == u'*' || c == u'/' || c == u':' ||
            c == u'<' || c == u'>' || c == u'?' || c == u'\\' || c == u'|') {
            return false;
        }
    }
    return false;
}
