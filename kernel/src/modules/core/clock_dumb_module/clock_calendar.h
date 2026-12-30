#pragma once

#include <kernel/clock/clock_time.h>


bool clock_time_is_valid(const clock_time *time);
bool clock_time_add_nanoseconds(clock_time *time, const uint64_t nanoseconds);
