#include "game/battle/b_stat_modifier_effects.h"

extern UnkTask *lbl_80309700[12];
extern bStatModifierActorView *lbl_80309DE4[12];
extern void bQueueActionEffect(s32, s32, s32, s32);
extern void bQueueActionDamage(s32, s32, s32, s32);

/* NON_MATCHING: bQueueStatModifierEffect - Five complete shift/width/boolean forms retain explicit defined SLW semantics; R7/R9/R10/R11 and all effects agree, with only unconsumed R8 differing for zero-producing shift counts as checked against every callback. */
void bQueueStatModifierEffect(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bStatModifierActorView *targetActor = lbl_80309DE4[(s16)targetSlot];
    if (targetActor->statusFlags & 0x6100) goto cancel;
    {
        s8 selectedEffectKind = effectKind;
        s16 statEffectFlags = targetActor->statEffectFlags;
        u32 statEffectBitShift = (u32)(selectedEffectKind - 18);
        BOOL hasStatEffect;
        /* [V] SLW uses the low six count bits and produces zero for32..63. */
        if (statEffectBitShift & 32) hasStatEffect = 0;
        else hasStatEffect = ((u32)(s32)statEffectFlags & (1u << (statEffectBitShift & 31))) != 0;
        if (hasStatEffect) goto cancel;
        if (selectedEffectKind >= 20 && selectedEffectKind < 22) {
            if (statEffectFlags & 0x100) goto cancel;
            ((bStatModifierWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = selectedEffectKind;
            ((bStatModifierWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
        } else {
            bQueueActionEffect(sourceSlot, targetSlot, effectMode, effectKind);
        }
    }
    return;
cancel:
    ((bStatModifierWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind0 = -1;
    ((bStatModifierWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
}

void bQueueDispelAndDamage(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    bStatModifierWorkView *targetWork = (bStatModifierWorkView *)lbl_80309700[(s16)targetSlot]->unk24;
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x2100) {
        targetWork->effectKind0 = -1;
        targetWork->resultAmount = -1;
    } else {
        targetWork->effectKind1 = (s8)effectKind;
    }
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
    if ((s32)(lbl_80309DE4[(s16)targetSlot]->currentHp -
        (u32)((bStatModifierWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount) <= 0) {
        targetWork->effectKind0 = 0;
        targetWork->effectKind1 = -1;
        targetWork->effectKind2 = -1;
        targetWork->effectKind3 = -1;
    }
}

void bQueueDispel(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    ((bStatModifierWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = -1;
    if (lbl_80309DE4[targetSlot]->statusFlags & 0x2100) {
        ((bStatModifierWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind0 = -1;
    } else {
        ((bStatModifierWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind0 = effectKind;
    }
}
