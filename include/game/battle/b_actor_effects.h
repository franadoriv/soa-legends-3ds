#ifndef GAME_BATTLE_B_ACTOR_EFFECTS_H
#define GAME_BATTLE_B_ACTOR_EFFECTS_H

#include "game/task.h"

/* [V] Widths, array lengths and strides checked throughout 8002BA8C-8002DD8C.
 * [I] These partial views and field names are not historical declarations. */
typedef struct bEnemyDropRule { s16 conditionMode, quantity, itemId; } bEnemyDropRule;
typedef struct bEffectEnemyDefinitionView {
    u8 unk0[0x1E]; u16 experienceReward, goldReward; u8 unk22[0x50];
    bEnemyDropRule dropRules[4];
} bEffectEnemyDefinitionView;
typedef struct bEffectActorStatsView {
    s16 unk0, unk2; u8 unk4; s8 unk5; u8 unk6, unk7;
    s16 counterattackGain, counterattackGainModifier, unkC, statEffectFlags; u32 hitFlags; s32 currentHp, maximumHp; u32 statusFlags;
    u8 unk20[8]; s16 elementMultipliers[6], elementMultiplierChanges[6], effectMultipliers[16], effectMultiplierChanges[16];
    s16 primaryStats[5], primaryStatChanges[5], combatStats[6], combatStatChanges[6]; u8 unkAC[0xC];
    s8 unkB8, unkB9; s16 baseCounterattackGain, baseElementMultipliers[6], baseEffectMultipliers[16], basePrimaryStats[5], baseCombatStats[6];
    s8 currentMp, maximumMp; u8 unk100[6], defeatCount, unk107; s16 killCount;
    u8 unk10A[6]; bEffectEnemyDefinitionView *definition;
} bEffectActorStatsView;
typedef struct bActorEffectCommand {
    s16 targetSlot, resultKind, unk4, effectKind; s32 amount, secondaryAmount;
} bActorEffectCommand;
typedef struct bEffectResultWorkView {
    u8 unk0[0x3C]; s32 amount; u8 unk40[4]; s16 effectKind, secondaryEffectKind;
} bEffectResultWorkView;
typedef struct bEffectActionPlanView {
    s32 actionKind; s8 targetSlot; u8 unk5; s16 actionId; s8 hitResult; u8 unk9[0x17];
} bEffectActionPlanView;
typedef struct bEffectSkillDefinitionView {
    u8 unk0[0x15]; u8 unk15; u8 unk16[0xE];
} bEffectSkillDefinitionView;
typedef union bEffectEncounterStateView {
    struct { s16 unk0, unk2, unk4, maximumSpirit, currentSpirit, availableSpirit, defeatedEnemyCount;
        u8 unkE[0x22]; u32 experienceReward, goldReward; } fields;
    s16 halves[0x1C];
} bEffectEncounterStateView;

void bSelectDefeatedEnemyDrop(s16);
s32 bDropCheckNever(void);
s32 bDropCheckOneInFive(void);
s32 bDropCheckOneInTen(void);
s32 bDropCheckAlways(void);
void actorHandleHpDepleted(s16);
void bDispatchActorEffect(bActorEffectCommand *);
void actorResetStatModifiers(bEffectActorStatsView *);
void actorApplyStatModifiers(bEffectActorStatsView *);

void fn_8002C010(bActorEffectCommand *, s16);
void fn_8002C0FC(bActorEffectCommand *, s16);
void fn_8002C188(bActorEffectCommand *, s16);
void fn_8002C1A8(bActorEffectCommand *, s16);
void fn_8002C210(bActorEffectCommand *, s16);
void fn_8002C28C(bActorEffectCommand *, s16);
void fn_8002C2B0(bActorEffectCommand *, s16);
void fn_8002C360(bActorEffectCommand *, s16);
void fn_8002C41C(bActorEffectCommand *, s16);
void bEffectDamageAndTryInstantDefeat(bActorEffectCommand *, s16);
void bEffectRestoreHpAndMp(bActorEffectCommand *, s16);
void bEffectRestoreMp(bActorEffectCommand *, s16);
void fn_8002C5E8(bActorEffectCommand *, s16);
void bEffectHealPartyOrDamageEnemy(bActorEffectCommand *, s16);
void fn_8002C698(bActorEffectCommand *, s16);
void bEffectReviveAndHeal(bActorEffectCommand *, s16);
void fn_8002C810(bActorEffectCommand *, s16);
void fn_8002C874(bActorEffectCommand *, s16);
void bEffectGrantStatusImmunity(bActorEffectCommand *, s16);
void bEffectGuardAndRestoreSpirit(bActorEffectCommand *, s16);
void bEffectGrantInvulnerability(bActorEffectCommand *, s16);
void fn_8002C974(bActorEffectCommand *, s16);
void fn_8002C998(bActorEffectCommand *, s16);
void fn_8002C9DC(bActorEffectCommand *, s16);
void fn_8002CA14(bActorEffectCommand *, s16);
void bEffectRestoreSpirit(bActorEffectCommand *, s16);
void fn_8002CA88(bActorEffectCommand *, s16);
void bEffectCureAilmentsPreserveBuffs(bActorEffectCommand *, s16);
void bEffectClearStatusAndHeal(bActorEffectCommand *, s16);
void bEffectWeakenCombatStats(bActorEffectCommand *, s16);
void fn_8002CDF0(bActorEffectCommand *, s16);
void bEffectLowerPhysicalDefense(bActorEffectCommand *, s16);
void bEffectLowerPhysicalAttack(bActorEffectCommand *, s16);
void bEffectRaiseCombatStats(bActorEffectCommand *, s16);
void bEffectBoostPhysicalAttackAndDefense(bActorEffectCommand *, s16);
void fn_8002D018(bActorEffectCommand *, s16);
void bEffectRaisePhysicalDefense(bActorEffectCommand *, s16);
void bEffectRaisePhysicalAttack(bActorEffectCommand *, s16);
void bEffectDispelAndDamage(bActorEffectCommand *, s16);
void bEffectDispel(bActorEffectCommand *, s16);
void bEffectNoOp15(bActorEffectCommand *, s16);
void fn_8002D3D4(bActorEffectCommand *, s16);
void fn_8002D43C(bActorEffectCommand *, s16);
void fn_8002D4A4(bActorEffectCommand *, s16);
void fn_8002D518(bActorEffectCommand *, s16);
void bEffectTryResetStatusAndDamage(bActorEffectCommand *, s16);
void bEffectResetStatus(bActorEffectCommand *, s16);
void bEffectTryInstantDefeatOrDamage(bActorEffectCommand *, s16);
void bEffectInstantDefeat(bActorEffectCommand *, s16);
void fn_8002DAC8(bActorEffectCommand *, s16);
void fn_8002DB54(bActorEffectCommand *, s16);
void bEffectRestoreHp(bActorEffectCommand *, s16);
void cmdApplyDamage(bActorEffectCommand *, s16);
void bEffectNoOp(bActorEffectCommand *, s16);

#endif
