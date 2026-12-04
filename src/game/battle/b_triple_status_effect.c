#include "game/battle/b_triple_status_effect.h"

extern UnkTask *lbl_80309700[12];
extern bTripleStatusActorView *lbl_80309DE4[12];
extern bTripleStatusSelectionView lbl_80309174[12];
extern bTripleStatusAbilityView lbl_802C4BF0[];
extern bTripleStatusSkillView lbl_802AD440[];
extern bTripleStatusItemView lbl_802C7C34[];
/* [V] The service narrows its four input words to16/16/8/8 internally. */
extern s32 bRollResistedEffectSuccess(s32, s32, s32, s32);

/* NON_MATCHING: bQueueTripleStatusEffects - Three complete signedness/parameter/index forms retain byte-temporary choices, one mode4 move and simplified dispatch; incoming R28/R27/R26, all three ordered queries and every observable register/write outcome agree after the common flag reload. */
void bQueueTripleStatusEffects(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bTripleStatusActorView *sourceActor = lbl_80309DE4[(s16)sourceSlot];
    bTripleStatusActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    /* [V] Other modes retain incoming R28/R27/R26 for these three words. */
    s32 attackStat, defenseStat, successThreshold;
    bTripleStatusWorkView *targetWork;
    switch (effectMode) {
    case 1:
        if ((s16)sourceSlot < 4) {
            bTripleStatusAbilityView *effectDefinition = &lbl_802C4BF0[lbl_80309174[(s16)sourceSlot].actionId];
            attackStat = sourceActor->stats.fixed.magicAttack;
            defenseStat = targetActor->stats.fixed.magicDefense;
            successThreshold = effectDefinition->successThreshold;
        } else {
            bTripleStatusSkillView *effectDefinition = &lbl_802AD440[lbl_80309174[(s16)sourceSlot].actionId];
            s8 statIndex = effectDefinition->attackStatIndex;
            if (statIndex < 16) attackStat = sourceActor->stats.by80.indexedValues[statIndex];
            else attackStat = sourceActor->stats.by74.indexedValues[statIndex];
            statIndex = effectDefinition->defenseStatIndex;
            if (statIndex < 16) defenseStat = targetActor->stats.by80.indexedValues[statIndex];
            else defenseStat = targetActor->stats.by74.indexedValues[statIndex];
            successThreshold = effectDefinition->successThreshold;
        }
        break;
    case 4: {
        bTripleStatusItemView *effectDefinition = &lbl_802C7C34[lbl_80309174[(s16)sourceSlot].actionId - 240];
        attackStat = 1;
        defenseStat = 1;
        successThreshold = (s8)effectDefinition->successThreshold;
        break;
    }
    case 5: {
        s16 skillIndex = lbl_80309174[(s16)sourceSlot].actionId + 36;
        bTripleStatusSkillView *effectDefinition = &lbl_802AD440[skillIndex];
        s8 statIndex = effectDefinition->attackStatIndex;
        if (statIndex < 16) attackStat = sourceActor->stats.by80.indexedValues[statIndex];
        else attackStat = sourceActor->stats.by74.indexedValues[statIndex];
        statIndex = effectDefinition->defenseStatIndex;
        if (statIndex < 16) defenseStat = targetActor->stats.by80.indexedValues[statIndex];
        else defenseStat = targetActor->stats.by74.indexedValues[statIndex];
        successThreshold = effectDefinition->successThreshold;
        break;
    }
    case 2: case 3: case 6:
    default:
        break;
    }
    targetWork = (bTripleStatusWorkView *)lbl_80309700[(s16)targetSlot]->unk24;
    targetWork->effectKind0 = -1;
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x61D0) {
        targetWork->effectKind1 = -1;
    } else if (bRollResistedEffectSuccess(attackStat, defenseStat, (s8)targetActor->stats.indexedValues[0], successThreshold) == 1) {
        targetWork->effectKind0 = (s8)effectKind;
        targetWork->effectKind1 = 3;
    } else {
        targetWork->effectKind1 = -1;
    }
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x6950) {
        targetWork->effectKind2 = -1;
    } else if (bRollResistedEffectSuccess(attackStat, defenseStat, (s8)targetActor->stats.indexedValues[3], successThreshold) == 1) {
        targetWork->effectKind0 = (s8)effectKind;
        targetWork->effectKind2 = 9;
    } else {
        targetWork->effectKind2 = -1;
    }
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x6950) {
        targetWork->effectKind3 = -1;
    } else if (bRollResistedEffectSuccess(attackStat, defenseStat, (s8)targetActor->stats.indexedValues[4], successThreshold) == 1) {
        targetWork->effectKind0 = (s8)effectKind;
        targetWork->effectKind3 = 11;
    } else {
        targetWork->effectKind3 = -1;
    }
}
