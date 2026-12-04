#include "game/battle/b_mp_recovery.h"

extern UnkTask *lbl_80309700[12];
extern bMpRecoverySelectionView lbl_80309174[12];
extern bMpRecoveryAbilityView lbl_802C4BF0[];
extern bMpRecoveryItemView lbl_802C7C34[];

/* ORIGINAL_BUG: bQueueMpRecovery - modes other than 1 and 4 leave mpRecovery (r7) unassigned before it is stored to the targetSlot work as a signed halfword. */
/* NON_MATCHING: bQueueMpRecovery - Three signedness/pointer/control forms retain two independent LIS/SLWI scheduling swaps; all 43 instructions, symbolic targets, branches, writes and inherited-register outputs otherwise agree. */
void bQueueMpRecovery(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    /* [V] All other modes retain incoming R7 before signed16 use. */
    s32 mpRecovery;
    switch (effectMode) {
    case 4: {
        s32 definitionIndex = lbl_80309174[(s16)sourceSlot].actionId;
        bMpRecoveryItemView *effectDefinition;
        definitionIndex -= 240;
        effectDefinition = &lbl_802C7C34[definitionIndex];
        mpRecovery = effectDefinition->mpRecovery;
        break;
    }
    case 1: {
        s32 definitionIndex = lbl_80309174[(s16)sourceSlot].actionId;
        bMpRecoveryAbilityView *effectDefinition = &lbl_802C4BF0[definitionIndex];
        mpRecovery = effectDefinition->mpRecovery;
        break;
    }
    }
    ((bMpRecoveryWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = (s16)mpRecovery;
    ((bMpRecoveryWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = (s8)effectKind;
}
