//
// Created by nikita on 06.12.2026.
//

#include "filesystem_module.h"

#include <efi.h>

#include "../../core/engine.h"
#include "../../core/engine_context.h"


static void filesystem_module_on_create();
static void filesystem_module_on_destroy();
const struct module_vtable filesystem_module_vtable = {
    .name = "filesystem_module",
    .on_create = filesystem_module_on_create,
    .on_destroy = filesystem_module_on_destroy
};
struct filesystem_module {
    struct module base;
    bool ok;
    EFI_FILE_HANDLE root;
} filesystem_module;


static void filesystem_module_on_create() {
    const struct engine_context *context = engine_get_context();
    EFI_HANDLE image_handle = context->image_handle;
    const EFI_SYSTEM_TABLE *system_table = context->system_table;
    const EFI_BOOT_SERVICES *boot_services = system_table->BootServices;

    EFI_GUID loaded_image_guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
    EFI_LOADED_IMAGE_PROTOCOL *loaded_image;
    EFI_STATUS status = boot_services->HandleProtocol(image_handle, &loaded_image_guid, (void**)&loaded_image);
    if (EFI_ERROR(status)) {
        return;
    }

    EFI_GUID file_system_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *file_system = NULL;
    status = boot_services->HandleProtocol(loaded_image->DeviceHandle, &file_system_guid, (void**)&file_system);
    if (EFI_ERROR(status)) {
        return;
    }

    status = file_system->OpenVolume(file_system, &filesystem_module.root);
    if (EFI_ERROR(status)) {
        return;
    }

    filesystem_module.ok = true;
}
static void filesystem_module_on_destroy() {

}