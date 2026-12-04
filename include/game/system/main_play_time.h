#ifndef GAME_SYSTEM_MAIN_PLAY_TIME_H
#define GAME_SYSTEM_MAIN_PLAY_TIME_H

#include "types.h"

/* [V] These external words are counters, not pointers: the alarm increments
 * them. The mode and pause comparisons are signed in the reference. */
extern u32 lbl_803474A0, lbl_803474A4;
extern s32 lbl_803475CC;
extern s32 mainPlayTimePauseState[2];
extern long long mainPlayTimeAlarmStartTime;

void mainResetPlayTime(void);
void mainSetPlayTimeSeconds(u32);
u32 mainGetPlayTimeSeconds(void);
void mainResumePlayTime(void);
void mainPausePlayTime(void);
void mainPlayTimeAlarmCallback(void *, void *);
void mainCancelPlayTimeAlarm(void);
void mainInitPlayTimeAlarm(void);

#endif
