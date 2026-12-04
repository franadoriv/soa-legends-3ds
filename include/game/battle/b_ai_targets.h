#ifndef GAME_BATTLE_B_AI_TARGETS_H
#define GAME_BATTLE_B_AI_TARGETS_H

#include "types.h"

/* [V] Field widths and the plan stride checked in 8008999C-8008A424.
 * [I] Partial views and field names do not recover historical declarations. */
typedef struct bAiTargetActorView {
    u8 unk0[0xE];
    s16 statEffectFlags;
    u8 unk10[4];
    s32 currentHp;
    u8 unk18[4];
    u32 statusFlags;
    u8 unk20[0x68];
    s16 turnSpeed;
    u8 unk8A[0xA];
    s16 physicalAttack;
    s16 physicalDefense;
} bAiTargetActorView;

typedef struct bAiTargetPlanView {
    u8 unk0[4];
    s8 targetSlot;
    u8 unk5[0x1B];
} bAiTargetPlanView;

typedef char bAiTargetActorSizeCheck[sizeof(bAiTargetActorView) == 0x98 ? 1 : -1];
typedef char bAiTargetPlanSizeCheck[sizeof(bAiTargetPlanView) == 0x20 ? 1 : -1];

s32 bAiSelectNearestActor(s32);
s32 bAiSelectRandomEnemyWithoutAttackBuffs(s32);
/* [V] The selector table is called with r3=actor in bAiEvaluateEnemyActionRules;
 * maximum/random selectors accept that argument without using it. */
s32 bAiSelectFastestEnemy(s32);
s32 bAiSelectHighestPhysicalDefenseEnemy(s32);
s32 bAiSelectHighestPhysicalAttackEnemy(s32);
/* [V] These arguments also model incoming r29 in the only dispatcher,
 * bAiEvaluateEnemyActionRules (8008A440, 8008A498, 8008A574-8008A57C). */
s32 bAiSelectLowestHpEnemy(s32);
s32 bAiSelectHighestHpEnemy(s32);
s32 bAiSelectRandomEnemy(s32);
s32 bAiSelectLowestHpPartyMember(s32);
s32 bAiSelectHighestHpPartyMember(s32);
s32 bAiSelectRandomPartyMember(s32);
s32 bAiSelectNearestPartyMember(s32);
s32 bAiSelectFarthestPartyMember(s32);
s32 bAiSelectReachableAttackTarget(s32);
s32 bAiValidateActionTarget(s32);

#endif
