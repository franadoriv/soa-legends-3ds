#ifndef GAME_BATTLE_B_AI_CONDITIONS_H
#define GAME_BATTLE_B_AI_CONDITIONS_H

#include "game/task.h"
#include "game/math/vector_math.h"
#include "game/system/game_state.h"

/* [V] Field widths and offsets checked against all loads/stores in
 * 8008AAC8-8008B9E0. [I] These are views of shared storage, not recovered
 * historical declarations; padding and field names carry no semantics. */
typedef struct bAiConditionActorView {
    s16 hpRegeneration;
    u8 pad2[0xE];
    u32 actionHistoryFlags;
    s32 currentHp;
    s32 maximumHp;
    u32 statusFlags;
    u8 pad20[4];
    s16 specialSkillThisRound;
    s16 specialSkillPreviousRound;
    u8 pad28[0x58];
    s16 unk80;
} bAiConditionActorView;

typedef struct bAiConditionPositionWorkView {
    u8 pad0[0x1C];
    vec3Components position;
} bAiConditionPositionWorkView;


typedef struct bAiConditionSpiritView {
    u8 pad0[6];
    s16 maximumSpirit;
    s16 currentSpirit;
} bAiConditionSpiritView;

extern bAiConditionActorView *lbl_80309DE4[12];
extern s8 lbl_80347340;
extern bAiConditionSpiritView *lbl_80347390;

UnkTask *bActorGetTaskByIdOrDefault(s8);
s32 battleIsSlotActive(s8);
s32 rand(void);

s32 bAiHasNoHpRegeneration(s32, bAiConditionActorView *);
s32 bAiHasRecentSpecialSkillMarker(s32, bAiConditionActorView *);
s32 bAiAnyPartyMemberHasHpRegeneration(void);
s32 bAiAnyPartyMemberHasSpeedBoost(void);
s32 bAiAnyPartyMemberHasAttackAndDefenseBoost(void);
s32 bAiAllActivePartyMembersHaveWeakenedStats(void);
s32 fn_8008ACD0(s32);
s32 bAiHasAtMostThreeActiveEnemies(void);
s32 fn_8008AD6C(s32);
s32 fn_8008ADA0(s32);
s32 fn_8008ADD4(s32);
s32 bAiHasUsedSkillWithZeroEffectCategory(s32);
s32 bAiHasUsedSkillWithNonzeroEffectCategory(s32);
s32 fn_8008AE40(s32);
s32 fn_8008AE74(s32);
s32 fn_8008AE90(s32);
s32 fn_8008AEAC(s32, bAiConditionActorView *);
s32 fn_8008AEDC(s32, bAiConditionActorView *);
s32 fn_8008AF0C(s32);
s32 fn_8008AF28(s32);
s32 fn_8008AF44(s32);
s32 fn_8008AF78(s32);
s32 bAiAnyEnemyAtMostQuarterHp(void);
s32 bAiAnyEnemyAtMostHalfHp(void);
s32 bAiRoundAtLeastFive(void);
s32 bAiHasUsedStatusEffectTwice(s32);
s32 bAiHasUsedStatusEffectOnce(s32);
s32 bAiHasUsedDamageEffectTwice(s32);
s32 bAiHasUsedDamageEffectOnce(s32);
s32 bAiHasUsedHpRecoveryEffectTwice(s32);
s32 bAiHasUsedHpRecoveryEffectOnce(s32);
s32 bAiConditionAlways(void);
s32 bAiRandomRollAtMost90(void);
s32 bAiRandomRollAtMost80(void);
s32 bAiRandomRollAtMost70(void);
s32 bAiRandomRollAtMost60(void);
s32 bAiRandomRollAtMost50(void);
s32 bAiRandomRollAtMost40(void);
s32 bAiRandomRollAtMost30(void);
s32 bAiRandomRollAtMost20(void);
s32 bAiRandomRollAtMost10(void);
s32 bAiSpiritAtMostQuarter(void);
s32 bAiSpiritAtMostHalf(void);
s32 bAiSpiritIsFull(void);
s32 bAiHasNoOtherActiveEnemy(s32);
s32 fn_8008B55C(s32, bAiConditionActorView *);
s32 bAiRoundIs8(void);
s32 bAiRoundIs4(void);
s32 bAiRoundIs3(void);
s32 bAiRoundIs2(void);
s32 bAiRoundIs1(void);
s32 bAiCheckPartyOutside45(s32);
s32 bAiAnyPartyMemberAtLeast45Away(s32);
s32 bAiAnyPartyMemberAtLeast30Away(s32);
s32 bAiAllPartyMembersBeyond45(s32);
s32 bAiAllPartyMembersBeyond30(s32);
s32 bAiHasReceivedMagicDamageEffect(s32);
s32 bAiHasReceivedDamageEffect(s32);
s32 bAiHpAtMostTenth(s32, bAiConditionActorView *);
s32 bAiHpAtMostQuarter(s32, bAiConditionActorView *);
s32 bAiHpAtMostHalf(s32, bAiConditionActorView *);
s32 bAiHpIsFull(s32, bAiConditionActorView *);

#endif
