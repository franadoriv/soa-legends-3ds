#include "game/system/main_play_time.h"

/* [V] Detached 0x28-byte OS alarm, not owned by this unit. */
extern u8 lbl_80316578[0x28];
extern void OSCreateAlarm(void *);
extern void OSCancelAlarm(void *);
extern long long OSGetTime(void);
extern void OSSetPeriodicAlarm(void *, long long, long long, void (*)(void *, void *));

/* [V] Reverse tentative-definition order reproduces the .sbss layout. */
/* [V] The reference label mainPlayTimeAlarmStartTimeLow denotes this timestamp's low word. */
long long mainPlayTimeAlarmStartTime;
s32 mainPlayTimePauseState[2];

void mainResetPlayTime(void)
{
    lbl_803474A0 = 0;
}

void mainSetPlayTimeSeconds(u32 seconds)
{
    lbl_803474A0 = seconds;
}

u32 mainGetPlayTimeSeconds(void)
{
    return lbl_803474A0;
}

void mainResumePlayTime(void)
{
    mainPlayTimePauseState[0] = 0;
}

void mainPausePlayTime(void)
{
    mainPlayTimePauseState[0] = 1;
}

void mainPlayTimeAlarmCallback(void *alarm, void *context)
{
    lbl_803474A4++;
    if (lbl_803475CC == 6 || lbl_803475CC == 7) {
        if (mainPlayTimePauseState[0] != 1) {
            lbl_803474A0++;
        }
    }
}

void mainCancelPlayTimeAlarm(void)
{
    OSCancelAlarm(lbl_80316578);
}

/* NON_MATCHING: mainInitPlayTimeAlarm - The 64-bit timestamp reproduces every instruction, but the low-word relocation is mainPlayTimeAlarmStartTime+4 instead of mainPlayTimeAlarmStartTimeLow; separate-word and union probes change scheduling. */
void mainInitPlayTimeAlarm(void)
{
    OSCreateAlarm(lbl_80316578);
    mainPlayTimeAlarmStartTime = OSGetTime();
    OSSetPeriodicAlarm(lbl_80316578, mainPlayTimeAlarmStartTime,
        *(volatile u32 *)0x800000F8 >> 2, mainPlayTimeAlarmCallback);
    lbl_803474A4 = 0;
    lbl_803474A0 = 0;
    mainPlayTimePauseState[0] = 0;
}
