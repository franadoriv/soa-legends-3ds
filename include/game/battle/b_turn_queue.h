#ifndef GAME_BATTLE_B_TURN_QUEUE_H
#define GAME_BATTLE_B_TURN_QUEUE_H

#include "types.h"

/* [V] Access widths/strides checked in 8006EDA0-8006F020.
 * [I] These views and padding do not recover historical declarations. */
typedef struct bTurnQueueCommandView {
    s32 commandKind;
    u8 unk4[2];
    s16 actionId;
    u8 unk8[0x18];
} bTurnQueueCommandView;

typedef struct bTurnQueueActorView {
    u8 unk0[0x1C];
    u32 statusFlags;
    u8 unk20[0xEC];
    s16 unk10C;
    u8 unk10E[2];
} bTurnQueueActorView;

extern bTurnQueueCommandView lbl_80309174[12];
extern s8 lbl_803092F4[12];
extern bTurnQueueActorView *lbl_80309DE4[12];
extern s8 lbl_80347335;

s32 bFindNextEligibleQueuedActor(void);

#endif
