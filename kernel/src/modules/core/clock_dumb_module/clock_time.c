#include "clock_time.h"


#define NANOSECONDS_PER_SECOND 1000000000ULL
#define SECONDS_PER_DAY 86400


static uint32_t clock_time_days_in_month(uint16_t year, uint8_t month);


bool clock_time_is_valid(const clock_time *time) {
    if (time == NULL || time->year == 0 || time->month < 1 || time->month > 12 || time->day < 1 ||
        time->hour > 23 || time->minute > 59 || time->second > 59 || time->nanosecond >= NANOSECONDS_PER_SECOND) {
        return false;
    }
    return time->day <= clock_time_days_in_month(time->year, time->month);
}

void clock_time_add_nanoseconds(clock_time *time, const uint64_t nanoseconds) {
    uint64_t seconds = nanoseconds / NANOSECONDS_PER_SECOND;
    uint64_t nanosecond = (uint64_t)time->nanosecond + nanoseconds % NANOSECONDS_PER_SECOND;
    if (nanosecond >= NANOSECONDS_PER_SECOND) {
        nanosecond -= NANOSECONDS_PER_SECOND;
        seconds++;
    }
    time->nanosecond = (uint32_t)nanosecond;

    uint64_t days = seconds / SECONDS_PER_DAY;
    uint32_t second_of_day = seconds % SECONDS_PER_DAY +
        (uint32_t)time->hour * 3600 + (uint32_t)time->minute * 60 + time->second;
    if (second_of_day >= SECONDS_PER_DAY) {
        second_of_day -= SECONDS_PER_DAY;
        days++;
    }
    time->hour = second_of_day / 3600;
    time->minute = second_of_day / 60 % 60;
    time->second = second_of_day % 60;

    while (days > 0) {
        const uint32_t days_left = clock_time_days_in_month(time->year, time->month) - time->day;
        if (days <= days_left) {
            time->day += days;
            break;
        }
        days -= days_left + 1;
        time->day = 1;
        time->month++;
        if (time->month > 12) {
            time->month = 1;
            time->year++;
        }
    }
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
