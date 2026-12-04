#include "game/battle/b_regeneration_stat_boost.h"

extern bRegenBuffActorStatsView *lbl_80309DE4[12];
extern UnkTask *lbl_80309700[12];
extern bRegenBuffActionPlanView lbl_80309174[12];
extern bRegenBuffHitResultView lbl_80309730[12];

static inline s32 bHasPhysicalAttackBoost(s32 targetIndex)
{
    return (lbl_80309DE4[targetIndex]->statEffectFlags >> 3) & 1;
}

/* UNIT_STATUS: Matching */
void bQueueRegenerationAndStatBoosts(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    u32 targetIndex = (s16)targetSlot;
    if (bHasPhysicalAttackBoost(targetIndex)) return;
    ((bRegenBuffWorkView *)lbl_80309700[targetIndex]->unk24)->resultAmount = 500;
    ((bRegenBuffWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind0 = 33;
    ((bRegenBuffWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind1 = 21;
    ((bRegenBuffWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind2 = 20;
    lbl_80309174[targetIndex].hitResult = 1;
    lbl_80309730[targetIndex].hitResult = 1;
}
