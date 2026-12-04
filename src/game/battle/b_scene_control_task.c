#include "game/battle/b_scene_control_task.h"

/* UNIT_STATUS: Matching */
#include "game/battle/b_light_defaults.h"
#include "game/system/game_util.h"

extern UnkTask *lbl_803475A8;
extern void *fn_801E1C7C(u32);
extern void *memset(void *, s32, u32);

UnkTaskCallback bSceneControlTaskCallbacks[6] = {
    (UnkTaskCallback)fn_8006B468,
    (UnkTaskCallback)fn_8006B464,
    bLightSceneControlTask,
    (UnkTaskCallback)fn_8006B460,
    0,
    0
};

s32 bSceneControlCreateTask(s16 taskKind, UnkTask **outTask, bSceneControlRequest *request, void *unusedExtra)
{
    UnkTask *task;
    u8 callbackIndex;

    (void)unusedExtra;
    switch (taskKind) {
    case 0:
        callbackIndex = 0;
        break;
    case 1:
        callbackIndex = 1;
        break;
    case 2:
        callbackIndex = 2;
        break;
    case 3:
        callbackIndex = 3;
        break;
    default:
        return 0;
    }
    *outTask = taskCreateAfterCurrent(lbl_803475A8, bSceneControlTaskCallbacks[callbackIndex]);
    task = *outTask;
    task->unk24 = fn_801E1C7C(sizeof(bSceneControlTaskWork));
    memset(task->unk24, 0, sizeof(bSceneControlTaskWork));
    if (request != 0) {
        ((bSceneControlTaskWork *)task->unk24)->control = request->control;
        task->unk19[0] = 1;
    }
    switch (taskKind) {
    case 0:
    case 1:
        memAllocFilled(&((bSceneControlTaskWork *)task->unk24)->unk8C, 3, 0);
        break;
    default:
        ((bSceneControlTaskWork *)task->unk24)->unk8C = 0;
        break;
    }
    return 1;
}
