#ifndef GAME_BATTLE_B_CREW_ACTION_EFFECTS_H
#define GAME_BATTLE_B_CREW_ACTION_EFFECTS_H

#include "game/battle/battle_setup.h"
#include "game/battle/b_hp_recovery.h"
#include "game/battle/b_action_damage.h"

/* [V] Byte/halfword fields and the 32-byte stride follow bApplyEnemySummonEffect.
 * [I] Names describe partial storage views, not historical declarations. */
typedef struct bActionSelectionView {
    u8 unk0[4];
    s8 targetSlot;
    u8 unk5;
    s16 actionId;
    u8 unk8[24];
} bActionSelectionView;

typedef battleActorStats bActionActorView;
typedef battleEnemyTemplate bActionEnemyTemplateView;
typedef bHpRecoverySkillView bActionSkillView;
typedef bHpRecoveryWorkView bActionWorkView;

typedef char bActionSelectionSizeCheck[sizeof(bActionSelectionView) == 32 ? 1 : -1];

void bApplyEnemySummonEffect(s16 source, s16 target, s32 mode, s8 kind);
void bQueueCrewActionEffect(s32 sourceSlot, s16 targetSlot, s32 effectMode);
void bQueueDefaultActionDamage(s16 sourceSlot, s16 targetSlot, s32 effectMode);

#endif
