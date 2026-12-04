/* UNIT_STATUS: Matching */
#include "game/battle/b_status_revival.h"

extern UnkTask *lbl_80309700[12];
extern bStatusRevivalActorView *lbl_80309DE4[12];
extern bStatusRevivalSelectionView lbl_80309174[12];
extern bStatusRevivalStateView lbl_80309730[12];
extern void bQueueActionEffect(s32, s32, s32, s32);

void bQueueFullHpRevivalWithStatusClear(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    ((bStatusRevivalWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = -1;
    if (!(lbl_80309DE4[targetSlot]->statusFlags & 0x2100)) {
        ((bStatusRevivalWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = -1;
    } else {
        ((bStatusRevivalWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = effectKind;
        ((bStatusRevivalWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount =
            (s32)lbl_80309DE4[targetSlot]->maximumHp;
        lbl_80309174[targetSlot].hitResult = 1;
        lbl_80309730[targetSlot].hitResult = 1;
    }
}

void bQueueHalfHpRevivalWithStatusClear(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    ((bStatusRevivalWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    if (!(lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x2100)) {
        ((bStatusRevivalWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = -1;
    } else {
        bStatusRevivalWorkView *revivalWork;
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
        revivalWork = (bStatusRevivalWorkView *)lbl_80309700[(s16)targetSlot]->unk24;
        if (revivalWork->effectKind != -1) {
            revivalWork->resultAmount = (s32)lbl_80309DE4[(s16)targetSlot]->maximumHp / 2;
            lbl_80309174[(s16)targetSlot].hitResult = 1;
            lbl_80309730[(s16)targetSlot].hitResult = 1;
        }
    }
}
