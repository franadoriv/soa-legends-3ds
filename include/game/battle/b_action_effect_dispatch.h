#ifndef GAME_BATTLE_B_ACTION_EFFECT_DISPATCH_H
#define GAME_BATTLE_B_ACTION_EFFECT_DISPATCH_H

#include "game/battle/b_spirit_effects.h"

/* [V] Field widths and row strides checked against 800683D8-80068778.
 * [I] These partial views do not establish historical structure names. */
typedef bSpiritEffectActorView bEffectDispatchActorView;
typedef bSpiritEffectSelectionView bEffectDispatchSelectionView;
typedef bSpiritEffectStateView bEffectDispatchResultStateView;
typedef bSpiritEffectEncounterView bEffectDispatchEncounterView;

typedef struct bEffectDispatchWorkView {
    u8 unk0[0x3C];
    s32 resultAmount, unk40;
    s16 effectKind0, effectKind1, effectKind2, effectKind3;
} bEffectDispatchWorkView;

typedef struct bEffectDispatchAbilityView {
    u8 unk0[0x18];
    s8 effectMode, spiritCost;
    u8 unk1A[0x16];
} bEffectDispatchAbilityView;

typedef struct bEffectDispatchSkillView {
    u8 unk0[0x15];
    u8 unk15;
    u8 unk16[0xE];
} bEffectDispatchSkillView;

typedef void (*bActionEffectHandler)(s32, s32, s32, s32);

typedef char bEffectDispatchWorkSizeCheck[sizeof(bEffectDispatchWorkView) == 0x4C ? 1 : -1];
typedef char bEffectDispatchAbilitySizeCheck[sizeof(bEffectDispatchAbilityView) == 0x30 ? 1 : -1];
typedef char bEffectDispatchSkillSizeCheck[sizeof(bEffectDispatchSkillView) == 0x24 ? 1 : -1];

s32 bDispatchActionEffect(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind);
s32 bCheckActionEffectAllowed(s32 sourceSlot, s32 targetSlot);

#endif
