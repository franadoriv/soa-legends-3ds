#include "game/system/rdt_vibrate.h"
#include "game/memory.h"

s32 rdtVibrateActorCleanupNoOp(void *unusedTask, void *unusedActor)
{
    return 1;
}

s32 rdtVibrateActorDrawNoOp(void *unusedWork, void *unusedArgument)
{
    return 1;
}

void rdtVibrateStandalonePatternTaskUpdate(UnkTask *task)
{
    rdtVibratePatternWork *work = task->unk24;

    work->stepFrame++;
    if (work->stepFrame % (work->steps[work->stepIndex].durationFrames + 1) != 0) {
        padRumbleUpdate(work->channel, &work->motorRequest);
    } else {
        work->stepIndex++;
        if (work->steps[work->stepIndex].durationFrames == 0) {
            work->completedRepeats++;
            if (work->completedRepeats >= work->repeatCount) {
                padRumbleStop(work->channel);
                if (task->unk24 != 0) {
                    memFreeField(task->unk24);
                    task->unk24 = 0;
                }
                task->unk18 |= 0x40;
                return;
            }
            work->stepIndex = 0;
        }
        padRumbleUpdate(work->channel, &work->motorRequest);
        work->stepFrame = 0;
        work->motorRequest.strength = work->steps[work->stepIndex].strength;
        work->motorRequest.unk3 = work->steps[work->stepIndex].repeatCount;
    }
}

UnkTask *rdtVibrateStartPattern(s32 channel, rdtVibratePatternEntry *pattern)
{
    UnkTask *task;
    s32 stepIndex;
    rdtVibratePatternWork *work;
    rdtVibratePatternStep *entry;

    if (padHasRumbleMotor(channel) == 0) {
        return 0;
    }
    task = taskCreateAfterParentWithWork(lbl_80347588, rdtVibrateStandalonePatternTaskUpdate, 0x28);
    if (task == 0) {
        return 0;
    }
    if ((task->unk24 = memCallocField(1, 0x98)) == 0) {
        task->unk18 |= 0x40;
        return 0;
    }
    stepIndex = 0;
    work = task->unk24;
    work->channel = channel;
    work->stepIndex = 0;
    work->completedRepeats = 0;
    work->stepFrame = 0;
    entry = work->steps;
    for (; stepIndex < 31; entry++, pattern++, stepIndex++) {
        entry->strength = pattern->strength;
        entry->repeatCount = pattern->repeatCount;
        entry->durationFrames = pattern->durationFrames;
        if (entry->durationFrames == 0) {
            work->repeatCount = entry->repeatCount;
            work->activeEntryCount = stepIndex + 1;
            break;
        }
    }
    if (stepIndex >= 31) {
        entry[-1].durationFrames = 0;
        work->activeEntryCount = 31;
        work->repeatCount = entry[-1].repeatCount;
    }
    work->motorRequest.unk0 = 1;
    work->motorRequest.modeFlags = 0;
    work->motorRequest.unk4 = 0;
    work->motorRequest.strength = work->steps[0].strength;
    work->motorRequest.unk3 = work->steps[0].repeatCount;
    return task;
}

UnkTask *rdtVibrateStartScriptPattern(UnkTask *unusedParentTask, rdtVibrateScriptState *state)
{
    UnkTask *task;
    s32 stepIndex;
    rdtVibratePatternEntry *patternEntry;
    rdtVibratePatternWork *work;
    rdtVibratePatternStep *entry;

    if (padHasRumbleMotor(state->channel) == 0) {
        return 0;
    }
    task = taskCreateAfterParentWithWork(lbl_80347588, rdtVibrateScriptPatternTaskUpdate, 8);
    if (task == 0) {
        return 0;
    }
    task->unk24 = state;
    *(rdtVibratePatternWork **)task->unk28 = state->patternWork;
    stepIndex = 0;
    work = state->patternWork;
    patternEntry = state->pattern;
    work->channel = state->channel;
    work->stepIndex = 0;
    work->completedRepeats = 0;
    work->stepFrame = 0;
    entry = work->steps;
    for (; stepIndex < 31; entry++, stepIndex++) {
        entry->strength = patternEntry->strength;
        entry->repeatCount = patternEntry->repeatCount;
        entry->durationFrames = patternEntry->durationFrames;
        patternEntry++;
        if (entry->durationFrames == 0) {
            work->activeEntryCount = stepIndex + 1;
            work->repeatCount = entry->repeatCount;
            break;
        }
    }
    if (stepIndex >= 31) {
        entry[-1].durationFrames = 0;
        work->activeEntryCount = 31;
        work->repeatCount = entry[-1].repeatCount;
    }
    work->motorRequest.unk0 = 1;
    work->motorRequest.modeFlags = 0;
    work->motorRequest.unk4 = 0;
    work->motorRequest.strength = work->steps[0].strength;
    work->motorRequest.unk3 = work->steps[0].repeatCount;
    return task;
}

/* NON_MATCHING: PadVibration - Switch dispatch and operand allocation differ after case-exit, signedness, temporary, pointer-access, inline and scheduling probes; all states reviewed against the reference. */
void PadVibration(UnkTask *task)
{
    rdtVibrateActorWork *work = task->unk24;
    rdtVibrateScriptState *state = work->vibrationState;
    rdtVibrateResourceParameters *parameters;
    s32 requestFlag;

    if (task->unk18 & 0x20) {
        task->unk19[0] = 0xFF;
    }
    switch (task->unk19[0]) {
    case 0:
        task->unk1B = 250;
        work->scriptEffectActor = 1;
        state = memCallocField(1, 0x10);
        /* [V] The reference clears this allocation without a null check. */
        memset(state, 0, 0x10);
        if ((state->patternWork = memCallocField(1, 0x98)) == 0) {
            if (state != 0) {
                memFreeField(state);
            }
            break;
        }
        work->vibrationState = state;
        state->ownerTask = task;
        work->patternStartPending = 0;
        scptTskInit(task);
        scptTskSetActorCallback(work, 0, rdtVibrateActorDrawNoOp);
        scptTskSetActorCallback(work, 13, rdtVibrateActorCleanupNoOp);
        work->scriptContext->unk1A0 = 0;
        task->unk19[0] = 1;
        break;
    case 1:
        scptTskUpdateActor(work);
        if ((requestFlag = work->idleRequestPending) == 1) {
            work->idleRequestPending = 0;
        }
        break;
    case 2:
        if ((requestFlag = work->patternStartPending) == 1) {
            parameters = work->resource->parameters;
            state->channel = parameters->channel;
            state->pattern = parameters->pattern;
            if (state->channel >= 100) {
                state->channel = lbl_8034757C;
            }
            rdtVibrateStartScriptPattern(task, state);
            work->patternStartPending = 0;
        }
        if (scptTskUpdateActor(work) == 0 && state->patternWork->activeEntryCount == 0) {
            task->unk19[0] = 1;
            work->idleRequestPending = 1;
        }
        break;
    case 3:
    case 4:
        break;
    case 0xFF:
        if (state->patternWork != 0) {
            memFreeField(state->patternWork);
            state->patternWork = 0;
        }
        if (work->vibrationState != 0) {
            memFreeField(work->vibrationState);
            work->vibrationState = 0;
        }
        scptTskReleaseActor(work);
        task->unk18 |= 0x40;
        break;
    }
}

void rdtVibrateScriptPatternTaskUpdate(UnkTask *task)
{
    rdtVibratePatternWork *work = *(rdtVibratePatternWork **)task->unk28;
    rdtVibrateScriptState *state = task->unk24;

    if (work == 0 || state == 0) {
        debugDiagnosticNoOp(0xFFC0C0C0, rdtVibrateNullPointerMessage, rdtVibrateSourceFile, 159);
        /* [V] The reference still stores through work on this error path. */
        work->activeEntryCount = 0;
        task->unk18 |= 0x40;
        return;
    }
    if ((task->unk18 & 0x20) || state->ownerTask->unk19[0] != 2) {
        work->activeEntryCount = 0;
        task->unk18 |= 0x40;
        return;
    }
    padRumbleUpdate(state->channel, &work->motorRequest);
    /* [V] No zero-duration guard; unlike rdtVibrateStandalonePatternTaskUpdate, no extra tick. */
    if (++work->stepFrame % work->steps[work->stepIndex].durationFrames == 0) {
        if (work->steps[++work->stepIndex].durationFrames == 0) {
            if (work->repeatCount != 0) {
                if (++work->completedRepeats >= work->repeatCount) {
                    work->activeEntryCount = 0;
                    task->unk18 |= 0x40;
                    return;
                }
            }
            work->stepIndex = 0;
        }
        work->stepFrame = 0;
        work->motorRequest.strength = work->steps[work->stepIndex].strength;
        work->motorRequest.unk3 = work->steps[work->stepIndex].repeatCount;
    }
}
