#ifndef GAME_BATTLE_B_TRIPLE_STATUS_EFFECT_H
#define GAME_BATTLE_B_TRIPLE_STATUS_EFFECT_H

#include "game/battle/b_stat_modifier_effects.h"
#include "game/battle/b_spirit_effects.h"

/* [V] Overlapping statistic views and signed access widths follow the full
 * callback and actor allocation. [I] Remaining field meanings/capacities are unknown. */
typedef union bTripleStatusStatsView {
    s16 indexedValues[106];
    struct { u8 unk40[0x34]; s16 indexedValues[80]; } by74;
    struct { u8 unk40[0x40]; s16 indexedValues[74]; } by80;
    struct { u8 unk40[0x42]; s16 magicAttack; u8 unk84[0x14]; s16 magicDefense; } fixed;
} bTripleStatusStatsView;
typedef struct bTripleStatusActorView {
    u8 unk0[0x1C]; u32 statusFlags; u8 unk20[0x20]; bTripleStatusStatsView stats;
} bTripleStatusActorView;
typedef struct bTripleStatusAbilityView { u8 unk0[0x20]; s8 successThreshold; u8 unk21[15]; } bTripleStatusAbilityView;
typedef struct bTripleStatusSkillView { u8 unk0[0x1E]; s8 attackStatIndex, defenseStatIndex; u8 multiplierStatIndex; s8 successThreshold; u8 unk22[2]; } bTripleStatusSkillView;
typedef struct bTripleStatusItemView { u8 unk0[0x22]; s16 successThreshold; } bTripleStatusItemView;
typedef bStatModifierWorkView bTripleStatusWorkView;
typedef bSpiritEffectSelectionView bTripleStatusSelectionView;

typedef char bTripleStatusActorSizeCheck[sizeof(bTripleStatusActorView) == 0x114 ? 1 : -1];
typedef char bTripleStatusAbilitySizeCheck[sizeof(bTripleStatusAbilityView) == 48 ? 1 : -1];
typedef char bTripleStatusSkillSizeCheck[sizeof(bTripleStatusSkillView) == 36 ? 1 : -1];
typedef char bTripleStatusItemSizeCheck[sizeof(bTripleStatusItemView) == 36 ? 1 : -1];

void bQueueTripleStatusEffects(s32, s32, s32, s32);

#endif
