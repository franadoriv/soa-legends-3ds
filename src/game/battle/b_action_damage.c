#include "game/battle/b_action_damage.h"
#include "game/system/game_state.h"

extern UnkTask *lbl_80309700[12];
extern bActionDamageActorView *lbl_80309DE4[12];
extern bActionDamageSelectionView lbl_80309174[12];
extern bActionDamageStateView lbl_80309730[12];
extern bActionDamageAbilityView lbl_802C4BF0[];
extern bActionDamageSkillView lbl_802AD440[];
extern bActionDamageItemView lbl_802C7C34[];
extern bActionDamageRankView lbl_802C8E54[];
extern bActionDamageEncounterView *lbl_80347390;
/* [V] These full services return words in R3; the caller narrows where needed. */
extern s32 playerCalcRank(void);
extern u32 shipCrewCountActiveByType(void);
extern s32 bScaleAndRandomizeDamage(s32, s32, void *, void *);

/* ORIGINAL_BUG: bQueueActionDamage - modes outside its assigning cases leave element (r26) unassigned before it is used; the value is whatever the dispatching caller left there. */
/* NON_MATCHING: bQueueActionDamage - Five complete pointer/width/statement forms retain scheduling and address choices; every formula, ordered call, inherited R26 default, retained actor, fresh reads and outgoing register is reviewed, with explicit defined32-bit product wrapping. */
void bQueueActionDamage(s16 sourceSlot, s16 targetSlot, s32 damageMode, s8 effectKind)
{
    bActionDamageActorView *attacker = lbl_80309DE4[sourceSlot];
    bActionDamageActorView *defender = lbl_80309DE4[targetSlot];
    /* [V] Default modes retain incoming R26, and use the input damageMode as baseDamage. */
    s32 element;
    s32 baseDamage = damageMode;
    s32 damage;
    bActionDamageSelectionView *targetSelection;
    u8 *targetResultState;
    switch (damageMode) {
    case 1:
        if (sourceSlot < 4) {
            bActionDamageAbilityView *effectDefinition = &lbl_802C4BF0[lbl_80309174[sourceSlot].actionId];
            s8 characterId = gameState.party[sourceSlot];
            element = effectDefinition->element;
            if (element < 0 || element > 5) element = attacker->weaponElement;
            if (effectDefinition->effectMode == 0) {
                baseDamage = (attacker->magicAttack + effectDefinition->power) * 2 - defender->magicDefense;
            } else if (characterId == 2 || characterId == 1) {
                baseDamage = (attacker->magicAttack + effectDefinition->power) * 2 - defender->magicDefense;
            } else {
                s32 physicalAttack = attacker->physicalAttack;
                if (characterId == 0) {
                    physicalAttack += lbl_802C8E54[(s8)playerCalcRank()].actionAttackBonus;
                }
                baseDamage = (s32)((u32)(physicalAttack * 2 - defender->physicalDefense) *
                    (u32)(s32)effectDefinition->power) / 10;
            }
        } else {
            bActionDamageSkillView *effectDefinition = &lbl_802AD440[lbl_80309174[sourceSlot].actionId];
            element = effectDefinition->element;
            if (effectDefinition->usesMagicStats != 0) {
                baseDamage = (attacker->magicAttack + effectDefinition->power) * 2 - defender->magicDefense;
            } else {
                baseDamage = (s32)((u32)(attacker->physicalAttack * 2 - defender->physicalDefense) *
                    (u32)(s32)effectDefinition->power) / 10;
            }
        }
        break;
    case 3: {
        u32 crewCounts;
        element = lbl_802C4BF0[60].element;
        crewCounts = shipCrewCountActiveByType();
        baseDamage = (s16)(lbl_80347390->maximumSpirit * (s32)(crewCounts & 0xFF) * 10);
        break;
    }
    case 2:
        baseDamage = lbl_80347390->maximumSpirit * 100;
        element = lbl_802C4BF0[61].element;
        break;
    case 4: {
        s32 definitionIndex = lbl_80309174[sourceSlot].actionId - 240;
        bActionDamageItemView *effectDefinition = &lbl_802C7C34[definitionIndex];
        element = effectDefinition->element;
        if (element < 0 || element > 5) element = attacker->weaponElement;
        if (effectDefinition->usesMagicDefense != 0) baseDamage = effectDefinition->power * 2 - defender->magicDefense;
        else baseDamage = effectDefinition->power * 2 - defender->physicalDefense;
        break;
    }
    case 5: {
        s16 definitionIndex = lbl_80309174[sourceSlot].actionId + 36;
        bActionDamageSkillView *effectDefinition = &lbl_802AD440[definitionIndex];
        element = effectDefinition->element;
        if (element < 0 || element > 5) element = attacker->actorDefinition->element;
        if (effectDefinition->usesMagicStats != 0) {
            baseDamage = (attacker->magicAttack + effectDefinition->power) * 2 - defender->magicDefense;
        } else {
            baseDamage = (s32)((u32)(attacker->physicalAttack * 2 - defender->physicalDefense) *
                (u32)(s32)effectDefinition->power) / 10;
        }
        break;
    }
    case 6:
    default:
        break;
    }
    damage = bScaleAndRandomizeDamage((s16)baseDamage, (s16)element, attacker, defender);
    targetSelection = &lbl_80309174[targetSlot];
    targetResultState = &lbl_80309730[targetSlot].hitResult;
    targetSelection->hitResult = 1;
    *targetResultState = 1;
    if ((s32)lbl_80309DE4[targetSlot]->currentHp <= damage) *targetResultState = 5;
    ((bActionDamageWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = damage;
    ((bActionDamageWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind0 = effectKind;
}

void bApplyGuardEffect(s32 sourceSlot, s32 targetSlot, s32 damageMode, s32 effectKind)
{
    lbl_80309DE4[(s16)targetSlot]->statusFlags |= 1;
}

void bNoOpActionEffect(s32 sourceSlot, s32 targetSlot, s32 damageMode, s32 effectKind)
{
}
