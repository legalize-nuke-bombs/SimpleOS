#include "tsc_calibration.h"
#include "modules/printer.h"
#include <shared/cpu.h>


#define TSC_CALIBRATION_INTERVAL_US 50000
#define TSC_US_PER_SECOND 1000000


static _Noreturn void tsc_fail(const char *operation, EFI_STATUS status);
static void tsc_print_hex(uint64_t value);


uint64_t tsc_calibration_measure(const efi_context *efi_context) {
    if (cpu_cpuid(0x80000000, 0).eax < 0x80000001 || (cpu_cpuid(0x80000001, 0).edx & (1U << 27)) == 0) {
        tsc_fail("RDTSCP is unsupported", EFI_UNSUPPORTED);
    }

    uint64_t start;
    cpu_rdtscp(&start, NULL);
    const EFI_STATUS status = efi_context->system_table->BootServices->Stall(TSC_CALIBRATION_INTERVAL_US);
    uint64_t end;
    cpu_rdtscp(&end, NULL);
    if (EFI_ERROR(status)) {
        tsc_fail("Stall", status);
    }
    if (end <= start) {
        tsc_fail("CPU timer did not increase", EFI_DEVICE_ERROR);
    }
    return (end - start) * TSC_US_PER_SECOND / TSC_CALIBRATION_INTERVAL_US;
}


static _Noreturn void tsc_fail(const char *operation, const EFI_STATUS status) {
    printer_print("TSC calibration failed: ");
    printer_print(operation);
    printer_print(", EFI status=0x");
    tsc_print_hex(status);
    printer_println(".");
    printer_flush();
    cpu_hard_hlt();
}


static void tsc_print_hex(const uint64_t value) {
    char output[17];
    for (uint64_t i = 0; i < 16; i++) {
        const uint8_t digit = (value >> ((15 - i) * 4)) & 0xF;
        output[i] = digit < 10 ? '0' + digit : 'A' + digit - 10;
    }
    output[16] = '\0';
    printer_print(output);
}
