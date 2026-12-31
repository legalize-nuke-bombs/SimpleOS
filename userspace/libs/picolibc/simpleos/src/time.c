//
// Created by nikita on 27.12.2026.
//

#define _GNU_SOURCE

#include <simple_runtime/state.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <sys/time.h>
#include <sys/times.h>
#include <time.h>


static bool clock_time_valid(const clock_time *time);
static bool clock_time_to_unix(const clock_time *time, time_t *output);
static bool time_is_leap_year(uint64_t year);


clock_t simpleos_elapsed_clock() {
    uint64_t ns;
    if (!state.api->clock_get_ns(&ns)) {
        return (clock_t)-1;
    }
    return (clock_t)(ns / (1000000000ULL / CLOCKS_PER_SEC));
}
int clock_gettime(const clockid_t clock_id, struct timespec *time) {
    if (time == nullptr) {
        errno = EFAULT;
        return -1;
    }

    if (clock_id == CLOCK_MONOTONIC) {
        uint64_t ns;
        if (!state.api->clock_get_ns(&ns)) {
            errno = EIO;
            return -1;
        }
        time->tv_sec = (time_t)(ns / 1000000000ULL);
        time->tv_nsec = (long)(ns % 1000000000ULL);
        return 0;
    }
    if (clock_id == CLOCK_REALTIME) {
        clock_time value;
        time_t seconds;
        if (!state.api->clock_get_time(&value) || !clock_time_to_unix(&value, &seconds)) {
            errno = EIO;
            return -1;
        }
        time->tv_sec = seconds;
        time->tv_nsec = (long)value.nanosecond;
        return 0;
    }

    errno = ENOTSUP;
    return -1;
}
int clock_getres(const clockid_t clock_id, struct timespec *resolution) {
    if (clock_id != CLOCK_MONOTONIC && clock_id != CLOCK_REALTIME) {
        errno = ENOTSUP;
        return -1;
    }
    if (resolution) {
        *resolution = (struct timespec){.tv_nsec = 1};
    }
    return 0;
}
void sleep_ns(const uint64_t ns) {
    uint64_t start;
    if (!state.api->clock_get_ns(&start)) {
        return;
    }

    while (true) {
        uint64_t now;
        if (!state.api->clock_get_ns(&now)) {
            return;
        }
        if (now - start >= ns) {
            return;
        }
    }
}
int nanosleep(const struct timespec *duration, struct timespec *remaining) {
    if (duration == nullptr) {
        errno = EFAULT;
        return -1;
    }
    if (duration->tv_sec < 0 || duration->tv_nsec < 0 || duration->tv_nsec >= 1000000000L) {
        errno = EINVAL;
        return -1;
    }
    if ((uint64_t)duration->tv_sec > (UINT64_MAX - (uint64_t)duration->tv_nsec) / 1000000000ULL) {
        errno = EINVAL;
        return -1;
    }
    const uint64_t ns = (uint64_t)duration->tv_sec * 1000000000ULL + (uint64_t)duration->tv_nsec;
    sleep_ns(ns);
    return 0;
}
int timespec_get(struct timespec *time, const int base) {
    if (base != TIME_UTC) {
        return 0;
    }
    return clock_gettime(CLOCK_REALTIME, time) == 0 ? TIME_UTC : 0;
}
int timespec_getres(struct timespec *resolution, const int base) {
    if (base != TIME_UTC) {
        return 0;
    }
    return clock_getres(CLOCK_REALTIME, resolution) == 0 ? TIME_UTC : 0;
}


int gettimeofday(struct timeval *restrict time, void *restrict timezone) {
    if (time == nullptr) {
        return 0;
    }

    struct timespec value;
    if (clock_gettime(CLOCK_REALTIME, &value) != 0) {
        return -1;
    }
    time->tv_sec = value.tv_sec;
    time->tv_usec = value.tv_nsec / 1000;
    return 0;
}
clock_t times(struct tms *buf) {
    if (buf) {
        *buf = (struct tms){0};
    }
    errno = ENOSYS;
    return (clock_t)-1;
}


static bool clock_time_to_unix(const clock_time *time, time_t *output) {
    if (time == nullptr || output == nullptr || !clock_time_valid(time)) {
        return false;
    }

    struct tm value = {
        .tm_year = time->year - 1900,
        .tm_mon = time->month - 1,
        .tm_mday = time->day,
        .tm_hour = time->hour,
        .tm_min = time->minute,
        .tm_sec = time->second,
        .tm_isdst = (time->daylight & CLOCK_TIME_IN_DAYLIGHT) ? 1 : 0,
    };
    time_t seconds = timegm(&value);

    // Firmware without a timezone is deliberately interpreted as UTC.
    const int64_t timezone = time->timezone == CLOCK_TIME_UNSPECIFIED_TIMEZONE ? 0 : time->timezone;
    seconds -= timezone * 60;
    *output = seconds;
    return true;
}
static bool clock_time_valid(const clock_time *time) {
    static const uint8_t month_days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (time->year < 1900 || time->year > 9999 || time->month == 0 || time->month > 12 ||
        time->hour > 23 || time->minute > 59 || time->second > 59 || time->nanosecond >= 1000000000U ||
        (time->timezone != CLOCK_TIME_UNSPECIFIED_TIMEZONE && (time->timezone < -1440 || time->timezone > 1440)) ||
        (time->daylight & ~(CLOCK_TIME_ADJUST_DAYLIGHT | CLOCK_TIME_IN_DAYLIGHT))) {
        return false;
    }
    uint64_t days = month_days[time->month - 1];
    if (time->month == 2 && time_is_leap_year(time->year)) {
        days++;
    }
    return time->day != 0 && time->day <= days;
}
static bool time_is_leap_year(const uint64_t year) {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}
