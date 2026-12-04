/* UNIT_STATUS: Matching */
#include "game/battle/b_full_hp_revival.h"

extern UnkTask *lbl_80309700[12];
extern bFullHpRevivalActorView *lbl_80309DE4[12];
extern bFullHpRevivalSelectionView lbl_80309174[12];
extern bFullHpRevivalStateView lbl_80309730[12];

void bQueueFullHpRevival(s32 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    ((bFullHpRevivalWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount =
        (s32)(lbl_80309DE4[targetSlot]->maximumHp - lbl_80309DE4[targetSlot]->currentHp);
    ((bFullHpRevivalWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = effectKind;
    lbl_80309174[targetSlot].hitResult = 1;
    lbl_80309730[targetSlot].hitResult = 1;
}
