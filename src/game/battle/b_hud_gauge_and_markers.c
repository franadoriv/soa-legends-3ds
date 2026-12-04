/* UNIT_STATUS: Matching */
#include "game/battle/b_hud_gauge_and_markers.h"
#include "game/battle/b_selection_marker.h"

extern UnkTask *lbl_8034731C, *lbl_803475A8;
extern bSelectionMarkerResource *lbl_80346AA0;
extern void bHudSpiritGaugeTask(UnkTask *);

void bHudRequestSpiritGaugeAndActorMarkersStop(void)
{
    UnkTask *task = lbl_8034731C;
    if (task != 0) {
        task->unk19[0] = 3;
        bSelectionMarkerRequestStop();
    }
}

void bHudCreateSpiritGaugeAndActorMarkers(void)
{
    lbl_8034731C = taskCreateAfterCurrent(lbl_803475A8, bHudSpiritGaugeTask);
    bSelectionMarkerCreateTask(lbl_80346AA0);
}
