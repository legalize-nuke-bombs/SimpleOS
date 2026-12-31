#define _GNU_SOURCE

#include "SDL_internal.h"
#include "time/SDL_time_c.h"
#include <simple_runtime.h>
#include <errno.h>
#include <sys/time.h>
#include <time.h>


void SDL_GetSystemTimeLocalePreferences(SDL_DateFormat *df, SDL_TimeFormat *tf) {
    // SDL core supplies ISO dates and 24-hour time before this hook.
}
bool SDL_GetCurrentTime(SDL_Time *ticks) {
    if (ticks == nullptr) {
        return SDL_InvalidParamError("ticks");
    }

    struct timeval time;
    if (gettimeofday(&time, nullptr) != 0) {
        return SDL_SetError("Failed to retrieve SimpleOS system time (%i)", errno);
    }
    time.tv_sec = SDL_min(time.tv_sec, SDL_NS_TO_SECONDS(SDL_MAX_TIME) - 1);
    *ticks = SDL_SECONDS_TO_NS(time.tv_sec) + SDL_US_TO_NS(time.tv_usec);
    return true;
}
bool SDL_TimeToDateTime(SDL_Time ticks, SDL_DateTime *dt, const bool localTime) {
    if (dt == nullptr) {
        return SDL_InvalidParamError("dt");
    }

    int rem_ns = (int)(ticks % SDL_NS_PER_SECOND);
    Sint64 whole_seconds = SDL_NS_TO_SECONDS(ticks);
    if (rem_ns < 0) {
        whole_seconds--;
        rem_ns += SDL_NS_PER_SECOND;
    }

    int utc_offset = 0;
    if (localTime) {
        clock_time current;
        if (!state.api->clock_get_time(&current)) {
            return SDL_SetError("Failed to retrieve SimpleOS timezone");
        }
        if (current.timezone != CLOCK_TIME_UNSPECIFIED_TIMEZONE) {
            utc_offset = (int)current.timezone * 60;
        }
    }

    const time_t seconds = (time_t)whole_seconds + utc_offset;
    struct tm value;
    if (gmtime_r(&seconds, &value) == nullptr) {
        return SDL_SetError("Failed to convert SimpleOS system time");
    }
    dt->year = value.tm_year + 1900;
    dt->month = value.tm_mon + 1;
    dt->day = value.tm_mday;
    dt->hour = value.tm_hour;
    dt->minute = value.tm_min;
    dt->second = value.tm_sec;
    dt->nanosecond = rem_ns;
    dt->day_of_week = value.tm_wday;
    dt->utc_offset = utc_offset;
    return true;
}
