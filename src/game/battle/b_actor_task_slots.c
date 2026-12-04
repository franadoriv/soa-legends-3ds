/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_task_slots.h"

extern UnkTask *lbl_80309E24[14];

static inline s8 findFirstEmptyTaskSlot(UnkTask **taskSlot)
{
    s8 slotIndex;
    for (slotIndex = 0; slotIndex < 14; taskSlot++, slotIndex++) {
        if (*taskSlot == 0) return slotIndex;
    }
    return slotIndex;
}

s8 bActorFindFirstEmptyTaskSlot(void)
{
    return findFirstEmptyTaskSlot(lbl_80309E24);
}
