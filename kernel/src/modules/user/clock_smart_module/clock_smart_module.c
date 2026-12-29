#include "clock_smart_module.h"
#include "modules/core/clock_dumb_module/clock_dumb_module.h"
#include "modules/core/clock_dumb_module/clock_calendar.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"
#include "core/engine.h"
#include "core/engine_boot_context.h"
#include <shared/cpu.h>
#include <shared/limits.h>


#define TSC_FREQUENCY_MIN ((uint64_t)1000000)


static void clock_smart_module_on_create();
const struct user_module_vtable clock_smart_module_vtable = {
    .base.name = "clock_smart",
    .base.on_create = clock_smart_module_on_create
};
struct clock_smart_module {
    struct user_module base;
    clock_time base_time;
    uint64_t start_tsc;
    uint64_t tsc_frequency;
} clock_smart_module;


static bool clock_smart_get_time(clock_time *output);
static bool clock_smart_get_ns(uint64_t *output);
static uint64_t clock_smart_elapsed_nanoseconds();
static bool clock_smart_tsc_is_supported();


static void clock_smart_module_on_create() {
    const boot_info *info = engine_get_boot_context()->info;
    if (!clock_smart_tsc_is_supported()) {
        PANIC(clock_smart_module_vtable.base.name, "Invariant TSC with RDTSCP is required");
    }

    const uint64_t tsc_frequency = info->tsc_frequency;
    if (tsc_frequency < TSC_FREQUENCY_MIN || tsc_frequency > UINT64_MAX / 1000000000ULL) {
        PANIC(clock_smart_module_vtable.base.name, "Firmware supplied invalid TSC frequency=%llu", (unsigned long long)tsc_frequency);
    }

    const boot_get_time get_time = info->runtime.get_time;
    if (get_time == NULL) {
        PANIC(clock_smart_module_vtable.base.name, "Firmware GetTime is unavailable");
    }

    uint64_t tsc_before;
    uint64_t tsc_after;
    boot_time firmware = {0};
    cpu_rdtscp(&tsc_before, NULL);
    const uint64_t status = get_time(&firmware, NULL);
    cpu_rdtscp(&tsc_after, NULL);
    if (status) {
        PANIC(clock_smart_module_vtable.base.name, "Firmware GetTime failed status=%llu", (unsigned long long)status);
    }

    const clock_time base_time = {
        .year = firmware.year,
        .month = firmware.month,
        .day = firmware.day,
        .hour = firmware.hour,
        .minute = firmware.minute,
        .second = firmware.second,
        .nanosecond = firmware.nanosecond,
        .timezone = firmware.timezone,
        .daylight = firmware.daylight,
    };
    if (!clock_time_is_valid(&base_time)) {
        PANIC(clock_smart_module_vtable.base.name, "Firmware returned invalid calendar time");
    }

    clock_smart_module.base_time = base_time;
    clock_smart_module.start_tsc = tsc_before + (tsc_after - tsc_before) / 2;
    clock_smart_module.tsc_frequency = tsc_frequency;
    clock_dumb_set_executioner((clock_executioner){
        .get_time = clock_smart_get_time,
        .get_ns = clock_smart_get_ns,
    });
    LOG(INFO, "Clock smart module initialized with TSC frequency=%llu Hz", (unsigned long long)clock_smart_module.tsc_frequency);
}


static bool clock_smart_get_time(clock_time *output) {
    clock_time result = clock_smart_module.base_time;
    if (!clock_time_add_nanoseconds(&result, clock_smart_elapsed_nanoseconds())) {
        return false;
    }
    *output = result;
    return true;
}
static bool clock_smart_get_ns(uint64_t *output) {
    *output = clock_smart_elapsed_nanoseconds();
    return true;
}


static uint64_t clock_smart_elapsed_nanoseconds() {
    uint64_t now;
    cpu_rdtscp(&now, NULL);
    const uint64_t cycles = now - clock_smart_module.start_tsc;
    const uint64_t seconds = cycles / clock_smart_module.tsc_frequency;
    const uint64_t remaining_cycles = cycles % clock_smart_module.tsc_frequency;
    return seconds * 1000000000ULL + remaining_cycles * 1000000000ULL / clock_smart_module.tsc_frequency;
}
static bool clock_smart_tsc_is_supported() {
    const uint32_t max_extended_leaf = cpu_cpuid(CPU_CPUID_MAX_EXTENDED_LEAF, 0).eax;
    if (max_extended_leaf < CPU_CPUID_INVARIANT_TSC_LEAF) {
        return false;
    }

    const struct cpu_cpuid_result features = cpu_cpuid(CPU_CPUID_EXT_FEATURES_LEAF, 0);
    const struct cpu_cpuid_result power = cpu_cpuid(CPU_CPUID_INVARIANT_TSC_LEAF, 0);
    return (features.edx & CPU_CPUID_RDTSCP_FLAG) && (power.edx & CPU_CPUID_INVARIANT_TSC_FLAG);
}
