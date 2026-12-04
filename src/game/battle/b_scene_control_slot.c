#include "game/battle/b_scene_control_slot.h"

/* UNIT_STATUS: Matching */

void bSceneControlRegisterSlot(s16 slotIndex, bSceneControlParams *control, UnkTask *task)
{
    lbl_80309E88[slotIndex].control = control;
    lbl_80309E88[slotIndex].task = task;
    lbl_80309E88[slotIndex].pauseState = 0;
    lbl_80309E88[slotIndex].occupied = 1;
}
