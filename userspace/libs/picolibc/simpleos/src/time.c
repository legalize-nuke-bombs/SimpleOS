//
// Created by nikita on 27.12.2026.
//

#include <simple_runtime/state.h>
#include <sys/time.h>
#include <sys/times.h>
#include <time.h>


static time_t clock_time_to_unix(const clock_time *ct) {
    struct tm t = {0};
    t.tm_year = ct->year - 1900;
    t.tm_mon  = ct->month - 1;
    t.tm_mday = ct->day;
    t.tm_hour = ct->hour;
    t.tm_min  = ct->minute;
    t.tm_sec  = ct->second;
    t.tm_isdst = (ct->daylight & CLOCK_TIME_IN_DAYLIGHT) ? 1 : 0;
    return mktime(&t);
}
int gettimeofday(struct timeval *restrict __p, void *restrict __tz) {
    if (__p) {
        clock_time time;
        state.api->clock_get_time(&time);
        __p->tv_sec = clock_time_to_unix(&time);
        __p->tv_usec = time.nanosecond / 1000;
    }
    return 0;
}
clock_t times(struct tms *buf) {
    clock_time time;
    state.api->clock_get_time(&time);

    const time_t sec = clock_time_to_unix(&time);
    const clock_t ticks = (sec * CLOCKS_PER_SEC + ((uint64_t)time.nanosecond * CLOCKS_PER_SEC) / 1000000000ULL);

    if (buf) {
        buf->tms_utime = ticks;
        buf->tms_stime = 0;
        buf->tms_cutime = 0;
        buf->tms_cstime = 0;
    }
    return ticks;
}
