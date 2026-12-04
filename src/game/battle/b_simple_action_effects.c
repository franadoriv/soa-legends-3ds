/* UNIT_STATUS: Matching */
#include "game/battle/b_simple_action_effects.h"

extern UnkTask *lbl_80309700[12];
extern bSimpleActionEffectActorView *lbl_80309DE4[12];
extern bSimpleActionEffectPlanView lbl_80309174[12];
extern bSimpleActionEffectHitResultView lbl_80309730[12];

void bQueueUnconditionalActionEffect(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bSimpleActionEffectWorkView *targetWork = lbl_80309700[(s16)targetSlot]->unk24;
    targetWork->effectKind = (s8)effectKind;
}

void bQueueStatusImmunity(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    ((bSimpleActionEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x6100) {
        ((bSimpleActionEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = -1;
    } else {
        ((bSimpleActionEffectWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = (s8)effectKind;
    }
}

void bQueueActionEffectAndMarkHit(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    s32 targetIndex = (s16)targetSlot;
    ((bSimpleActionEffectWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind = (s8)effectKind;
    lbl_80309174[targetIndex].hitResult = 1;
    lbl_80309730[targetIndex].hitResult = 1;
}
