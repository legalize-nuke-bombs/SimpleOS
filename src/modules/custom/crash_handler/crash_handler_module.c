//
// Created by nikita on 08.12.2026.
//

#include "crash_handler_module.h"

#include "../graphics_module/graphics_module.h"
#include "../../../lib/efi/efi_cpu_arch_protocol.h"
#include "../../../core/engine.h"
#include "../../../core/engine_context.h"
#include "../../../lib/colors.h"
#include "../../../lib/time.h"

static void crush_handler_module_on_create();
static void crush_handler_module_on_destroy();
const struct module_vtable crash_handler_module_vtable = {
    .name = "crash_handler",
    .on_create = crush_handler_module_on_create,
    .on_destroy = crush_handler_module_on_destroy
};
struct crush_handler_module {
    struct module base;
    EFI_CPU_ARCH_PROTOCOL *cpu_arch;
} crash_handler_module;




static void EFIAPI crush_handler_handle_exception(EFI_EXCEPTION_TYPE exception_type, EFI_SYSTEM_CONTEXT system_context);



static void crush_handler_module_on_create() {
    const struct engine_context* engine_context = engine_get_context();
    const EFI_SYSTEM_TABLE *system_table = engine_context->system_table;
    const EFI_BOOT_SERVICES *boot_services = system_table->BootServices;
    crash_handler_module.cpu_arch = NULL;
    const EFI_STATUS status = boot_services->LocateProtocol(
        &EFI_CPU_ARCH_PROTOCOL_GUID,
        NULL,
        (VOID **)&crash_handler_module.cpu_arch
    );
    if (EFI_ERROR(status) || crash_handler_module.cpu_arch == NULL) {
        crash_handler_module.cpu_arch = NULL;
        return;
    }
    for (EFI_EXCEPTION_TYPE i = 0; i < EFI_CRASH_CALLBACKS_NUM; i++) {
        crash_handler_module.cpu_arch->RegisterInterruptHandler(crash_handler_module.cpu_arch, i, NULL);
        crash_handler_module.cpu_arch->RegisterInterruptHandler(crash_handler_module.cpu_arch, i, crush_handler_handle_exception);
    }
}
static void crush_handler_module_on_destroy() {
    if (crash_handler_module.cpu_arch == NULL) {
        return;
    }
    for (EFI_EXCEPTION_TYPE i = 0; i < EFI_CRASH_CALLBACKS_NUM; i++) {
        crash_handler_module.cpu_arch->RegisterInterruptHandler(crash_handler_module.cpu_arch, i, NULL);
    }
}




static void EFIAPI crush_handler_handle_exception(EFI_EXCEPTION_TYPE exception_type, EFI_SYSTEM_CONTEXT system_context) {
    graphics_module_clear_screen(color_black);
    graphics_module_draw_debug_string(10, 10, "SimpleOS stopped due to unexpected error\n):", color_white);
    time_sleep_forever();
}