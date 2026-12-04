#include "game/battle/b_hp_recovery.h"

extern UnkTask *lbl_80309700[12];
extern bHpRecoverySelectionView lbl_80309174[12];
extern bHpRecoveryResultStateView lbl_80309730[12];
extern bHpRecoveryAbilityView lbl_802C4BF0[];
extern bHpRecoverySkillView lbl_802AD440[];
extern bHpRecoveryItemView lbl_802C7C34[];
extern bHpRecoveryEncounterView *lbl_80347390;
extern u32 shipCrewCountActiveByType(void);

/* ORIGINAL_BUG: bQueueHpRecovery - modes 2, 6 and any unlisted effectMode leave recoveryAmount (r10) unassigned before it is stored to the targetSlot work as a signed halfword. */
/* NON_MATCHING: bQueueHpRecovery - Three pointer/width/index forms retain address scheduling and one mode3 move; every effectMode preserves incoming R10 where unassigned and gives the same calls, values, writes and outgoing registers after the common tail. */
void bQueueHpRecovery(s32 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    /* [V] Other modes retain arbitrary incoming R10 before signed16 use. */
    s32 recoveryAmount;
    switch (effectMode) {
    case 1:
        if ((s16)sourceSlot < 4) {
            s32 definitionIndex = lbl_80309174[(s16)sourceSlot].actionId;
            bHpRecoveryAbilityView *effectDefinition = &lbl_802C4BF0[definitionIndex];
            recoveryAmount = effectDefinition->effectValue;
        } else {
            s32 definitionIndex = lbl_80309174[(s16)sourceSlot].actionId;
            bHpRecoverySkillView *effectDefinition = &lbl_802AD440[definitionIndex];
            recoveryAmount = effectDefinition->effectValue;
        }
        break;
    case 3: {
        u32 crewCounts = shipCrewCountActiveByType();
        s32 highByteCrewCount = (s32)((crewCounts >> 8) & 0xFF);
        recoveryAmount = lbl_80347390->maximumSpirit * highByteCrewCount * 10;
        recoveryAmount = (s16)recoveryAmount;
        break;
    }
    case 4: {
        s32 definitionIndex = lbl_80309174[(s16)sourceSlot].actionId;
        bHpRecoveryItemView *effectDefinition;
        definitionIndex -= 240;
        effectDefinition = &lbl_802C7C34[definitionIndex];
        recoveryAmount = effectDefinition->effectAmount;
        break;
    }
    case 5: {
        s16 definitionIndex = lbl_80309174[(s16)sourceSlot].actionId + 36;
        bHpRecoverySkillView *effectDefinition = &lbl_802AD440[definitionIndex];
        recoveryAmount = effectDefinition->effectValue;
        break;
    }
    case 2: case 6:
    default:
        break;
    }
    lbl_80309174[targetSlot].hitResult = 1;
    lbl_80309730[targetSlot].hitResult = 1;
    ((bHpRecoveryWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = (s16)recoveryAmount;
    ((bHpRecoveryWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = effectKind;
}
