#ifndef GAME_BATTLE_B_ENEMY_BASIC_ACTIONS_H
#define GAME_BATTLE_B_ENEMY_BASIC_ACTIONS_H

#include "types.h"
#include "game/task.h"

/* [V] Access widths and record strides checked against 80088ABC-80088F64.
 * [I] These partial layouts and field names describe the observed uses. */
typedef struct bEnemyBasicActionWorkView {
    s16 actorSlot;
    u8 unk2[2];
    u32 commandFlags;
} bEnemyBasicActionWorkView;

typedef struct bEnemyBasicActionActorView {
    u8 unk0[0x1C];
    u32 statusFlags;
} bEnemyBasicActionActorView;

typedef struct bEnemyEscapeResultView {
    u8 unk0[8];
    u8 escapeSucceeded;
    u8 unk9[7];
} bEnemyEscapeResultView;

typedef struct bEnemyTargetCommandView {
    s32 commandKind;
    s8 targetSlot;
    u8 unk5[0x1B];
} bEnemyTargetCommandView;


void bEnemyActorGuard(UnkTask *);
void bEnemyActorRunEscape(UnkTask *);
s32 bAiSelectPartyTargetWithStatusFilter(s32);
s32 bAiSelectAikaTarget(s32);
/* [V] A bare blr preserves the input index in r3; the callback dispatcher
 * at 8008A57C consumes that return value. */
s32 bAiSelectSelfTarget(s32);

#endif
