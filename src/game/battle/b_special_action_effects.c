#include "game/battle/b_special_action_effects.h"

extern UnkTask *lbl_80309700[12];
extern bSummonCleanupActionView lbl_80309174[12];
extern bSummonCleanupSkillView lbl_802AD440[];
extern s16 lbl_80309DCC[12];
extern bSummonCleanupActorView *lbl_80309DE4[12];
extern s16 lbl_80347374;

extern void bApplyEnemySummonEffect(s32, s32, s32, s32);
extern s32 battleIsSlotActive(s8);
extern void bClearActorGridFootprint(s32);
extern void bQueueStatusEffectWithDamage(s32, s32, s32, s32);
extern void bQueueActionDamage(s32, s32, s32, s32);



void bQueueStatusDamageAndSelfDefeat(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bQueueStatusEffectWithDamage(sourceSlot, targetSlot, effectMode, effectKind);
    ((bSummonCleanupWorkView *)lbl_80309700[(s16)sourceSlot]->unk24)->effectKind = 0;
    ((bSummonCleanupWorkView *)lbl_80309700[(s16)sourceSlot]->unk24)->resultAmount =
        lbl_80309DE4[(s16)sourceSlot]->currentHp;
}

void bQueueDamageAndSelfDefeat(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
    ((bSummonCleanupWorkView *)lbl_80309700[(s16)sourceSlot]->unk24)->effectKind = 0;
    ((bSummonCleanupWorkView *)lbl_80309700[(s16)sourceSlot]->unk24)->resultAmount =
        lbl_80309DE4[(s16)sourceSlot]->currentHp;
}

void bQueueFullHpAndMpRecovery(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    ((bSummonCleanupWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount =
        (s16)(lbl_80309DE4[(s16)targetSlot]->maximumHp - lbl_80309DE4[(s16)targetSlot]->currentHp);
    ((bSummonCleanupWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->secondaryResultAmount =
        (s16)(lbl_80309DE4[(s16)targetSlot]->maximumMp - lbl_80309DE4[(s16)targetSlot]->currentMp);
    ((bSummonCleanupWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = (s8)effectKind;
}
