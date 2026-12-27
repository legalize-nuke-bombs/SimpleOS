#include "tsc.h"


#define TSC_CALIBRATION_SECONDS 2
#define TSC_CALIBRATION_MAX_POLLS 10000000


typedef struct efi_cpu_arch_protocol efi_cpu_arch_protocol;
typedef EFI_STATUS (EFIAPI *efi_cpu_get_timer_value)(
    efi_cpu_arch_protocol *this,
    uint32_t timer_index,
    uint64_t *timer_value,
    uint64_t *timer_period
);
struct efi_cpu_arch_protocol {
    void *flush_data_cache;
    void *enable_interrupt;
    void *disable_interrupt;
    void *get_interrupt_state;
    void *init;
    void *register_interrupt_handler;
    efi_cpu_get_timer_value get_timer_value;
};


static bool tsc_wait_next_second(const efi_context *efi_context, efi_cpu_arch_protocol *cpu_arch, EFI_TIME *previous, uint64_t *timer_value);


uint64_t tsc_measure_frequency(const efi_context *efi_context) {
    EFI_GUID cpu_arch_guid = {0x26baccb1, 0x6f42, 0x11d4, {0xbc, 0xe7, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81}};
    efi_cpu_arch_protocol *cpu_arch = NULL;
    const EFI_STATUS locate_status = efi_context->system_table->BootServices->LocateProtocol(
        &cpu_arch_guid,
        NULL,
        (void **)&cpu_arch
    );
    if (EFI_ERROR(locate_status) || cpu_arch == NULL || cpu_arch->get_timer_value == NULL) {
        return 0;
    }

    EFI_TIME current;
    const EFI_STATUS time_status = efi_context->system_table->RuntimeServices->GetTime(&current, NULL);
    if (EFI_ERROR(time_status)) {
        return 0;
    }

    uint64_t start;
    if (!tsc_wait_next_second(efi_context, cpu_arch, &current, &start)) {
        return 0;
    }

    uint64_t end = start;
    for (uint32_t i = 0; i < TSC_CALIBRATION_SECONDS; i++) {
        if (!tsc_wait_next_second(efi_context, cpu_arch, &current, &end)) {
            return 0;
        }
    }
    if (end <= start) {
        return 0;
    }
    return (end - start) / TSC_CALIBRATION_SECONDS;
}


static bool tsc_wait_next_second(const efi_context *efi_context, efi_cpu_arch_protocol *cpu_arch, EFI_TIME *previous, uint64_t *timer_value) {
    for (uint32_t polls = 0; polls < TSC_CALIBRATION_MAX_POLLS; polls++) {
        EFI_TIME current;
        const EFI_STATUS time_status = efi_context->system_table->RuntimeServices->GetTime(&current, NULL);
        if (EFI_ERROR(time_status)) {
            return false;
        }
        if (current.Second == previous->Second) {
            continue;
        }

        const EFI_STATUS timer_status = cpu_arch->get_timer_value(cpu_arch, 0, timer_value, NULL);
        if (EFI_ERROR(timer_status)) {
            return false;
        }
        *previous = current;
        return true;
    }
    return false;
}
