#include "game/system/date.h"
#include "game/graphics/gp_check.h"

/* UNIT_STATUS: Matching */

typedef dateCalendarDate Date;

s32 dateGetCurrent(Date *outDate)
{
    osCalendarTime calendar;

    OSTicksToCalendarTime(OSGetTime(), &calendar);
    outDate->year = calendar.year;
    outDate->month = calendar.mon + 1;
    outDate->day = calendar.mday;
    outDate->hour = calendar.hour;
    outDate->minute = calendar.min;
    outDate->second = calendar.sec;
    outDate->weekday = calendar.wday;
    outDate->unk8 = 0;
    return 1;
}

s32 dateCompare(Date *firstDate, Date *secondDate)
{
    if (firstDate->year > secondDate->year) return 1;
    if (firstDate->year < secondDate->year) return -1;
    if (firstDate->month > secondDate->month) return 1;
    if (firstDate->month < secondDate->month) return -1;
    if (firstDate->day > secondDate->day) return 1;
    if (firstDate->day < secondDate->day) return -1;
    if (firstDate->hour > secondDate->hour) return 1;
    if (firstDate->hour < secondDate->hour) return -1;
    if (firstDate->minute > secondDate->minute) return 1;
    if (firstDate->minute < secondDate->minute) return -1;
    if (firstDate->second > secondDate->second) return 1;
    return firstDate->second < secondDate->second ? -1 : 0;
}
