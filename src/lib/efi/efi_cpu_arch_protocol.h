//
// Created by nikita on 08.12.2026.
//

#ifndef SIMPLEOS_EFI_CPU_ARCH_PROTOCOL_H
#define SIMPLEOS_EFI_CPU_ARCH_PROTOCOL_H

#include <efi.h>
#include <efidebug.h>

static EFI_GUID EFI_CPU_ARCH_PROTOCOL_GUID = {.Data1 = 0x26baccb1, .Data2 = 0x6f42, .Data3 = 0x11d4, .Data4 = { 0xbc, 0xe7, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81 }};
typedef INTN EFI_EXCEPTION_TYPE;
typedef struct EFI_CPU_ARCH_PROTOCOL EFI_CPU_ARCH_PROTOCOL;
typedef VOID (EFIAPI *EFI_CPU_INTERRUPT_HANDLER)(
    IN EFI_EXCEPTION_TYPE InterruptType,
    IN EFI_SYSTEM_CONTEXT SystemContext
);
typedef EFI_STATUS (EFIAPI *EFI_CPU_REGISTER_INTERRUPT_HANDLER)(
    IN EFI_CPU_ARCH_PROTOCOL *This,
    IN EFI_EXCEPTION_TYPE InterruptType,
    IN EFI_CPU_INTERRUPT_HANDLER InterruptHandler
);

struct EFI_CPU_ARCH_PROTOCOL {
    VOID *FlushDataCache;
    VOID *EnableInterrupt;
    VOID *DisableInterrupt;
    VOID *GetInterruptState;
    VOID *Init;
    EFI_CPU_REGISTER_INTERRUPT_HANDLER RegisterInterruptHandler;
    VOID *GetTimerValue;
    VOID *SetMemoryAttributes;
    UINT32 NumberOfTimers;
    UINT32 DmaBufferAlignment;
};


#define EFI_CRUSH_CALLBACKS_NUM 32

#endif //SIMPLEOS_EFI_CPU_ARCH_PROTOCOL_H
