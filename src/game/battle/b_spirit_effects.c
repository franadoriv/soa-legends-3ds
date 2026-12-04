#include "game/battle/b_spirit_effects.h"
#include "game/battle/b_battle_calculations.h"

extern UnkTask *lbl_80309700[12];
extern bSpiritEffectActorView *lbl_80309DE4[12];
extern bSpiritEffectSelectionView lbl_80309174[12];
extern bSpiritEffectStateView lbl_80309730[12];
extern bSpiritEffectItemView lbl_802C7C34[];
extern bSpiritEffectEncounterView *lbl_80347390;

void bQueueGuardAndSpiritRecovery(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    ((bSpiritEffectWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = 0;
    if ((lbl_80309DE4[targetSlot]->statusFlags & 0x6100) ||
        (lbl_80309DE4[targetSlot]->statusFlags & 0x1000)) {
        ((bSpiritEffectWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = -1;
    } else {
        s16 spiritGain = bGetPartyMemberSpiritGain(sourceSlot);
        ((bSpiritEffectWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = spiritGain * 2;
        ((bSpiritEffectWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = effectKind;
    }
}

void bQueueRestrictedActionEffect(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    ((bSpiritEffectWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = -1;
    if (lbl_80309DE4[targetSlot]->statusFlags & 0x6100) {
        ((bSpiritEffectWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = -1;
    } else {
        ((bSpiritEffectWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = effectKind;
    }
}

void bQueueFullSpiritRecovery(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    ((bSpiritEffectWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount =
        lbl_80347390->maximumSpirit - lbl_80347390->currentSpirit;
    ((bSpiritEffectWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = effectKind;
    lbl_80309174[targetSlot].hitResult = 1;
    lbl_80309730[targetSlot].hitResult = 1;
}

/* NON_MATCHING: bQueueSpiritRecovery - Five switch/index/type forms retain three removed dispatch instructions and an independent LIS/SLWI reorder; every memory effect and outgoing GPR agrees, and the mode3 CR0 difference has no incoming consumer in the checked game code. */
void bQueueSpiritRecovery(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    switch (effectMode) {
    case 3:
    default:
        break;
    case 4: {
        s32 itemIndex = lbl_80309174[(s16)sourceSlot].actionId;
        bSpiritEffectItemView *itemDefinition;
        itemIndex -= 240;
        itemDefinition = &lbl_802C7C34[itemIndex];
        effectMode = itemDefinition->effectAmount;
        break;
    }
    }
    ((bSpiritEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = (s16)effectMode;
    ((bSpiritEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = (s8)effectKind;
    lbl_80309174[(s16)targetSlot].hitResult = 1;
    lbl_80309730[(s16)targetSlot].hitResult = 1;
}
