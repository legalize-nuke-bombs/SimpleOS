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
#include "../../../lib/string.h"
#include "../../../core/version.h"

static void crash_handler_module_on_create();
static void crash_handler_module_on_destroy();
const struct module_vtable crash_handler_module_vtable = {
    .name = "crash_handler_module",
    .on_create = crash_handler_module_on_create,
    .on_destroy = crash_handler_module_on_destroy
};
struct crash_handler_module {
    // TODO Maybe using UEFI for setup crash handling is kinda bad
    struct module base;
    EFI_CPU_ARCH_PROTOCOL *cpu_arch;
    volatile bool double_fault;
} crash_handler_module;




static void EFIAPI crash_handler_handle_exception(EFI_EXCEPTION_TYPE exception_type, EFI_SYSTEM_CONTEXT system_context);



static void crash_handler_module_on_create() {
    return; // TODO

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
        crash_handler_module.cpu_arch->RegisterInterruptHandler(crash_handler_module.cpu_arch, i, crash_handler_handle_exception);
    }
}
static void crash_handler_module_on_destroy() {

}




static const char* cpu_exception_names[32] = {
    "#DE Divide Error",
    "#DB Debug Exception",
    "NMI Interrupt",
    "#BP Breakpoint",
    "#OF Overflow",
    "#BR BOUND Range Exceeded",
    "#UD Invalid Opcode",
    "#NM Device Not Available",
    "#DF Double Fault",
    "Coprocessor Segment Overrun",
    "#TS Invalid TSS",
    "#NP Segment Not Present",
    "#SS Stack-Segment Fault",
    "#GP General Protection Fault",
    "#PF Page Fault",
    "Reserved (15)",
    "#MF x87 FPU Floating-Point Error",
    "#AC Alignment Check",
    "#MC Machine Check",
    "#XM SIMD Floating-Point Exception",
    "#VE Virtualization Exception",
    "#CP Control Protection Exception",
    "Reserved (22)", "Reserved (23)", "Reserved (24)", "Reserved (25)",
    "Reserved (26)", "Reserved (27)",
    "#HV Hypervisor Injection Exception",
    "#VC VMM Communication Exception",
    "#SX Security Exception",
    "Reserved (31)"
};

static void EFIAPI crash_handler_handle_exception(EFI_EXCEPTION_TYPE exception_type, EFI_SYSTEM_CONTEXT system_context) {
    if (crash_handler_module.double_fault || exception_type == 8) { // Double fault
        time_hard_sleep();
        return;
    }
    crash_handler_module.double_fault = true;

    const EFI_SYSTEM_CONTEXT_X64 *ctx = system_context.SystemContextX64;
    const char *exc_name = (exception_type >= 0 && exception_type < 32)
        ? cpu_exception_names[exception_type]
        : "External Interrupt / Unknown";

    char buf[2048];
    uint64_t offset = snprintf(buf, sizeof(buf),
        "SimpleOS %s stopped due to unexpected error\n):\n\n\n"
        "Exception: %lld (0x%llX) - %s\n"
        "Error Code: 0x%llX\n\n"
        "RIP: 0x%llX   RFLAGS: 0x%llX\n"
        "RSP: 0x%llX   RBP: 0x%llX\n\n"
        "RAX: 0x%llX   RBX: 0x%llX   RCX: 0x%llX\n"
        "RDX: 0x%llX   RSI: 0x%llX   RDI: 0x%llX\n"
        "R8:  0x%llX   R9:  0x%llX   R10: 0x%llX\n"
        "R11: 0x%llX   R12: 0x%llX   R13: 0x%llX\n"
        "R14: 0x%llX   R15: 0x%llX\n\n"
        "CR0: 0x%llX   CR2: 0x%llX\n"
        "CR3: 0x%llX   CR4: 0x%llX\n"
        "CS: 0x%llX  SS: 0x%llX  DS: 0x%llX  ES: 0x%llX  FS: 0x%llX  GS: 0x%llX\n\n"
        "Stack Dump (from RSP):\n",
        VERSION_STR,
        (int64_t)exception_type, (uint64_t)exception_type, exc_name,
        (uint64_t)ctx->ExceptionData,
        (uint64_t)ctx->Rip, (uint64_t)ctx->Rflags,
        (uint64_t)ctx->Rsp, (uint64_t)ctx->Rbp,
        (uint64_t)ctx->Rax, (uint64_t)ctx->Rbx, (uint64_t)ctx->Rcx,
        (uint64_t)ctx->Rdx, (uint64_t)ctx->Rsi, (uint64_t)ctx->Rdi,
        (uint64_t)ctx->R8,  (uint64_t)ctx->R9,  (uint64_t)ctx->R10,
        (uint64_t)ctx->R11, (uint64_t)ctx->R12, (uint64_t)ctx->R13,
        (uint64_t)ctx->R14, (uint64_t)ctx->R15,
        (uint64_t)ctx->Cr0, (uint64_t)ctx->Cr2,
        (uint64_t)ctx->Cr3, (uint64_t)ctx->Cr4,
        (uint64_t)ctx->Cs,  (uint64_t)ctx->Ss,  (uint64_t)ctx->Ds,
        (uint64_t)ctx->Es,  (uint64_t)ctx->Fs,  (uint64_t)ctx->Gs
    );

    const uint64_t *stack = (const uint64_t *)ctx->Rsp;
    for (uint64_t i = 0; i < 8; i++) {
        const uint64_t written = snprintf(buf + offset, sizeof(buf) - offset,
            "  [RSP + 0x%llX]: 0x%llX\n",
            i * 8, stack[i]
        );
        if (offset + written >= sizeof(buf)) break;
        offset += written;
    }

    graphics_module_clear_screen(color_black);
    graphics_module_draw_debug_string(10, 10, buf, color_white);
    time_hard_sleep();
}

