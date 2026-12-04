/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_action_state.h"

extern UnkTask *lbl_80309E24[14];
extern bActorActionRecordView lbl_80309730[];
extern s32 lbl_8034733C;
extern void bActionGetActiveActorPair(s16 *, s16 *);
extern void actorPushStateHistory(bActorActionResumeState *, s8);
extern s16 bActorSelectActionDescriptor(bActorActionResumeWork *, s16, s16, s8);
extern s32 bActorPlayCurrentDescriptorMotion(UnkTask *);
extern s8 bActorModelFileNameToPartyIndex(char *);

static inline UnkTask *bActorFindResumeTaskBySlotId(s8 slotId)
{
    s8 slotIndex;
    for (slotIndex = 0; slotIndex < 14; slotIndex++) {
        UnkTask *task = lbl_80309E24[slotIndex];
        if (task != 0) {
            bActorActionResumeWork *work = task->unk24;
            if (work->actor->slotId == slotId) return lbl_80309E24[slotIndex];
        }
    }
    return 0;
}

static inline UnkTask *bActorFindResumeTaskOrDefault(s8 slotId)
{
    UnkTask *task = bActorFindResumeTaskBySlotId(slotId);
    if (task != 0) return task;
    return bActorFindResumeTaskBySlotId(0);
}

static inline s32 bActorIsSelectedForActionInline(s16 slotId)
{
    s16 primaryId, secondaryId;
    if (lbl_8034733C == 7) {
        UnkTask *task = bActorFindResumeTaskOrDefault((s8)slotId);
        bActorActionResumeWork *work = task->unk24;
        if (!(work->actor->motionFlags & 0x8000)) return 1;
    }
    bActionGetActiveActorPair(&primaryId, &secondaryId);
    if (primaryId == slotId) return 1;
    return 0;
}

s32 bActorIsSelectedForAction(s16 slotId)
{
    s32 result = 0;
    if (bActorIsSelectedForActionInline(slotId)) result = 1;
    return result;
}

static inline s8 bActorGetLastActionHistoryCode(bActorActionResumeState *actor)
{
    s8 historyIndex;
    for (historyIndex = 0; historyIndex < 10; historyIndex++) {
        if (actor->actionHistory[historyIndex] < 0) {
            if (historyIndex != 0) return actor->actionHistory[historyIndex - 1];
            return -1;
        }
    }
    return actor->actionHistory[historyIndex - 1];
}

void bActorResumeSavedAction(UnkTask *task)
{
    bActorActionResumeWork *work = task->unk24;
    bActorActionResumeState *actor = work->actor;
    s16 descriptorIndex = bActorSelectActionDescriptor(work, actor->savedActionKind, 0, 0);

    if (descriptorIndex >= 0) {
        switch (actor->actionKind) {
        case 4: {
            bActorActionResumeState *targetActor;
            UnkTask *targetTask;
            s8 targetId;
            if (bActorGetLastActionHistoryCode(actor) != 0x11) {
                if (actor->actionTask != 0) {
                    actorPushStateHistory(actor, (s8)actor->actionCode);
                    lbl_80309730[actor->slotId].actionRecorded = 1;
                }
                actor->actionCode = 0x32;
            } else actor->actionCode = 0x38;
            targetId = ((bActorActionResumeWork *)task->unk24)->actor->targetId;
            targetTask = bActorFindResumeTaskOrDefault(targetId);
            targetActor = ((bActorActionResumeWork *)targetTask->unk24)->actor;
            switch (targetActor->actionCode) {
            case 0x34: case 0x35:
                break;
            default:
                targetActor->actionCode = 0x36;
                if (targetActor->actionTask != 0) {
                    actorPushStateHistory(targetActor, (s8)targetActor->actionCode);
                    lbl_80309730[targetActor->slotId].actionRecorded = 1;
                }
                targetActor->actionCode = 0x37;
                targetActor->flags |= 0x100000;
                break;
            }
            break;
        }
        default:
            if (actor->actionTask != 0) {
                actorPushStateHistory(actor, (s8)actor->actionCode);
                lbl_80309730[actor->slotId].actionRecorded = 1;
            }
            actor->actionCode = 0x33;
            break;
        }
        actor->previousActionKind = actor->actionKind;
        actor->actionKind = actor->savedActionKind;
        actor->flags |= 0x200000;
        actor->actionPhase = 0;
        actor->previousDescriptorIndex = actor->descriptorIndex;
        actor->descriptorIndex = descriptorIndex;
        actor->actionComplete = 0;
        actor->actionFlags &= 0x7FFFFFFF;
        bActorPlayCurrentDescriptorMotion(task);
    }
}

s32 bActorClassifyRemainingSides(void)
{
    bActorActionResumeState *actor;
    s8 slotIndex;
    s8 opponentCount = 0, partyCount = 0;
    for (slotIndex = 0; slotIndex < 12; slotIndex++) {
        UnkTask *task = lbl_80309E24[slotIndex];
        if (task != 0) {
            bActorActionResumeWork *work = task->unk24;
            actor = work->actor;
            if (bActorModelFileNameToPartyIndex(work->resource->fileName) < 0) {
                if (actor->actionKind != 0xE) opponentCount++;
            } else {
                if (actor->actionKind != 0xE) partyCount++;
            }
        }
    }
    if (opponentCount == 0) return 1;
    return partyCount ? 0 : 2;
}
