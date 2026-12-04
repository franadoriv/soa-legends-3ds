#include "game/field/fld_event_hook_and_stage5555.h"
#include "game/controller.h"

u32 fldStage5555DrawVnn;
extern EventActor *lbl_80347450;
extern s32 lbl_803473A8;
extern u32 lbl_80310B3C[];
extern s32 scptTskConsumeActorTaskRequest(EventActor *);
extern s32 collisionSnapPointToSurface(EventVector *, fldEventCollisionContact *);
extern s32 texLoadTexList(EventResource *);
extern void actorDrawStaticModel(EventActor *);
extern void memFree(void *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);

/* NON_MATCHING: eventhook - pass 1: switch lowering and merged state stores differ after two forms. */
void eventhook(UnkTask *task)
{
    EventActor *actor = task->unk24;
    s32 taskRequest = scptTskConsumeActorTaskRequest(actor);
    EventVector entryProbePosition, exitProbePosition, rearmProbePosition;
    s32 entered;
    u32 eventFlag;
    switch (task->unk19[0]) {
    case 0:
    case 1:
    case 0xFE:
        if (lbl_80347450 == 0 || lbl_803473A8 == 0) {
            task->unk19[0] = 1;
            break;
        }
        /* fallthrough */
    case 2:
        if (fldEventHookInit(actor) != 0) {
            task->unk19[0] = taskRequest == 2 ? 5 : 3;
        } else {
            task->unk19[0] = 6;
        }
        break;
    case 3:
        if (taskRequest == 2) {
            task->unk19[0] = 5;
            break;
        }
        entered = 0;
        entryProbePosition.x = lbl_80347450->position.x;
        entryProbePosition.y = lbl_80347450->position.y;
        entryProbePosition.z = lbl_80347450->position.z;
        if (collisionSnapPointToSurface(&entryProbePosition, actor->collisionContact) != 0) {
            eventFlag = actor->eventFlag;
            entered = 1;
            lbl_80310B3C[eventFlag >> 5] |= 1U << (eventFlag & 31);
        }
        if (entered != 0) task->unk19[0] = 4;
        break;
    case 4:
        if (taskRequest == 2) {
            task->unk19[0] = 5;
            break;
        }
        entered = 0;
        exitProbePosition.x = lbl_80347450->position.x;
        exitProbePosition.y = lbl_80347450->position.y;
        exitProbePosition.z = lbl_80347450->position.z;
        if (collisionSnapPointToSurface(&exitProbePosition, actor->collisionContact) == 0) entered = 1;
        if (entered != 0) task->unk19[0] = 3;
        break;
    case 5:
        eventFlag = actor->eventFlag;
        if ((lbl_80310B3C[eventFlag >> 5] & (1U << (eventFlag & 31))) == 0 && taskRequest == 1) {
            entered = 0;
            rearmProbePosition.x = lbl_80347450->position.x;
            rearmProbePosition.y = lbl_80347450->position.y;
            rearmProbePosition.z = lbl_80347450->position.z;
            if (collisionSnapPointToSurface(&rearmProbePosition, actor->collisionContact) != 0) {
                eventFlag = actor->eventFlag;
                entered = 1;
                lbl_80310B3C[eventFlag >> 5] |= 1U << (eventFlag & 31);
            }
            task->unk19[0] = entered != 0 ? 4 : 3;
        }
        break;
    case 6:
        break;
    default:
        if (actor->collisionContact != 0) {
            memFree(actor->collisionContact);
            actor->collisionContact = 0;
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void vn8(UnkTask *task)
{
    EventActor *actor = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        if (actor->resource != 0) texLoadTexList(actor->resource);
        task->unk19[0] = 1;
        break;
    case 1:
        if (fldStage5555DrawVnn == 0) actorDrawStaticModel(actor);
        break;
    case 2:
    case 0xFE:
        break;
    }
}

void vnn(UnkTask *task)
{
    EventActor *actor = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        if (actor->resource != 0) texLoadTexList(actor->resource);
        task->unk19[0] = 1;
        break;
    case 1:
        if (fldStage5555DrawVnn != 0) actorDrawStaticModel(actor);
        break;
    case 2:
    case 0xFE:
        break;
    }
}

void stage5555(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
        fldStage5555DrawVnn = 0;
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (lbl_80311A60[0]->unk8 & 0x100) fldStage5555DrawVnn = ~fldStage5555DrawVnn;
        break;
    case 2:
    case 0xFE:
        break;
    }
}
