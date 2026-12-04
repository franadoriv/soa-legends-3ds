#include "game/battle/b_action_effect.h"
#include "game/battle/b_battle_calculations.h"
#include "game/system/game_state.h"

extern UnkTask *lbl_80309700[12];
extern bEffectSuccessActorView *lbl_80309DE4[12];
extern bEffectSuccessSelectionView lbl_80309174[12];
extern bEffectSuccessAbilityView lbl_802C4BF0[];
extern bEffectSuccessSkillView lbl_802AD440[];
extern bEffectSuccessItemView lbl_802C7C34[];

/* NON_MATCHING: bQueueActionEffect - Two switch/default forms retain a branch tree instead of the private jump table and extra query-argument sign extensions. */
void bQueueActionEffect(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    s32 effectCode = effectKind;
    s32 targetIndex = (s16)targetSlot;
    bEffectSuccessActorView *targetActor = lbl_80309DE4[targetIndex];
    bEffectSuccessActorView *sourceActor;
    s32 skipSuccessRoll;
    if (targetActor->statusFlags & 0x40) {
        switch ((s8)effectCode) {
        case 3: case 4: case 5: case 6: case 7: case 8:
        case 9: case 10: case 11: case 12: case 13: case 14:
        case 26: case 62:
        case 68: case 69: case 70: case 71: case 72: case 73:
            ((bEffectSuccessWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind = -1;
            ((bEffectSuccessWorkView *)lbl_80309700[targetIndex]->unk24)->resultAmount = -1;
            return;
        }
    }
    sourceActor = lbl_80309DE4[(s16)sourceSlot];
    skipSuccessRoll = 0;
    switch ((u32)effectMode) {
    case 1:
        if ((s16)sourceSlot < 4) {
            bEffectSuccessAbilityView *effectDefinition = &lbl_802C4BF0[lbl_80309174[(s16)sourceSlot].actionId];
            if (effectDefinition->effectMode == 0) {
                if ((s8)effectCode == 27) {
                    sourceSlot = sourceActor->stats.fixed.unk86;
                    targetSlot = sourceSlot;
                } else {
                    sourceSlot = sourceActor->stats.fixed.magicAttack;
                    targetSlot = targetActor->stats.fixed.magicDefense;
                }
            } else {
                s8 characterId = gameState.party[(s16)sourceSlot];
                if (characterId == 2 || characterId == 1) {
                    sourceSlot = sourceActor->stats.fixed.magicAttack;
                    targetSlot = targetActor->stats.fixed.magicDefense;
                } else {
                    sourceSlot = sourceActor->stats.fixed.physicalAttack;
                    targetSlot = targetActor->stats.fixed.physicalDefense;
                }
            }
            if (effectDefinition->multiplierStatIndex == -1) effectMode = 10;
            else effectMode = targetActor->stats.indexedValues[effectDefinition->multiplierStatIndex];
            effectKind = effectDefinition->successThreshold;
        } else {
            bEffectSuccessSkillView *effectDefinition = &lbl_802AD440[lbl_80309174[(s16)sourceSlot].actionId];
            s8 statIndex = effectDefinition->attackStatIndex;
            if (statIndex == -1) {
                skipSuccessRoll = 1;
            } else {
                if (statIndex < 16) sourceSlot = sourceActor->stats.by80.indexedValues[statIndex];
                else sourceSlot = sourceActor->stats.by74.indexedValues[statIndex];
                statIndex = effectDefinition->defenseStatIndex;
                if (statIndex < 16) targetSlot = targetActor->stats.by80.indexedValues[statIndex];
                else targetSlot = targetActor->stats.by74.indexedValues[statIndex];
                if (effectDefinition->multiplierStatIndex == -1) effectMode = 0;
                else effectMode = targetActor->stats.indexedValues[effectDefinition->multiplierStatIndex];
                effectKind = effectDefinition->successThreshold;
            }
        }
        break;
    case 4: {
        bEffectSuccessItemView *effectDefinition = &lbl_802C7C34[lbl_80309174[(s16)sourceSlot].actionId - 240];
        s8 multiplierStatIndex;
        sourceSlot = sourceActor->stats.fixed.unk86;
        targetSlot = 20;
        if ((s8)effectCode == 27) targetSlot = sourceSlot;
        multiplierStatIndex = (s8)effectDefinition->multiplierStatIndex;
        if (multiplierStatIndex == -1) effectMode = 10;
        else effectMode = targetActor->stats.indexedValues[multiplierStatIndex];
        effectKind = effectDefinition->successThreshold;
        break;
    }
    case 5: {
        s16 skillIndex = lbl_80309174[(s16)sourceSlot].actionId + 36;
        bEffectSuccessSkillView *effectDefinition = &lbl_802AD440[skillIndex];
        s8 statIndex = effectDefinition->attackStatIndex;
        if (statIndex == -1) {
            skipSuccessRoll = 1;
        } else {
            if (statIndex < 16) sourceSlot = sourceActor->stats.by80.indexedValues[statIndex];
            else sourceSlot = sourceActor->stats.by74.indexedValues[statIndex];
            statIndex = effectDefinition->defenseStatIndex;
            if (statIndex < 16) targetSlot = targetActor->stats.by80.indexedValues[statIndex];
            else targetSlot = targetActor->stats.by74.indexedValues[statIndex];
            if (effectDefinition->multiplierStatIndex == -1) effectMode = 0;
            else effectMode = targetActor->stats.indexedValues[effectDefinition->multiplierStatIndex];
            effectKind = effectDefinition->successThreshold;
        }
        break;
    }
    case 0:
        ((bEffectSuccessWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind = (s8)effectCode;
        return;
    case 2: case 3: case 6:
    default:
        break;
    }
    if (skipSuccessRoll == 1) {
        ((bEffectSuccessWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind = (s8)effectCode;
    } else if (bRollScaledEffectSuccess(sourceSlot, targetSlot, effectMode, effectKind) == 1) {
        ((bEffectSuccessWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind = (s8)effectCode;
    } else {
        ((bEffectSuccessWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind = -1;
    }
    ((bEffectSuccessWorkView *)lbl_80309700[targetIndex]->unk24)->resultAmount = -1;
}
