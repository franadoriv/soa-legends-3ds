/* UNIT_STATUS: Matching */
#include "game/battle/b_ailment_cure.h"

extern UnkTask *lbl_80309700[12];
extern bAilmentCureActorView *lbl_80309DE4[12];
extern void bQueueActionEffect(s32, s32, s32, s32);

void bQueueAilmentCure(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    ((bAilmentCureWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x2100) {
        ((bAilmentCureWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = -1;
    } else if ((s8)effectKind == 30) {
        ((bAilmentCureWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = (s8)effectKind;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    }
}
