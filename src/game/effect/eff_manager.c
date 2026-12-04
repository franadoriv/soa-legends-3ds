#include "game/effect/eff_manager.h"
#include "game/memory.h"

#pragma dont_inline on

typedef struct effManagerRequestCommand {
    u32 status;
    s32 scriptRecord;
} effManagerRequestCommand;

typedef struct effManagerRequestRecord {
    u32 kind;
    u32 id;
    u32 packedOrder;
    effManagerRequestCommand *requestCommand;
} effManagerRequestRecord;

/* [V] symbols.txt gives this shared state a 0x14-byte extent. */
extern struct { s32 unk0, area; u8 unk8[0xC]; } lbl_80311AC0;
extern UnkTask *mldLookupTaskById(u32 id);
extern s32 effGetParentTaskStateIndex(effManagerWork *work);
extern effManagerRequestRecord *scptEventFindLowestOrderRecord(u32 kind, u32 id);
extern void scptTskDestruct(s32 scriptRecord);
extern s32 scptTskInit(UnkTask *task);
extern s32 scptTskUpdateActor(effManagerWork *work);
extern s32 scptTskConsumeActorTaskRequest(effManagerWork *work);
extern void scptTskReleaseActor(effManagerWork *work);
extern void mldUnregisterGroup(void *ownedGroup);

void effReleaseScheduledChildren(effManagerWork *work)
{
    effManagerParameters *parameters;
    effManagerScheduleEntry *entry;
    s32 parameterWordIndex;
    u32 actorIdOffset;
    s32 parameterWordLimit;
    effManagerWork *childWork;
    UnkTask *child;
    effManagerScriptContext *scriptContext;

    parameters = work->config->parameters;
    if (parameters != 0) {
        parameterWordLimit = parameters->wordCount;
        parameterWordLimit = parameterWordLimit - 1;
        actorIdOffset = work->actorIdOffset;
        entry = parameters->entries;
        work->scheduleFrame = 0;
        for (parameterWordIndex = 1; parameterWordIndex < parameterWordLimit; ++entry, parameterWordIndex += 2) {
            child = mldLookupTaskById(actorIdOffset + entry->actorId);
            if (child != 0) {
                childWork = child->unk24;
                if (childWork->initialized == 1) {
                    scriptContext = childWork->scriptContext;
                    child->unk19[0] = 0xFF;
                    /* [V] r3 is the looked-up task. r4 holds the callback's
                     * owner while fetching its address, rather than a second
                     * formal argument: the scheduler (802265A4-BC) supplies
                     * only r3, and the actor callbacks read only that argument.
                     * Their return-register contents are unused. */
                    scriptContext->task->unk0(child);
                    if (effGetParentTaskStateIndex(childWork) == 1) {
                        ((effManagerWork *)child->unk24)->resetRequested = 1;
                        child->unk19[0] = 1;
                    }
                }
            }
        }
    }
}

/* NON_MATCHING: effResetScheduledChildren - pass 1: Loop bound, entry, actorIdOffset and constant-one registers differ after two declaration orders; all child/resetRequested paths reviewed. */
void effResetScheduledChildren(effManagerWork *work)
{
    effManagerParameters *parameters;
    effManagerScheduleEntry *entry;
    u32 actorIdOffset;
    s32 parameterWordLimit;
    s32 parameterWordIndex;
    UnkTask *child;
    effManagerWork *childWork;

    parameters = work->config->parameters;
    if (parameters != 0) {
        parameterWordLimit = parameters->wordCount - 1;
        actorIdOffset = work->actorIdOffset;
        entry = parameters->entries;
        work->scheduleFrame = 0;
        for (parameterWordIndex = 1; parameterWordIndex < parameterWordLimit; ++entry, parameterWordIndex += 2) {
            child = mldLookupTaskById(actorIdOffset + entry->actorId);
            if (child != 0) {
                childWork = child->unk24;
                if (childWork->initialized == 1 && effGetParentTaskStateIndex(childWork) == 1) {
                    ((effManagerWork *)child->unk24)->resetRequested = 1;
                    child->unk19[0] = 1;
                }
            }
        }
    }
}

/* NON_MATCHING: effStepOwnedChildSchedule - pass 1: Boolean materialization and loop registers differ after two shapes; signed scheduleFrame, null, startRequested and wrap paths reviewed. */
s32 effStepOwnedChildSchedule(effManagerWork *work, s32 unused)
{
    effManagerParameters *parameters;
    effManagerScheduleEntry *entry;
    s32 parameterWordLimit;
    u32 actorIdOffset;
    s32 parameterWordIndex;
    UnkTask *child;
    effManagerWork *childWork;

    parameters = work->config->parameters;
    if (parameters == 0) {
        return 0;
    }
    entry = parameters->entries;
    actorIdOffset = work->actorIdOffset;
    parameterWordLimit = parameters->wordCount - 1;
    for (parameterWordIndex = 1; parameterWordIndex < parameterWordLimit; ++entry, parameterWordIndex += 2) {
        if (entry->actorId != 0 && (u32)work->scheduleFrame == entry->triggerFrame) {
            child = mldLookupTaskById(actorIdOffset + entry->actorId);
            if (child != 0) {
                childWork = child->unk24;
                if ((childWork->initialized == 1) != 0 && child->unk19[0] == 1) {
                    childWork->startRequested = 1;
                    child->unk19[0] = 2;
                }
            }
        }
    }
    if (work->scheduleFrame == work->scheduleEndFrame) {
        work->scheduleFrame = 0;
        return parameters->playOnce == 0;
    }
    work->scheduleFrame = (s16)(work->scheduleFrame + 1);
    return 1;
}

/* NON_MATCHING: effStepChildSchedule - pass 1: Boolean materialization and loop registers differ after two shapes; signed scheduleFrame, null, startRequested and wrap paths reviewed. */
s32 effStepChildSchedule(effManagerWork *work, s32 unused)
{
    effManagerParameters *parameters;
    effManagerScheduleEntry *entry;
    s32 parameterWordLimit;
    u32 actorIdOffset;
    s32 parameterWordIndex;
    UnkTask *child;
    effManagerWork *childWork;

    parameters = work->config->parameters;
    if (parameters == 0) {
        return 0;
    }
    entry = parameters->entries;
    actorIdOffset = work->actorIdOffset;
    parameterWordLimit = parameters->wordCount - 1;
    for (parameterWordIndex = 1; parameterWordIndex < parameterWordLimit; ++entry, parameterWordIndex += 2) {
        if (entry->actorId != 0 && (u32)work->scheduleFrame == entry->triggerFrame) {
            child = mldLookupTaskById(actorIdOffset + entry->actorId);
            if (child != 0) {
                childWork = child->unk24;
                if ((childWork->initialized == 1) != 0 && child->unk19[0] == 1) {
                    childWork->startRequested = 1;
                    child->unk19[0] = 2;
                }
            }
        }
    }
    if (work->scheduleFrame == work->scheduleEndFrame) {
        work->scheduleFrame = 0;
        return parameters->playOnce == 0;
    }
    work->scheduleFrame = (s16)(work->scheduleFrame + 1);
    return 1;
}

/* NON_MATCHING: eff_man2 - pass 1: Switch dispatch and initialization registers differ after inline and explicit-case probes; every state and cleanup path reviewed. */
void eff_man2(UnkTask *task)
{
    effManagerWork *work = task->unk24;
    effManagerParameters *parameters;
    effManagerScheduleEntry *entry;
    u32 lastTriggerFrame;
    s32 parameterWordLimit, parameterWordIndex;
    effManagerRequestRecord *request;
    effManagerRequestCommand *requestCommand;
    u32 requestType;
    s32 inShipBattleScene;
    void *ownedGroup;

    switch (task->unk19[0]) {
    case 3:
        break;
    case 0:
        lastTriggerFrame = 0;
        work->scheduleFrame = 0;
        parameters = work->config->parameters;
        parameterWordLimit = parameters->wordCount - 1;
        entry = parameters->entries;
        for (parameterWordIndex = 1; parameterWordIndex < parameterWordLimit; ++entry, parameterWordIndex += 2) {
            if (entry->triggerFrame > lastTriggerFrame) {
                lastTriggerFrame = entry->triggerFrame;
            }
        }
        work->scheduleEndFrame = (s16)(lastTriggerFrame + 1);
        scptTskInit(task);
        work->initialized = 1;
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        request = scptEventFindLowestOrderRecord(9, (u16)work->config->id);
        if (request != 0) {
            requestCommand = request->requestCommand;
            requestCommand->status = 2;
            requestType = request->packedOrder >> 16;
            if ((s32)requestType < 3) {
                scptTskDestruct(requestCommand->scriptRecord);
            }
            switch ((s32)requestType) {
            case 1:
                task->unk19[0] = 2;
                break;
            case 2:
                effResetScheduledChildren(work);
                break;
            }
        }
        inShipBattleScene = 0;
        if (lbl_80311AC0.area >= 500 && lbl_80311AC0.area < 600) {
            inShipBattleScene = 1;
        }
        if (((u32)(-inShipBattleScene | inShipBattleScene) >> 31) == 0) {
            scptTskUpdateActor(work);
        }
        return;
    case 2:
        inShipBattleScene = 0;
        if (lbl_80311AC0.area >= 500 && lbl_80311AC0.area < 600) {
            inShipBattleScene = 1;
        }
        if (((u32)(-inShipBattleScene | inShipBattleScene) >> 31) == 0) {
            scptTskUpdateActor(work);
        }
        if (effStepOwnedChildSchedule(work, 0) == 0) {
            task->unk19[0] = 1;
        }
        switch (scptTskConsumeActorTaskRequest(work)) {
        case 2:
            effResetScheduledChildren(work);
            task->unk19[0] = 1;
            return;
        case 3:
            task->unk18 |= 0x20;
            task->unk19[0] = 4;
            return;
        }
        break;
    case 4:
        scptTskReleaseActor(work);
        effReleaseScheduledChildren(work);
        task->unk18 |= 0x40;
        mldUnregisterGroup(work->ownedGroup);
        ownedGroup = work->ownedGroup;
        if (ownedGroup != 0) {
            memFreeField(ownedGroup);
        }
        break;
    case 0xFF:
        scptTskReleaseActor(work);
        effResetScheduledChildren(work);
        task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: eff_man - pass 1: Switch dispatch and initialization registers differ after inline and explicit-case probes; every state and cleanup path reviewed. */
void eff_man(UnkTask *task)
{
    effManagerWork *work = task->unk24;
    effManagerParameters *parameters;
    effManagerScheduleEntry *entry;
    u32 lastTriggerFrame;
    s32 parameterWordLimit, parameterWordIndex;
    effManagerRequestRecord *request;
    effManagerRequestCommand *requestCommand;
    u32 requestType;
    s32 inShipBattleScene;

    switch (task->unk19[0]) {
    case 3:
        break;
    case 0:
        lastTriggerFrame = 0;
        work->scheduleFrame = 0;
        parameters = work->config->parameters;
        parameterWordLimit = parameters->wordCount - 1;
        entry = parameters->entries;
        for (parameterWordIndex = 1; parameterWordIndex < parameterWordLimit; ++entry, parameterWordIndex += 2) {
            if (entry->triggerFrame > lastTriggerFrame) {
                lastTriggerFrame = entry->triggerFrame;
            }
        }
        work->scheduleEndFrame = (s16)(lastTriggerFrame + 1);
        scptTskInit(task);
        work->initialized = 1;
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        request = scptEventFindLowestOrderRecord(9, (u16)work->config->id);
        if (request != 0) {
            requestCommand = request->requestCommand;
            requestCommand->status = 2;
            requestType = request->packedOrder >> 16;
            if ((s32)requestType < 3) {
                scptTskDestruct(requestCommand->scriptRecord);
            }
            switch ((s32)requestType) {
            case 1:
                task->unk19[0] = 2;
                break;
            case 2:
                effResetScheduledChildren(work);
                break;
            }
        }
        inShipBattleScene = 0;
        if (lbl_80311AC0.area >= 500 && lbl_80311AC0.area < 600) {
            inShipBattleScene = 1;
        }
        if (((u32)(-inShipBattleScene | inShipBattleScene) >> 31) == 0) {
            scptTskUpdateActor(work);
        }
        return;
    case 2:
        inShipBattleScene = 0;
        if (lbl_80311AC0.area >= 500 && lbl_80311AC0.area < 600) {
            inShipBattleScene = 1;
        }
        if (((u32)(-inShipBattleScene | inShipBattleScene) >> 31) == 0) {
            scptTskUpdateActor(work);
        }
        if (effStepChildSchedule(work, 0) == 0) {
            task->unk19[0] = 1;
        }
        if (scptTskConsumeActorTaskRequest(work) == 2) {
            effResetScheduledChildren(work);
            task->unk19[0] = 1;
        }
        break;
    case 4:
    case 0xFF:
        effResetScheduledChildren(work);
        scptTskReleaseActor(work);
        task->unk18 |= 0x40;
        break;
    }
}

s32 effDestroyCopiedTaskById(u16 id)
{
    UnkTask *task = mldLookupTaskById(id);
    if (task == 0) {
        return 0;
    }
    task->unk19[0] = 4;
    eff_man2(task);
    return 1;
}
