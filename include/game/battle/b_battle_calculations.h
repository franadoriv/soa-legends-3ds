#ifndef GAME_BATTLE_B_BATTLE_CALCULATIONS_H
#define GAME_BATTLE_B_BATTLE_CALCULATIONS_H

#include "types.h"

/* [V] These signatures and offset accesses follow the unit's GEAE8P code.
 * [I] The pointed-to engine records remain incompletely understood. */
s8 bRollAttackSecondaryEffect(s16 attackerSlot, s16 targetSlot);
s16 bScaleAndRandomizeDamage(s32 baseDamage, s32 element, void *attackerStats, void *targetStats);
s16 bCalcPhysicalAttackDamage(s16 attackerSlot, s16 targetSlot, s32 hitResult, s32 baseHitResult);
s32 bGetCounterattackHitResult(void);
s32 bRollAttackHitResult(s16 attackerSlot, s16 targetSlot);
s16 bGetPartyMemberSpiritGain(s16 partySlot);
s32 compareBySecondS32(const s32 *leftRecord, const s32 *rightRecord);
void bRollEncounterInitiative(void);
s32 bRollResistedEffectSuccess(s16 attack, s16 defense, s8 resistance, s8 threshold);
s32 bRollScaledEffectSuccess(s16 attack, s16 defense, s16 effectMultiplier, s16 threshold);

#endif
