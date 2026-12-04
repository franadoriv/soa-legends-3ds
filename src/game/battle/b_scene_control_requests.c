#include "game/battle/b_scene_control_requests.h"

extern s32 bSceneControlCreateTask(s16, UnkTask **, bSceneControlRequest *, void *);

typedef char Request_size[(sizeof(bSceneControlRequest) == 0x68) ? 1 : -1];

static s32 slot_available(s16 slotIndex)
{
    if (slotIndex >= 4) {
        return 0;
    }
    if (lbl_80309E88[slotIndex].occupied != 0) {
        return 0;
    }
    return 1;
}

static s16 request_index(bSceneControlRequest *request)
{
    if (request != 0) {
        return request->control.slotIndex;
    }
    return 1;
}

static void register_slot(s16 slotIndex, bSceneControlParams *control, UnkTask *task)
{
    lbl_80309E88[slotIndex].control = control;
    lbl_80309E88[slotIndex].task = task;
    lbl_80309E88[slotIndex].pauseState = 0;
    lbl_80309E88[slotIndex].occupied = 1;
}

/* NON_MATCHING: bSceneControlSpawnRequestTasks - Loop entry placement and two redundant branches differ. */
s32 bSceneControlSpawnRequestTasks(bSceneControlRequest *requests)
{
    bSceneControlRequest *request;
    UnkTask *task;
    s8 processedRequestCount = 0;

    if (requests == 0) {
        return 0;
    } else {
        for (request = requests; processedRequestCount < 32; request++, processedRequestCount++) {
            s16 slotIndex;
            s16 taskKind;
            void *extra;

            if (request->control.controlType < 0) {
                break;
            }
            extra = request->unk64;
            taskKind = request->control.taskKind;
            slotIndex = request_index(request);
            if (!slot_available(slotIndex)) {
                task = 0;
            } else if (bSceneControlCreateTask(taskKind, &task, request, extra) != 0) {
                register_slot(slotIndex, &((bSceneControlTaskWork *)task->unk24)->control, task);
            }
        }
        return processedRequestCount;
    }
}
