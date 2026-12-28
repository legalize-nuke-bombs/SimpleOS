#include "tsc_calibration.h"
#include "modules/printer.h"
#include <shared/cpu.h>


#define TSC_CALIBRATION_INTERVAL_US 50000
#define TSC_US_PER_SECOND 1000000


bool tsc_calibration_measure(const efi_context *efi_context, uint64_t *frequency) {
    *frequency = 0;
    const uint32_t max_extended_leaf = cpu_cpuid(CPU_CPUID_MAX_EXTENDED_LEAF, 0).eax;
    if (max_extended_leaf < CPU_CPUID_EXT_FEATURES_LEAF ||
        (cpu_cpuid(CPU_CPUID_EXT_FEATURES_LEAF, 0).edx & CPU_CPUID_RDTSCP_FLAG) == 0) {
        printer_println("Boot failed: RDTSCP is unsupported.");
        return false;
    }
    if (max_extended_leaf < CPU_CPUID_INVARIANT_TSC_LEAF ||
        (cpu_cpuid(CPU_CPUID_INVARIANT_TSC_LEAF, 0).edx & CPU_CPUID_INVARIANT_TSC_FLAG) == 0) {
        printer_println("Boot failed: invariant TSC is unsupported.");
        return false;
    }

    uint64_t start;
    cpu_rdtscp(&start, NULL);
    const EFI_STATUS status = efi_context->system_table->BootServices->Stall(TSC_CALIBRATION_INTERVAL_US);
    uint64_t end;
    cpu_rdtscp(&end, NULL);
    if (EFI_ERROR(status)) {
        printer_print("Boot failed: firmware Stall returned status=0x");
        printer_print_hex(status);
        printer_println(".");
        return false;
    }
    if (end <= start) {
        printer_println("Boot failed: CPU timer did not increase during TSC calibration.");
        return false;
    }
    *frequency = (end - start) * TSC_US_PER_SECOND / TSC_CALIBRATION_INTERVAL_US;
    return true;
}
