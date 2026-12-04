/* UNIT_STATUS: Matching */
#include "game/battle/b_status_action_results.h"

extern UnkTask *lbl_80309700[12];
extern bStatusActionActorView *lbl_80309DE4[12];
extern bStatusActionSelectionView lbl_80309174[12];
extern bStatusActionResultStateView lbl_80309730[12];
extern void bQueueActionEffect(s32, s32, s32, s32);
extern void bQueueActionDamage(s32, s32, s32, s32);

void bQueueStatusEffectWithDamage(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bStatusActionWorkView *targetWork = (bStatusActionWorkView *)lbl_80309700[(s16)targetSlot]->unk24;
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x61D0) {
        targetWork->effectKind0 = -1;
        targetWork->resultAmount = -1;
        effectKind = 0;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
        targetWork->effectKind1 = targetWork->effectKind0;
        if (targetWork->effectKind0 == -1) effectKind = 0;
    }
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, effectKind);
    if ((s32)(lbl_80309DE4[(s16)targetSlot]->currentHp -
        (u32)((bStatusActionWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount) <= 0) {
        targetWork->effectKind0 = 0;
        targetWork->effectKind1 = -1;
        targetWork->effectKind2 = -1;
        targetWork->effectKind3 = -1;
    }
}

void bQueueRestrictedStatusEffect(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x61D0) {
        ((bStatusActionWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = -1;
        ((bStatusActionWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    }
}

void bQueueFullHpRecovery(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    u32 missingHp = lbl_80309DE4[targetSlot]->maximumHp - lbl_80309DE4[targetSlot]->currentHp;
    lbl_80309174[targetSlot].hitResult = 1;
    lbl_80309730[targetSlot].hitResult = 1;
    ((bStatusActionWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = (s32)missingHp;
    ((bStatusActionWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind0 = effectKind;
}
