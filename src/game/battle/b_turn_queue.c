#include "game/battle/b_turn_queue.h"

/* UNIT_STATUS: Matching */

extern s32 battleIsSlotActive(s32);

typedef char bTurnQueueCommandSizeCheck[(sizeof(bTurnQueueCommandView) == 32) ? 1 : -1];
typedef char bTurnQueueActorSizeCheck[(sizeof(bTurnQueueActorView) == 0x110) ? 1 : -1];

s32 bFindNextEligibleQueuedActor(void)
{
    bTurnQueueActorView **actorStats;
    bTurnQueueCommandView *commands;
    s8 *turnCursor = lbl_803092F4;
    s32 actorSlot;
    s32 turnIndex = lbl_80347335;

    actorStats = lbl_80309DE4;
    commands = lbl_80309174;
    turnCursor += turnIndex;
    for (;;) {
        turnIndex++;
        turnCursor++;
        if (turnIndex >= 12) {
            return -1;
        }
        actorSlot = *turnCursor;
        if (actorSlot == -1) {
            return -1;
        }
        if (battleIsSlotActive(actorSlot) != 0 && (actorStats[actorSlot]->statusFlags & 0x6500) == 0 &&
            commands[actorSlot].commandKind != 11) {
            return actorSlot;
        }
    }
}
