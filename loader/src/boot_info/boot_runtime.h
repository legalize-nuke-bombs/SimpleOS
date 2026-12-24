#pragma once

#include <shared/types.h>

#define BOOT_RESET_COLD 0
#define BOOT_RESET_WARM 1
#define BOOT_RESET_SHUTDOWN 2

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t pad1;
    uint32_t nanosecond;
    int16_t timezone;
    uint8_t daylight;
    uint8_t pad2;
} boot_time;

_Static_assert(sizeof(boot_time) == 16, "Invalid boot time layout");

typedef uint64_t (__attribute__((ms_abi)) *boot_get_time)(
    boot_time *time,
    void *capabilities
);

typedef uint64_t (__attribute__((ms_abi)) *boot_reset_system)(
    uint32_t type,
    uint64_t status,
    uint64_t data_size,
    char16_t *data
);

typedef struct {
    boot_reset_system reset_system;
    boot_get_time get_time;
} boot_runtime;
