#include "game/battle/b_scene_control_slots.h"

/* UNIT_STATUS: Matching */

extern void *memset(void *, s32, u32);
extern void fn_80287274(s32, s32);

s32 bSceneControlReleaseTaskSlot(UnkTask *task)
{
    bSceneControlParams *control = 0;
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < 4; slotIndex++) {
        if (lbl_80309E88[slotIndex].task == task) {
            control = lbl_80309E88[slotIndex].control;
            break;
        }
    }
    if (control == 0) {
        return 0;
    }
    switch ((u8)control->controlType) {
    case 4:
        fn_80287274(control->slotIndex + 1, 0);
        break;
    }
    memset(&lbl_80309E88[slotIndex], 0, sizeof(lbl_80309E88[slotIndex]));
    return 0;
}

s32 bSceneControlIsSlotFree(s16 slotIndex)
{
    if (slotIndex >= 4) {
        return 0;
    }
    return lbl_80309E88[slotIndex].occupied == 0;
}

void bSceneControlSetPauseState(s16 slotIndex, u32 pauseState)
{
    if (slotIndex >= 4) {
        return;
    }
    lbl_80309E88[slotIndex].pauseState = pauseState;
}

u32 bSceneControlGetPauseState(s16 slotIndex)
{
    if (slotIndex >= 4) {
        return 0;
    }
    return lbl_80309E88[slotIndex].pauseState;
}

bSceneControlParams *bSceneControlGetParams(s16 slotIndex)
{
    if (slotIndex >= 4) {
        return 0;
    }
    return lbl_80309E88[slotIndex].control;
}
