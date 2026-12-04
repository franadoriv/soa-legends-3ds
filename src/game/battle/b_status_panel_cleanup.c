#include "game/battle/b_status_panel_cleanup.h"
#include "game/battle/b_actor_action_state.h"
#include "game/battle/b_actor.h"
#include "game/battle/b_status_panel.h"

extern UnkTask *lbl_80309E24[];

/* NON_MATCHING: bStatusPanelRetireRemainingSide - Three indexed/cursor and scoped/hoisted-actorId forms retain only roster/actorState-actorId register r29/r30 exchange; complete call, signed-remainingSides, resource classification and null-slot paths were reviewed. */
void bStatusPanelRetireRemainingSide(void)
{
    s32 remainingSides = bActorClassifyRemainingSides();
    if ((s8)remainingSides != 0) {
        s8 slotIndex;
        for (slotIndex = 0; slotIndex < 12; slotIndex++) {
            UnkTask *actorTask = lbl_80309E24[slotIndex];
            if (actorTask != 0) {
                bActorWork *actorWork = actorTask->unk24;
                bActorState *actorState = actorWork->actor;
                if (bActorModelFileNameToPartyIndex(actorWork->resource->fileName) < 0) {
                    if ((s8)remainingSides == 2) {
                        s8 actorId = actorState->slotId;
                        bStatusPanelGetAnimationState(actorId);
                        bStatusPanelRequestFade(actorId, 3, 30, 1);
                    }
                } else {
                    if ((s8)remainingSides == 1) {
                        s8 actorId = actorState->slotId;
                        bStatusPanelGetAnimationState(actorId);
                        bStatusPanelRequestFade(actorId, 3, 30, 1);
                    }
                }
            }
        }
    }
}
