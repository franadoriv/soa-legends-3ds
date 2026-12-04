#include "game/battle/b_action_wait.h"

/* UNIT_STATUS: Matching */

extern void bActorCheckPendingMotionChanges(void);

/* [V] Complete 80070848-800708C0 reference: signed-byte task index,
 * distinct NULL/flags routes and both original service calls. */
void bWaitForCurrentActionCompletion(void)
{
    UnkTask *currentActorTask = lbl_80309700[lbl_80347334];
    if (currentActorTask == 0) {
        lbl_8034733C = 5;
        lbl_80347338 = 0;
        bActorCheckPendingMotionChanges();
    } else if (((bTurnCompletionWorkView *)currentActorTask->unk24)->flags & 0x13) {
        lbl_8034733C = 5;
        lbl_80347338 = 0;
        bActorCheckPendingMotionChanges();
    }
}
