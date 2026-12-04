#include "game/battle/b_hp_drain.h"

extern bHpDrainActorView *lbl_80309DE4[12];
extern bHpDrainSelectionView lbl_80309174[12];
extern bHpDrainSkillView lbl_802AD440[];
extern UnkTask *lbl_80309700[12];

/* [V] This local ABI view explicitly carries the doubled value in R7.
 * The complete service and both rand calls preserve R7; bQueueMpRecovery can
 * consume it later. The service returns a sign-extended halfword in R3.
 * [I] This does not establish a historical fifth formal parameter. */
extern s32 bScaleAndRandomizeDamage(s32 baseDamage, s32 element,
                     bHpDrainActorView *attackerStats, bHpDrainActorView *targetStats,
                     s32 preservedR7);

/* NON_MATCHING: bQueueHpDrain - pass 1: Two scalar/expression forms emit the same 51-word body with different pre-call registers and load scheduling; service inputs, preserved R7 and the entire post-call sequence agree. */
void bQueueHpDrain(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    bHpDrainActorView *sourceActor = lbl_80309DE4[sourceSlot];
    s32 drainAmount = bScaleAndRandomizeDamage((s16)(sourceActor->unk84 * 2),
        lbl_802AD440[(s16)(lbl_80309174[sourceSlot].actionId + 0x24)].element,
        sourceActor, lbl_80309DE4[targetSlot], sourceActor->unk84 * 2);

    ((bHpDrainWorkView *)lbl_80309700[sourceSlot]->unk24)->resultAmount = drainAmount;
    ((bHpDrainWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = drainAmount;
    ((bHpDrainWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = effectKind;
}
