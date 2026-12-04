#include "game/battle/b_crew_action_effects.h"

extern bActionSelectionView lbl_80309174[12];
extern bActionSkillView lbl_802AD440[];
extern bActionActorView *lbl_80309DE4[12];
extern UnkTask *lbl_80309700[12];
extern s16 lbl_80309DCC[12];

extern void *fn_801E1C7C(u32 size);
extern void bPlaceActorRandomlyOnGrid(s32 slot);
extern void bCreateActorTaskAtGridPosition(s16 slot);
extern u32 shipCrewCountActiveByType(void);



void bQueueCrewActionEffect(s32 sourceSlot, s16 targetSlot, s32 effectMode)
{
    u32 crewCounts = shipCrewCountActiveByType();

    if (targetSlot <= 3) {
        if (crewCounts & 0xFF00) {
            bQueueHpRecovery(sourceSlot, targetSlot, effectMode, 0x1F);
            return;
        }
        ((bActionWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = -1;
        ((bActionWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = -1;
        return;
    }
    if ((u8)crewCounts != 0) {
        /* [V] 80069628 forwards the full sourceSlot word in R3. The callee
         * narrows it at 8006AFE0; inherited R26 remains untouched. */
#ifdef __MWERKS__
        extern void bQueueActionDamage(s32, s16, s32, s8);
#endif

        bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
        return;
    }
    ((bActionWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = -1;
    ((bActionWorkView *)lbl_80309700[targetSlot]->unk24)->resultAmount = -1;
}

void bQueueDefaultActionDamage(s16 sourceSlot, s16 targetSlot, s32 effectMode)
{
    bQueueActionDamage(sourceSlot, targetSlot, effectMode, 0);
}
