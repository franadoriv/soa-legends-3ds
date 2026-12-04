#ifndef GAME_SHIP_BATTLE_SB_MENU_BACKDROP_H
#define GAME_SHIP_BATTLE_SB_MENU_BACKDROP_H

#include "game/task.h"

/* [V] Byte/float accesses and 0xC allocation checked in 8012C070/8012C174.
 * [I] Padding and offset names do not identify the original declaration. */
typedef struct sbMenuBackdropWork {
    s8 hidden;
    s8 animationState;
    u8 unk2[2];
    f32 alpha;
    s8 alphaDirection;
    u8 unk9[3];
} sbMenuBackdropWork;

extern UnkTask *sbMenuBackdropTasks[2];

void sbMenuBackdropSetAnimationState(s8);
void sbMenuBackdropRequestDestroy(void);
void sbMenuBackdropCreateTask(void);
void sbMenuBackdropTaskUpdate(UnkTask *);
s32 sbMenuBackdropUpdate(void);

#endif
