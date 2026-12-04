/* UNIT_STATUS: Matching */
#include "game/battle/b_damage_status_effects.h"

extern UnkTask *lbl_80309700[12];
extern bDamageStatusActorView *lbl_80309DE4[12];
extern void bQueueActionEffect(s32, s32, s32, s32);
extern void bQueueActionDamage(s32, s32, s32, s32);

void bQueueDamageWithEffect73(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bDamageStatusActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    bDamageStatusWorkView *targetWork = lbl_80309700[(s16)targetSlot]->unk24;
    if ((targetActor->statusFlags & 0x7150)) {
        targetWork->effectKind0 = -1;
        targetWork->damageAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
        targetWork->effectKind1 = targetWork->effectKind0;
    }
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
    if ((s32)(lbl_80309DE4[(s16)targetSlot]->currentHp -
              (u32)((bDamageStatusWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->damageAmount) <= 0) {
        targetWork->effectKind0 = 0;
        targetWork->effectKind1 = -1;
        targetWork->effectKind2 = -1;
        targetWork->effectKind3 = -1;
    }
}

void bQueueDamageWithEffect72(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bDamageStatusActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    bDamageStatusWorkView *targetWork = lbl_80309700[(s16)targetSlot]->unk24;
    if ((targetActor->statusFlags & 0x7150)) {
        targetWork->effectKind0 = -1;
        targetWork->damageAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
        targetWork->effectKind1 = targetWork->effectKind0;
    }
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
    if ((s32)(lbl_80309DE4[(s16)targetSlot]->currentHp -
              (u32)((bDamageStatusWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->damageAmount) <= 0) {
        targetWork->effectKind0 = 0;
        targetWork->effectKind1 = -1;
        targetWork->effectKind2 = -1;
        targetWork->effectKind3 = -1;
    }
}

void bQueueDamageWithEffect71(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bDamageStatusActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    bDamageStatusWorkView *targetWork = lbl_80309700[(s16)targetSlot]->unk24;
    if ((targetActor->statusFlags & 0x6350)) {
        targetWork->effectKind0 = -1;
        targetWork->damageAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
        targetWork->effectKind1 = targetWork->effectKind0;
    }
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
    if ((s32)(lbl_80309DE4[(s16)targetSlot]->currentHp -
              (u32)((bDamageStatusWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->damageAmount) <= 0) {
        targetWork->effectKind0 = 0;
        targetWork->effectKind1 = -1;
        targetWork->effectKind2 = -1;
        targetWork->effectKind3 = -1;
    }
}

void bQueueDamageWithEffect70(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    UnkTask *targetTask = lbl_80309700[(s16)targetSlot];
    bDamageStatusActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    bDamageStatusWorkView *targetWork = targetTask->unk24;
    u32 targetStatusFlags = targetActor->statusFlags;
    if ((targetStatusFlags & 0x6950) && !(targetStatusFlags & 0x800)) {
        targetWork->effectKind0 = -1;
        targetWork->damageAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
        targetWork->effectKind1 = targetWork->effectKind0;
    }
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
    if ((s32)(lbl_80309DE4[(s16)targetSlot]->currentHp -
              (u32)((bDamageStatusWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->damageAmount) <= 0) {
        targetWork->effectKind0 = 0;
        targetWork->effectKind1 = -1;
        targetWork->effectKind2 = -1;
        targetWork->effectKind3 = -1;
    }
}

void bQueueDamageWithEffect69(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bDamageStatusActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    bDamageStatusWorkView *targetWork = lbl_80309700[(s16)targetSlot]->unk24;
    if ((targetActor->statusFlags & 0x6950)) {
        targetWork->effectKind0 = -1;
        targetWork->damageAmount = -1;
    } else {
        bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
        targetWork->effectKind1 = targetWork->effectKind0;
    }
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
    if ((s32)(lbl_80309DE4[(s16)targetSlot]->currentHp -
              (u32)((bDamageStatusWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->damageAmount) <= 0) {
        targetWork->effectKind0 = 0;
        targetWork->effectKind1 = -1;
        targetWork->effectKind2 = -1;
        targetWork->effectKind3 = -1;
    }
}

void bQueueDamageWithInstantDefeatAttempt(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bDamageStatusWorkView *targetWork = lbl_80309700[(s16)targetSlot]->unk24;
    bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
    targetWork->effectKind1 = targetWork->effectKind0;
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
    if ((s32)(lbl_80309DE4[(s16)targetSlot]->currentHp -
              (u32)((bDamageStatusWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->damageAmount) <= 0) {
        targetWork->effectKind0 = 0;
        targetWork->effectKind1 = -1;
        targetWork->effectKind2 = -1;
        targetWork->effectKind3 = -1;
    }
}

