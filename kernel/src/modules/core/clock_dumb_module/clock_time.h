#pragma once

#include <shared/types.h>

typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint32_t nanosecond;
    int16_t timezone;
    uint8_t daylight;
} clock_time;

bool clock_time_is_valid(const clock_time *time);
void clock_time_add_nanoseconds(clock_time *time, uint64_t nanoseconds);
