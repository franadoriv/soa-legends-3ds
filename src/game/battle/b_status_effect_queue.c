/* UNIT_STATUS: Matching */
#include "game/battle/b_status_effect_queue.h"

extern UnkTask *lbl_80309700[12];
extern bStatusEffectQueueActorView *lbl_80309DE4[12];
extern void bQueueActionEffect(s32, s32, s32, s32);

void bQueueStatusEffect14(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x7150) {
        ((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = -1;
        ((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    }
}

void bQueueStatusEffects12And13(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x6350) {
        ((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = -1;
        ((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    }
}

void bQueueStatusEffect11(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bStatusEffectQueueActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    if (targetActor->statusFlags & 0x6950) {
        ((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = -1;
        ((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    }
    if (((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 == (s8)effectKind) {
        targetActor->unkC = lbl_80309DE4[(s16)sourceSlot]->magicAttack;
    }
}

void bQueueStatusEffect10(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bStatusEffectQueueActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    if (targetActor->statusFlags & 0x6950) {
        ((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = -1;
        ((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    }
    if (((bStatusEffectQueueWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 == (s8)effectKind) {
        targetActor->unkC = lbl_80309DE4[(s16)sourceSlot]->magicAttack;
    }
}
