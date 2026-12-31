#include "clock_calendar.h"


#define NANOSECONDS_PER_SECOND 1000000000ULL
#define SECONDS_PER_MINUTE 60ULL
#define SECONDS_PER_HOUR (60ULL * SECONDS_PER_MINUTE)
#define SECONDS_PER_DAY (24ULL * SECONDS_PER_HOUR)
#define CLOCK_TIME_YEAR_MIN 1900
#define CLOCK_TIME_YEAR_MAX 9999


static uint32_t clock_time_days_in_month(uint16_t year, uint8_t month);


bool clock_time_is_valid(const clock_time *time) {
    if (time == nullptr || time->year < CLOCK_TIME_YEAR_MIN || time->year > CLOCK_TIME_YEAR_MAX ||
        time->month < 1 || time->month > 12 || time->day < 1 || time->hour > 23 || time->minute > 59 ||
        time->second > 59 || time->nanosecond >= NANOSECONDS_PER_SECOND) {
        return false;
    }

    const bool timezone_valid = time->timezone == CLOCK_TIME_UNSPECIFIED_TIMEZONE ||
        (time->timezone >= -1440 && time->timezone <= 1440);
    const bool daylight_valid = time->daylight == 0 || time->daylight == CLOCK_TIME_ADJUST_DAYLIGHT ||
        time->daylight == (CLOCK_TIME_ADJUST_DAYLIGHT | CLOCK_TIME_IN_DAYLIGHT);
    return timezone_valid && daylight_valid && time->day <= clock_time_days_in_month(time->year, time->month);
}

bool clock_time_add_nanoseconds(clock_time *time, const uint64_t nanoseconds) {
    if (!clock_time_is_valid(time)) {
        return false;
    }

    clock_time result = *time;
    uint64_t seconds = nanoseconds / NANOSECONDS_PER_SECOND;
    uint64_t nanosecond = (uint64_t)result.nanosecond + nanoseconds % NANOSECONDS_PER_SECOND;
    if (nanosecond >= NANOSECONDS_PER_SECOND) {
        nanosecond -= NANOSECONDS_PER_SECOND;
        seconds++;
    }
    result.nanosecond = (uint32_t)nanosecond;

    uint64_t days = seconds / SECONDS_PER_DAY;
    uint64_t second_of_day = seconds % SECONDS_PER_DAY +
        (uint64_t)result.hour * SECONDS_PER_HOUR + (uint64_t)result.minute * SECONDS_PER_MINUTE + result.second;
    if (second_of_day >= SECONDS_PER_DAY) {
        second_of_day -= SECONDS_PER_DAY;
        days++;
    }
    result.hour = (uint8_t)(second_of_day / SECONDS_PER_HOUR);
    result.minute = (uint8_t)(second_of_day / SECONDS_PER_MINUTE % SECONDS_PER_MINUTE);
    result.second = (uint8_t)(second_of_day % SECONDS_PER_MINUTE);

    while (days > 0) {
        const uint32_t days_left = clock_time_days_in_month(result.year, result.month) - result.day;
        if (days <= days_left) {
            result.day = (uint8_t)(result.day + days);
            break;
        }
        days -= days_left + 1;
        result.day = 1;
        result.month++;
        if (result.month > 12) {
            if (result.year == CLOCK_TIME_YEAR_MAX) {
                return false;
            }
            result.month = 1;
            result.year++;
        }
    }

    *time = result;
    return true;
}


static bool clock_time_is_leap_year(const uint16_t year) {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}
static uint32_t clock_time_days_in_month(const uint16_t year, const uint8_t month) {
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && clock_time_is_leap_year(year)) {
        return 29;
    }
    return days[month - 1];
}
