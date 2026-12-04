#ifndef GAME_BATTLE_B_ACTION_EFFECT_H
#define GAME_BATTLE_B_ACTION_EFFECT_H

#include "game/battle/b_enemy_replacement_summon.h"

/* [V] Overlapping halfword views express the indexed stat loads at 0x40,
 * 0x74 and 0x80; fixed fields and the actor extent follow 800696A8-80069AE4
 * and the shared actor definition. [I] Historical stat names are unknown. */
typedef struct bEffectSuccessActorView {
    u8 unk0[0x1C];
    u32 statusFlags;
    u8 unk20[0x20];
    union {
        s16 indexedValues[0x6A];
        struct { u8 unk40[0x34]; s16 indexedValues[0x50]; } by74;
        struct { u8 unk40[0x40]; s16 indexedValues[0x4A]; } by80;
        struct {
            u8 unk40[0x42];
            s16 magicAttack;
            u8 unk84[2];
            s16 unk86;
            u8 unk88[0xC];
            s16 physicalAttack, physicalDefense, magicDefense;
        } fixed;
    } stats;
} bEffectSuccessActorView;

typedef bSummonCleanupWorkView bEffectSuccessWorkView;
typedef bSummonCleanupActionView bEffectSuccessSelectionView;

typedef struct bEffectSuccessAbilityView {
    u8 unk0[0x18];
    s8 effectMode;
    u8 unk19[6];
    s8 multiplierStatIndex, successThreshold;
    u8 unk21[0xF];
} bEffectSuccessAbilityView;

typedef struct bEffectSuccessSkillView {
    u8 unk0[0x1E];
    s8 attackStatIndex, defenseStatIndex, multiplierStatIndex, successThreshold;
    u8 unk22[2];
} bEffectSuccessSkillView;

typedef struct bEffectSuccessItemView {
    u8 unk0[0x20];
    s16 multiplierStatIndex, successThreshold;
} bEffectSuccessItemView;


typedef char bEffectSuccessActorSizeCheck[sizeof(bEffectSuccessActorView) == 0x114 ? 1 : -1];
typedef char bEffectSuccessAbilitySizeCheck[sizeof(bEffectSuccessAbilityView) == 0x30 ? 1 : -1];
typedef char bEffectSuccessSkillSizeCheck[sizeof(bEffectSuccessSkillView) == 0x24 ? 1 : -1];
typedef char bEffectSuccessItemSizeCheck[sizeof(bEffectSuccessItemView) == 0x24 ? 1 : -1];

void bQueueActionEffect(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind);

#endif
