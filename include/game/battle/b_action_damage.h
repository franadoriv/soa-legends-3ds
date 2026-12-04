#ifndef GAME_BATTLE_B_ACTION_DAMAGE_H
#define GAME_BATTLE_B_ACTION_DAMAGE_H

#include "game/battle/b_stat_modifier_effects.h"
#include "game/battle/b_spirit_effects.h"

/* [V] Partial fields and row widths follow the full three-function unit. */
typedef struct bActionDamageTemplateView { u8 unk0[0x17]; s8 element; } bActionDamageTemplateView;
typedef struct bActionDamageActorView {
    u8 unk0[0x14]; u32 currentHp, maximumHp, statusFlags; u8 unk20[0x62];
    s16 magicAttack; u8 unk84[0x10]; s16 physicalAttack, physicalDefense, magicDefense;
    u8 unk9A[0x66]; s8 weaponElement; u8 unk101[15]; bActionDamageTemplateView *actorDefinition;
} bActionDamageActorView;
typedef struct bActionDamageAbilityView {
    u8 unk0[0x11]; s8 element; u8 unk12[6]; s8 effectMode; u8 unk19[3];
    s16 power; u8 unk1E[18];
} bActionDamageAbilityView;
typedef struct bActionDamageSkillView {
    u8 unk0[0x1A]; s16 power; s8 element, usesMagicStats; u8 unk1E[6];
} bActionDamageSkillView;
typedef struct bActionDamageItemView {
    u8 unk0[0x1C]; s16 power; s8 element, usesMagicDefense; u8 unk20[4];
} bActionDamageItemView;
typedef struct bActionDamageRankView { u8 unk0[0x1C]; s16 actionAttackBonus; u8 unk1E[4]; } bActionDamageRankView;
typedef bStatModifierWorkView bActionDamageWorkView;
typedef bSpiritEffectSelectionView bActionDamageSelectionView;
typedef bSpiritEffectStateView bActionDamageStateView;
typedef bSpiritEffectEncounterView bActionDamageEncounterView;

typedef char bActionDamageActorSizeCheck[sizeof(bActionDamageActorView) == 0x114 ? 1 : -1];
typedef char bActionDamageAbilitySizeCheck[sizeof(bActionDamageAbilityView) == 48 ? 1 : -1];
typedef char bActionDamageSkillSizeCheck[sizeof(bActionDamageSkillView) == 36 ? 1 : -1];
typedef char bActionDamageItemSizeCheck[sizeof(bActionDamageItemView) == 36 ? 1 : -1];
typedef char bActionDamageRankSizeCheck[sizeof(bActionDamageRankView) == 34 ? 1 : -1];

void bQueueActionDamage(s16, s16, s32, s8);
void bApplyGuardEffect(s32, s32, s32, s32);
void bNoOpActionEffect(s32, s32, s32, s32);

#endif
