#ifndef GAME_BATTLE_B_ENEMY_REPLACEMENT_SUMMON_H
#define GAME_BATTLE_B_ENEMY_REPLACEMENT_SUMMON_H

#include "game/task.h"

/* [V] Field widths and array strides checked against this unit's assembly.
 * [I] These are views of the observed fields, not recovered source types. */
typedef struct bSummonCleanupWorkView {
    u8 unk0[2];
    s16 enemyTemplateId;
    u8 unk4[0x38];
    s32 resultAmount;
    s32 secondaryResultAmount;
    s16 effectKind;
} bSummonCleanupWorkView;

typedef struct bSummonCleanupActionView {
    u8 unk0[6];
    s16 actionId;
    u8 unk8[0x18];
} bSummonCleanupActionView;

typedef struct bSummonCleanupSkillView {
    u8 unk0[0x18];
    s16 effectValue;
    u8 unk1A[0xA];
} bSummonCleanupSkillView;

typedef struct bSummonCleanupActorView {
    u8 unk0[0x14];
    u32 currentHp;
    u32 maximumHp;
    u32 statusFlags;
    u8 unk20[0xDE];
    s8 currentMp;
    s8 maximumMp;
} bSummonCleanupActorView;

typedef char bSummonCleanupActionSizeCheck[sizeof(bSummonCleanupActionView) == 0x20 ? 1 : -1];
typedef char bSummonCleanupSkillSizeCheck[sizeof(bSummonCleanupSkillView) == 0x24 ? 1 : -1];
typedef char bSummonCleanupActorSizeCheck[sizeof(bSummonCleanupActorView) == 0x100 ? 1 : -1];

void bApplyEnemyReplacementSummonEffect(s32, s32, s32, s32);
void bQueueInterruptibleHpRegeneration(s32, s32, s32, s32);
void bQueueStatusDamageAndSelfDefeat(s32, s32, s32, s32);
void bQueueDamageAndSelfDefeat(s32, s32, s32, s32);
void bQueueFullHpAndMpRecovery(s32, s32, s32, s32);

#endif
