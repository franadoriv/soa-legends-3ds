#include "game/battle/b_interruptible_hp_regeneration.h"

extern UnkTask *lbl_80309700[12];
extern bSummonCleanupActionView lbl_80309174[12];
extern bSummonCleanupSkillView lbl_802AD440[];
extern bSummonCleanupActorView *lbl_80309DE4[12];

/* NON_MATCHING: bQueueInterruptibleHpRegeneration - Two selection-addition forms retain different address registers for the typed selection and task accesses. */
void bQueueInterruptibleHpRegeneration(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    s16 skillIndex;

    sourceSlot = (s16)sourceSlot;
    skillIndex = lbl_80309174[sourceSlot].actionId;
    skillIndex += 36;
    ((bSummonCleanupWorkView *)lbl_80309700[sourceSlot]->unk24)->effectKind = (s8)effectKind;
    ((bSummonCleanupWorkView *)lbl_80309700[sourceSlot]->unk24)->resultAmount = lbl_802AD440[skillIndex].effectValue;
    lbl_80309DE4[(s16)targetSlot]->statusFlags |= 0x01000000;
    lbl_80309DE4[(s16)targetSlot]->statusFlags |= 0x400;
    lbl_80309DE4[(s16)targetSlot]->statusFlags |= 0x40000;
}
