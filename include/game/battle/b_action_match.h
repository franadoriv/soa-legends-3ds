#ifndef GAME_BATTLE_B_ACTION_MATCH_H
#define GAME_BATTLE_B_ACTION_MATCH_H

#include "types.h"

/* [V] Signed halfword fields and flag word checked in8003DCF4-8003DEE0.
 * [I] Partial request/actor views, not recovered historical declarations. */
typedef struct bActionConditionView { s16 actionKind, matchMode, actionSubtype; } bActionConditionView;
typedef struct bActionMatchActorView {
    u8 unk0[6]; s16 actionKind, actionSubtype; u8 unkA[0x40]; s16 reactionSourceKind, reactionSourceSubtype;
    u8 unk4E[8]; s16 overrideActionKind, overrideActionSubtype; u8 unk5A[0x92]; u32 actionFlags;
} bActionMatchActorView;

typedef char bActionMatchActorSizeCheck[sizeof(bActionMatchActorView) == 0xF0 ? 1 : -1];

s32 bActorMatchesActionCondition(bActionConditionView *, bActionMatchActorView *);
s32 bActionMatches(s16, s16, s16, s16);

#endif
