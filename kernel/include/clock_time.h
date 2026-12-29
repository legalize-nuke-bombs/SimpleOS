#pragma once

#include <shared/types.h>
#include <stddef.h>

#define CLOCK_TIME_UNSPECIFIED_TIMEZONE 2047
#define CLOCK_TIME_ADJUST_DAYLIGHT 0x01
#define CLOCK_TIME_IN_DAYLIGHT 0x02


typedef struct clock_time {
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
} clock_time;

_Static_assert(sizeof(clock_time) == 16, "clock_time ABI size must match EFI_TIME");
_Static_assert(offsetof(clock_time, nanosecond) == 8, "clock_time nanosecond offset must match EFI_TIME");
_Static_assert(offsetof(clock_time, timezone) == 12, "clock_time timezone offset must match EFI_TIME");
_Static_assert(offsetof(clock_time, daylight) == 14, "clock_time daylight offset must match EFI_TIME");
