/* UNIT_STATUS: Matching */
#include "game/battle/b_status_effect_results.h"

extern UnkTask *lbl_80309700[12];
extern bStatusEffectResultActorView *lbl_80309DE4[12];
extern void bQueueActionEffect(s32, s32, s32, s32);
extern void bQueueActionDamage(s32, s32, s32, s32);

void bQueueStatusEffect9(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bStatusEffectResultActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    if (targetActor->statusFlags & 0x6950) {
        ((bStatusEffectResultWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = -1;
        ((bStatusEffectResultWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    }
    if (((bStatusEffectResultWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 == (s8)effectKind) {
        targetActor->unkC = lbl_80309DE4[(s16)sourceSlot]->magicAttack;
    }
}

void bQueueStatusResetAndDamage(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bStatusEffectResultWorkView *targetWork = (bStatusEffectResultWorkView *)lbl_80309700[(s16)targetSlot]->unk24;
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x2150) {
        targetWork->effectKind0 = -1;
        targetWork->resultAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
        targetWork->effectKind1 = targetWork->effectKind0;
    }
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
    if ((s32)(lbl_80309DE4[(s16)targetSlot]->currentHp -
        (u32)((bStatusEffectResultWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount) <= 0) {
        targetWork->effectKind0 = 0;
        targetWork->effectKind1 = -1;
        targetWork->effectKind2 = -1;
        targetWork->effectKind3 = -1;
    }
}
