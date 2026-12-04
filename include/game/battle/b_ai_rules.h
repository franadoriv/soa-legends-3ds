#ifndef GAME_BATTLE_B_AI_RULES_H
#define GAME_BATTLE_B_AI_RULES_H

#include "game/task.h"

/* [V] Layouts follow the signed halfword loads, word accesses and six-byte
 * rule/0x20-byte plan strides in 8008A424-8008AAC8.
 * [I] Names describe local uses; uninterpreted fields are padding. */
typedef struct bAiRule {
    s16 ruleKind;
    s16 operand;
    s16 jumpOrTargetSelector;
} bAiRule;

typedef struct bAiEnemyDefinitionView {
    u8 pad0[0x56];
    s16 slotLimitValue;
    u8 pad58[0x32];
    bAiRule actionRules[];
} bAiEnemyDefinitionView;

typedef struct bAiActorView {
    u8 pad0[0x10];
    u32 actionHistoryFlags;
    u8 pad14[8];
    u32 statusFlags;
    u8 pad20[0x8E];
    s16 traitFlags;
    u8 padB0[0x60];
    bAiEnemyDefinitionView *definition;
} bAiActorView;

typedef struct bAiCommandView {
    s32 commandKind;
    s8 targetSlot;
    u8 targetSelector;
    s16 actionId;
    u8 pad8[0x18];
} bAiCommandView;

/* [V] 8008A510 passes r3=actorSlot, r4=actor to the predicate table.
 * All target-selector callbacks in 802DFC28 use at most r3=actorSlot; 80088F60 is an
 * identity return. Both call sites compare the full r3 return with -1. */
typedef s32 (*bAiCondition)(s32, bAiActorView *);
typedef s32 (*bAiTargetSelector)(s32);

typedef char bAiRuleSizeCheck[sizeof(bAiRule) == 6 ? 1 : -1];
typedef char bAiCommandSizeCheck[sizeof(bAiCommandView) == 0x20 ? 1 : -1];

extern bAiActorView *lbl_80309DE4[12];
extern UnkTask *lbl_80309700[12];
extern bAiCommandView lbl_80309174[12];
extern bAiCondition lbl_802DFB10[70];
extern bAiTargetSelector lbl_802DFC28[25];
extern char lbl_802B0CDC[];

s32 battleIsSlotActive(s8);
void debugPrintf(const char *, ...);
s32 rand(void);

s32 bAiEvaluateEnemyActionRules(s32);
s32 bAiHasFreeEnemySlotBeforeLimit(s32, bAiActorView *);
s32 bAiConsumeActionEvent20000(s32, bAiActorView *);
s32 bAiConsumeActionEvent100(s32, bAiActorView *);
s32 bAiHasThreeActiveEnemies(s32, bAiActorView *);
s32 bAiHasFourActivePartyMembers(s32, bAiActorView *);
s32 bAiHasThreeActivePartyMembers(s32, bAiActorView *);
s32 bAiHasTwoActivePartyMembers(s32, bAiActorView *);
s32 bAiHasOneActivePartyMember(s32, bAiActorView *);

#endif
