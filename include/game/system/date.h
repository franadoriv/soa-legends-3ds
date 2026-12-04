#ifndef GAME_SYSTEM_DATE_H
#define GAME_SYSTEM_DATE_H

#include "game/save/save_menu.h"

/* [V] The existing 10-byte date view is consumed by this producer/comparator;
 * year is unsigned 16-bit, the remaining written fields are unsigned bytes. */
typedef saveMenuCalendarDate dateCalendarDate;

s32 dateGetCurrent(dateCalendarDate *);
s32 dateCompare(dateCalendarDate *, dateCalendarDate *);

#endif
