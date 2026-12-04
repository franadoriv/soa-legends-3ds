#include "game/battle/b_light_scene_control_task.h"

/* UNIT_STATUS: Matching */

extern void *memset(void *, s32, u32);
extern void bLightApplySceneControl(bSceneControlParams *);

typedef char Control_size[(sizeof(bSceneControlParams) == 0x64) ? 1 : -1];
typedef char Work_size[(sizeof(bSceneControlTaskWork) == 0x90) ? 1 : -1];
typedef char Slot_size[(sizeof(bSceneControlSlot) == 0x10) ? 1 : -1];

static u32 slot_status(s16 index)
{
    if (index >= 4) {
        return 0;
    }
    return lbl_80309E88[index].pauseState;
}

void bLightSceneControlTask(UnkTask *task)
{
    bSceneControlParams *control = &((bSceneControlTaskWork *)task->unk24)->control;

    switch (task->unk19[0]) {
    case 0:
        memset(control, 0, sizeof(*control));
        control->slotIndex = 1;
        control->diffuseRed = 0.1f;
        control->diffuseGreen = 0.5f;
        control->diffuseBlue = 0.3f;
        control->vectorY = 60.0f;
        control->unk48 = 80.0f;
        control->attenuationDistance = 300.0f;
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        control->flags |= 0x40000000;
        task->unk19[0] = 3;
        break;
    case 3:
        bLightApplySceneControl(control);
        if (slot_status(control->slotIndex) == 1) {
            task->unk19[0] = 5;
        }
        break;
    case 5:
        if (slot_status(control->slotIndex) == 0) {
            task->unk19[0] = 3;
        }
        break;
    }
}
