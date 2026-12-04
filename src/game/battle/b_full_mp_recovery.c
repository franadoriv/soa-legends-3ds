/* UNIT_STATUS: Matching */
#include "game/battle/b_full_mp_recovery.h"

extern UnkTask *lbl_80309700[12];
extern bFullMpRecoveryActorView *lbl_80309DE4[12];

void bQueueFullMpRecovery(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    ((bFullMpRecoveryWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount =
        (s16)(lbl_80309DE4[(s16)targetSlot]->maximumMp - lbl_80309DE4[(s16)targetSlot]->currentMp);
    ((bFullMpRecoveryWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = (s8)effectKind;
}
