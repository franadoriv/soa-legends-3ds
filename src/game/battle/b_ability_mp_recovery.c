#include "game/battle/b_ability_mp_recovery.h"

extern UnkTask *lbl_80309700[12];
extern bAbilityMpRecoveryActorView *lbl_80309DE4[12];
extern bAbilityMpRecoverySelectionView lbl_80309174[12];
extern bAbilityMpRecoveryDefinitionView lbl_802C4BF0[];

/* ORIGINAL_BUG: bQueueRestrictedAbilityMpRecovery - modes other than 1 leave mpRecoveryAmount (r9) unassigned before it is stored to the target's work as a signed halfword. */
/* NON_MATCHING: bQueueRestrictedAbilityMpRecovery - Four signed/raw-halfword and temporary forms retain address/GPR layout; raw mode-one load plus final signed cast preserves every output and inherited R9 low bits for every mode, with all known callback consumers reviewed. */
void bQueueRestrictedAbilityMpRecovery(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    /* [V] The original retains incoming R9 when effectMode is not one. */
    s32 mpRecoveryAmount;
    bAbilityMpRecoveryWorkView *targetWork;
    switch (effectMode) {
    case 1:
        mpRecoveryAmount = lbl_802C4BF0[lbl_80309174[(s16)sourceSlot].actionId].mpRecoveryAmount;
        break;
    }
    ((bAbilityMpRecoveryWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->resultAmount = -1;
    if (lbl_80309DE4[(s16)targetSlot]->statusFlags & 0x6100) {
        ((bAbilityMpRecoveryWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = -1;
    } else {
        ((bAbilityMpRecoveryWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind = (s8)effectKind;
    }
    targetWork = lbl_80309700[(s16)targetSlot]->unk24;
    if ((s8)effectKind == targetWork->effectKind) targetWork->resultAmount = (s16)mpRecoveryAmount;
}
