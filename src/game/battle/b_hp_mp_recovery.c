#include "game/battle/b_hp_mp_recovery.h"

extern UnkTask *lbl_80309700[12];
extern bActionEffectSelectionView lbl_80309174[12];
extern bItemEffectAmountsView lbl_802C7C34[];

/* ORIGINAL_BUG: bQueueHpAndMpRecovery - modes other than 4 leave mpRecovery (r9) unassigned before it is stored to the target work as a signed halfword. */
/* NON_MATCHING: bQueueHpAndMpRecovery - Three switch/pointer/temporary forms retain readonly-load and address scheduling; all modes preserve incoming R9 low bits and outgoing R7/R10/R11, with the explicit final signed casts and every write reviewed. */
void bQueueHpAndMpRecovery(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    /* [V] The original keeps incoming R9 when effectMode is not four. */
    s32 mpRecovery;
    switch (effectMode) {
    case 4: {
        s32 itemIndex = lbl_80309174[(s16)sourceSlot].actionId;
        bItemEffectAmountsView *itemDefinition;
        s16 hpRecovery;
        itemIndex -= 240;
        itemDefinition = &lbl_802C7C34[itemIndex];
        hpRecovery = itemDefinition->effectAmount;
        mpRecovery = itemDefinition->secondaryEffectAmount;
        effectMode = hpRecovery;
        break;
    }
    }
    ((bQueuedActionEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = (s16)effectMode;
    ((bQueuedActionEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->secondaryResultAmount = (s16)mpRecovery;
    ((bQueuedActionEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = (s8)effectKind;
}
