#include "game/battle/b_hp_regeneration.h"

extern UnkTask *lbl_80309700[12];
extern bHpRegenerationActorView *lbl_80309DE4[12];
extern bHpRegenerationSelectionView lbl_80309174[12];
extern bHpRegenerationResultStateView lbl_80309730[12];
extern bHpRegenerationAbilityView lbl_802C4BF0[];
extern bHpRegenerationItemView lbl_802C7C34[];
extern bHpRegenerationSkillView lbl_802AD440[];

/* NON_MATCHING: bQueueHpRegeneration - Four parameter/pointer/signedness forms retain six independent scheduling swaps and three removed dispatch instructions; all writes and outgoing GPRs agree, including arbitrary incoming R11 on other modes and its common signed16 use. */
void bQueueHpRegeneration(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    /* [V] Other modes retain incoming R11 until the common signed16 use. */
    s32 regenerationAmount;
    if (lbl_80309DE4[targetSlot]->statusFlags & 0x46190) {
        ((bHpRegenerationWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = -1;
        ((bHpRegenerationWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = -1;
        return;
    }
    switch (effectMode) {
    case 1:
        if (sourceSlot < 4) {
            s32 definitionIndex = lbl_80309174[sourceSlot].actionId;
            bHpRegenerationAbilityView *effectDefinition = &lbl_802C4BF0[definitionIndex];
            regenerationAmount = effectDefinition->regenerationAmount;
        } else {
            s32 definitionIndex = lbl_80309174[sourceSlot].actionId;
            bHpRegenerationSkillView *effectDefinition = &lbl_802AD440[definitionIndex];
            regenerationAmount = effectDefinition->regenerationAmount;
        }
        break;
    case 4: {
        s32 definitionIndex = lbl_80309174[sourceSlot].actionId;
        definitionIndex -= 240;
        {
            bHpRegenerationItemView *effectDefinition = &lbl_802C7C34[definitionIndex];
            regenerationAmount = effectDefinition->effectAmount;
        }
        break;
    }
    case 5: {
        s16 definitionIndex = lbl_80309174[sourceSlot].actionId + 36;
        {
            bHpRegenerationSkillView *effectDefinition = &lbl_802AD440[definitionIndex];
            regenerationAmount = effectDefinition->regenerationAmount;
        }
        break;
    }
    case 2: case 3: case 6:
    default:
        break;
    }
    ((bHpRegenerationWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = (s16)regenerationAmount;
    ((bHpRegenerationWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = effectKind;
    lbl_80309174[targetSlot].hitResult = 1;
    lbl_80309730[targetSlot].hitResult = 1;
}
