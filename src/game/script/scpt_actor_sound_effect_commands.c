#include "game/script/scpt_actor_sound_effect_commands.h"
#include "game/memory.h"
#include "game/task.h"

extern scptActionStateView lbl_8030CEA0;
extern scptCameraShakeParameters lbl_8030CE94;
extern scptActionActor *lbl_80347450;
extern const char *lbl_80346848;
extern s32 lbl_803475B4;
extern const char lbl_802D4838[];
extern const char lbl_802D488C[], lbl_802D48A8[];
extern const char lbl_802D491C[], lbl_802D4938[];
extern const char lbl_802D4958[], lbl_802D4978[];
extern const char lbl_802D49A0[], lbl_802D49BC[];
extern const char lbl_802D4B54[], lbl_802D4B70[];
extern const char lbl_802D4B94[], lbl_802D4BB4[];
extern const char lbl_802D4BDC[], lbl_802D4BF8[];
extern const char lbl_802D4C18[], lbl_802D4C34[];
extern const char lbl_802D4C58[], lbl_802D4C74[];
__declspec(section ".sdata2") extern const char lbl_8034C198[];
__declspec(section ".sdata2") extern const char lbl_8034C1CC[], lbl_8034C1D4[];
__declspec(section ".sdata2") extern const f32 lbl_8034C1DC;

extern f32 scptAnarize(scptActionWord **);
extern void debugPrintf(const char *, ...);
extern u32 strlen(const char *);
extern char *strcpy(char *, const char *), *strcat(char *, const char *);
extern f64 ceil(f64);
extern s32 sndIsBankLoaderIdle(const char *);
extern void sndLoadBankAsync(const char *), sndLoadBank(const char *);
extern void effScreenRelease(void), sndStopAllSequencesAndStreams(void), sndStopEffectSequences(void);
extern void effScreenStartWave(s8, s8, f32, f32, f32, f32, f32);
extern void effScreenStartTransition(s8, u8, f32, f32, f32, f32, f32);
extern void scptRegisterCommandWorkEvent(scptActionRecord *, u32, u32, u32, s32, scptActionWork *);
extern s32 scptEventTryAddRecord(u32, u32, u32, void *);
extern void *scptEventFindFirstRecord(u32, u32);
extern UnkTask *mldLookupTaskById(u32);
extern void scptResolveWaypointGroundHeights(s32, scptActionWaypoint *, scptActionActor *);
extern void *curveCreateFromTimedPoints(s32, scptActionWaypoint *, scptActionVector *);
extern void *curveCreateFromSpeedWaypoints(s32, scptActionWaypoint *, scptActionVector *);
extern void curveFree(void *);
extern void fldStartHorizontalShakeFade(s32, s32, f32, f32);
extern void fldStartVerticalShakeFade(s32, s32, f32, f32);
extern void scptSetRumbleMode(s32, f32);
extern void sndStopHandle(u32), sndStopEmitterBySerialId(u32);
extern u32 sndPlaySound(s32, s8, s8), sndPlaySequence(s32, s8, s8);
extern void sndCreatePlayerEmitterTask(s32, u8, u8, u8, u32, u8, f32, f32, f32, f32);
extern void sndCreateCameraEmitterTask(s32, u8, u8, s8, u32, u8, f32, f32, f32, f32);
extern void sndCreateSequenceTask(s32, u8, u8, u32, f32, f32, f32);
/* [V] 8021730C passes r4 to 802173F4, which performs extsh. */
extern void sndFadeOutHandle(u32, s32);
extern s32 sndQueueMusicSequence(s32, s32, s32);
/* [V] 80218D80 is blr; retain the three supplied argument words. */
extern void fn_80218D80(const char *, u32, s32);

static inline s32 scriptInteger(scptActionWord **cursor)
{
    if ((*cursor)->number == 3.4028234663852886e38f) {
        (*cursor)++;
        return 0x7FFFFFFF;
    }
    return (s32)scptAnarize(cursor);
}

/* [V] These operands are evaluated even when their results are unused. */
static inline void skipExpression(scptActionWord **cursor)
{
    if ((*cursor)->number == 3.4028234663852886e38f) (*cursor)++;
    else scptAnarize(cursor);
}

/* [V] Re-entry increments a signed halfword by one, then narrows it. */
static inline void retryEntry(scptActionRecord *record, const char *diagnostic)
{
    record->requestAccepted = scptEventTryAddRecord(record->eventType, record->actorId, record->eventOrder, record->eventPayload);
    record->retryCount = (s16)(record->retryCount + 1);
    if (diagnostic != 0 && record->retryCount == 5) debugPrintf(diagnostic);
}

/* NON_MATCHING: scptCmdSoundBankWaitIdle - pass 1: typed relative-string cursor and external suffix relocation change allocation. */
s32 scptCmdSoundBankWaitIdle(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *operand = record->cursor + 1;
        record->cursor = operand + 1;
        record->continueScript = 0;
        record->work = (char *)operand + operand->word;
    }
    if (flags & 2) {
        u32 length = strlen(record->work);
        char *path = memCallocField(1, strlen(lbl_80346848) + length + 5);
        strcpy(path, lbl_80346848);
        strcat(path, record->work);
        strcat(path, lbl_8034C198);
        if (sndIsBankLoaderIdle(path) != 0) {
            record->work = 0;
            if (path != 0) memFreeField(path);
            return 0;
        }
        if (path != 0) memFreeField(path);
    }
    return (flags & 8) == 0;
}

/* NON_MATCHING: scptCmdSoundBankLoadAsync - pass 1: typed relative-string cursor and external suffix relocation change allocation. */
s16 scptCmdSoundBankLoadAsync(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *operand = record->cursor + 1;
        const char *name = (char *)operand + operand->word;
        u32 length;
        char *path;
        record->cursor = operand + 1;
        length = strlen(name);
        path = memCallocField(1, strlen(lbl_80346848) + length + 5);
        strcpy(path, lbl_80346848);
        strcat(path, name);
        strcat(path, lbl_8034C198);
        sndLoadBankAsync(path);
        if (path != 0) memFreeField(path);
    }
    return (s16)((flags >> 3) & 1);
}

s32 scptCmdScreenEffectStop(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        record->cursor++;
        effScreenRelease();
    }
    if (flags & 8) return 1;
    return 0;
}

/* NON_MATCHING: scptCmdScreenEffectStart - Floating-register allocation, byte argument extension and redundant sentinel-test elimination differ. */
s16 scptCmdScreenEffectStart(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        s8 mode = (s8)scriptInteger(&cursor);
        f32 stripStep = (f32)scriptInteger(&cursor);
        f32 frequency = scptAnarize(&cursor);
        f32 amplitudeOrScale = scptAnarize(&cursor);
        u32 periodOrFramesWord = (u32)scriptInteger(&cursor);
        s8 option = (s8)scriptInteger(&cursor);
        f32 periodOrFrames;
        if (periodOrFramesWord == 0x7FFFFFFFU) {
            switch (mode) {
            case 0:
            case 1:
            case 2:
            case 3:
                periodOrFrames = 120.0f;
                break;
            default:
                periodOrFrames = 10.0f;
                break;
            }
        } else periodOrFrames = (f32)periodOrFramesWord;
        record->cursor = cursor;
        switch (mode) {
        case 0:
        case 1:
        case 2:
        case 3:
            effScreenStartWave(mode, option, 0.49f, frequency, amplitudeOrScale, periodOrFrames, stripStep);
            break;
        case 4:
        case 5:
            effScreenStartTransition(4, (u8)option, 0.49f, 0.0f, amplitudeOrScale, periodOrFrames, 0.0f);
            break;
        }
    }
    return (s16)((flags >> 3) & 1);
}

/* NON_MATCHING: scptCmdActorChildSetPose - Typed work fields and cursor setup change stack/register allocation. */
s32 scptCmdActorChildSetPose(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.number = scptAnarize(&cursor);
        work->argument1.number = scptAnarize(&cursor);
        work->argument2.number = scptAnarize(&cursor);
        work->argument3.number = scptAnarize(&cursor);
        work->argument4.number = scptAnarize(&cursor);
        work->argument5.number = scptAnarize(&cursor);
        work->argument6.integer = scriptInteger(&cursor);
        record->cursor = cursor;
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x2E, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, 0);
        else if (work->status == 2) return 0;
    }
    return 1;
}

/* NON_MATCHING: scptCmdActorMoveTimedCurveWithRotation - Typed waypoint loops change index/register allocation. */
s32 scptCmdActorMoveTimedCurveWithRotation(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        scptActionWaypoint *allocatedWaypoints;
        u32 pointIndex;
        if (work == 0) debugPrintf(lbl_802D4838 + 0);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.word = cursor->word;
        cursor++;
        work->argument2.pointer = 0;
        allocatedWaypoints = memCallocField(1, work->argument0.word * 0x30U);
        if (allocatedWaypoints == 0) debugPrintf(lbl_802D4838 + 0x18);
        work->argument1.points = allocatedWaypoints;
        for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++) {
            work->argument1.points[pointIndex].position.x = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.y = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.z = scptAnarize(&cursor);
            work->argument1.points[pointIndex].rotationDegrees.x = scptAnarize(&cursor);
            work->argument1.points[pointIndex].rotationDegrees.y = scptAnarize(&cursor);
            work->argument1.points[pointIndex].rotationDegrees.z = scptAnarize(&cursor);
            work->argument1.points[pointIndex].speedOrDuration = scptAnarize(&cursor);
            work->argument1.points[pointIndex].secondaryMotionOrEasing = scriptInteger(&cursor);
            work->argument1.points[pointIndex].groundSelector = scriptInteger(&cursor);
        }
        record->cursor = cursor;
        {
            scptActionActor *actor;
            if (work->actorId == 0xFFFF) actor = lbl_80347450;
            else {
                UnkTask *task = mldLookupTaskById(work->actorId);
                if (task == 0) return 0;
                actor = task->unk24;
            }
            if (actor->scriptContext != 0) {
                scptActionActor *controlledActor = actor->scriptContext->actor;
                f32 savedX, savedActorY, savedZ;
                f32 *savedWaypointHeights;
                if (controlledActor == 0) controlledActor = actor;
                savedX = controlledActor->position.x;
                savedActorY = controlledActor->position.y;
                savedZ = controlledActor->position.z;
                savedWaypointHeights = memCallocField(1, work->argument0.word * 4U);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    savedWaypointHeights[pointIndex] = work->argument1.points[pointIndex].position.y;
                scptResolveWaypointGroundHeights(work->argument0.integer, work->argument1.points, controlledActor);
                work->argument2.pointer = curveCreateFromTimedPoints(work->argument0.integer, work->argument1.points, &controlledActor->position);
                if (work->argument2.pointer == 0) return 0;
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    work->argument1.points[pointIndex].position.y = savedWaypointHeights[pointIndex];
                if (savedWaypointHeights != 0) memFreeField(savedWaypointHeights);
                controlledActor->position.x = savedX;
                controlledActor->position.y = savedActorY;
                controlledActor->position.z = savedZ;
            }
        }
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            memFreeField(allocatedWaypoints);
            memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x26, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4838 + 0x34);
        else if (work->status == 2) {
            curveFree(work->argument2.pointer);
            if (work->argument1.points != 0) {
                memFreeField(work->argument1.points);
                work->argument1.points = 0;
            }
            return 0;
        }
    }
    if (flags & 8) {
        scptActionWork *work = record->work;
        if (work->argument2.pointer != 0) curveFree(work->argument2.pointer);
        if (work->argument1.points != 0) {
            memFreeField(work->argument1.points);
            work->argument1.points = 0;
        }
        return 1;
    }
    return 1;
}

/* NON_MATCHING: scptPlayMO3 - Cursor setup and the retry diagnostic test differ. */
s32 scptPlayMO3(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        if (work == 0) debugPrintf(lbl_802D488C);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.integer = scriptInteger(&cursor);
        work->argument1.integer = scriptInteger(&cursor);
        work->argument2.number = scptAnarize(&cursor);
        work->argument3.number = scptAnarize(&cursor);
        work->argument4.integer = scriptInteger(&cursor);
        {
            u32 high = (u16)scriptInteger(&cursor);
            if (work->argument3.number == 3.4028234663852886e38f) work->argument3.number = 0.0f;
            if (work->argument4.integer == 0x7FFFFFFF) work->argument4.integer = 0;
            work->argument4.word = (u16)work->argument4.word;
            work->argument4.word |= high << 16;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x25, lbl_8030CEA0.requestSerial, work);
        record->cursor = cursor;
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D48A8);
        else if (work->status == 2) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptMV2 - Typed waypoint loops change index/register allocation. */
s32 scptMV2(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        scptActionWaypoint *allocatedWaypoints;
        u32 pointIndex;
        if (work == 0) debugPrintf(lbl_802D4838 + 0x90);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.word = cursor->word;
        cursor++;
        work->argument2.pointer = 0;
        allocatedWaypoints = memCallocField(1, work->argument0.word * 0x30U);
        if (allocatedWaypoints == 0) debugPrintf(lbl_802D4838 + 0xA8);
        work->argument1.points = allocatedWaypoints;
        for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++) {
            work->argument1.points[pointIndex].position.x = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.y = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.z = scptAnarize(&cursor);
            work->argument1.points[pointIndex].rotationDegrees.x = scptAnarize(&cursor);
            work->argument1.points[pointIndex].rotationDegrees.y = scptAnarize(&cursor);
            work->argument1.points[pointIndex].rotationDegrees.z = scptAnarize(&cursor);
            work->argument1.points[pointIndex].groundSelector = 0x7FFFFFFF;
            work->argument1.points[pointIndex].speedOrDuration = scptAnarize(&cursor);
        }
        record->cursor = cursor;
        {
            scptActionActor *actor;
            if (work->actorId == 0xFFFF) actor = lbl_80347450;
            else {
                UnkTask *task = mldLookupTaskById(work->actorId);
                if (task == 0) return 0;
                actor = task->unk24;
            }
            if (actor->scriptContext != 0) {
                scptActionActor *controlledActor = actor->scriptContext->actor;
                f32 savedX, savedActorY, savedZ;
                f32 *savedWaypointHeights;
                if (controlledActor == 0) controlledActor = actor;
                savedX = controlledActor->position.x;
                savedActorY = controlledActor->position.y;
                savedZ = controlledActor->position.z;
                savedWaypointHeights = memCallocField(1, work->argument0.word * 4U);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    savedWaypointHeights[pointIndex] = work->argument1.points[pointIndex].position.y;
                scptResolveWaypointGroundHeights(work->argument0.integer, work->argument1.points, controlledActor);
                work->argument2.pointer = curveCreateFromTimedPoints(work->argument0.integer, work->argument1.points, &controlledActor->position);
                if (work->argument2.pointer == 0) return 0;
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    work->argument1.points[pointIndex].position.y = savedWaypointHeights[pointIndex];
                if (savedWaypointHeights != 0) memFreeField(savedWaypointHeights);
                controlledActor->position.x = savedX;
                controlledActor->position.y = savedActorY;
                controlledActor->position.z = savedZ;
            }
        }
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            memFreeField(allocatedWaypoints);
            memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x21, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4838 + 0xC4);
        else if (work->status == 2) {
            curveFree(work->argument2.pointer);
            if (work->argument1.points != 0) {
                memFreeField(work->argument1.points);
                work->argument1.points = 0;
            }
            return 0;
        }
    }
    if (flags & 8) {
        scptActionWork *work = record->work;
        if (work->argument2.pointer != 0) curveFree(work->argument2.pointer);
        if (work->argument1.points != 0) {
            memFreeField(work->argument1.points);
            work->argument1.points = 0;
        }
        return 1;
    }
    return 1;
}

/* NON_MATCHING: scptPlayMO2 - Cursor setup and the retry diagnostic test differ. */
s32 scptPlayMO2(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        if (work == 0) debugPrintf(lbl_802D491C);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.integer = scriptInteger(&cursor);
        work->argument1.integer = scriptInteger(&cursor);
        work->argument2.number = scptAnarize(&cursor);
        work->argument3.number = scptAnarize(&cursor);
        work->argument4.integer = scriptInteger(&cursor);
        if (work->argument3.number == 3.4028234663852886e38f) work->argument3.number = 0.0f;
        if (work->argument4.integer == 0x7FFFFFFF) work->argument4.integer = 0;
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x20, lbl_8030CEA0.requestSerial, work);
        record->cursor = cursor;
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4938);
        else if (work->status == 2) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptParentOff - Retry diagnostic addressing and its null test differ. */
s32 scptParentOff(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        if (work == 0) debugPrintf(lbl_802D4958);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->commandActorId = (u16)scriptInteger(&cursor);
        record->cursor = cursor;
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->commandActorId, 0x1A, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4978);
        else if (work->status == 2) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptParentOn - Retry diagnostic addressing and its null test differ. */
s32 scptParentOn(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        if (work == 0) debugPrintf(lbl_802D49A0);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.integer = scriptInteger(&cursor);
        work->commandActorId = (u16)scriptInteger(&cursor);
        work->argument1.number = scptAnarize(&cursor);
        work->argument2.number = scptAnarize(&cursor);
        work->argument3.number = scptAnarize(&cursor);
        work->argument4.number = scptAnarize(&cursor);
        work->argument5.number = scptAnarize(&cursor);
        work->argument6.number = scptAnarize(&cursor);
        record->cursor = cursor;
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->commandActorId, 0x19, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D49BC);
        else if (work->status == 2) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptCmdCameraShakeFadeOut - External fade-state addressing and argument scheduling differ. */
s32 scptCmdCameraShakeFadeOut(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        s32 fadeFrames = scriptInteger(&cursor);
        record->cursor = cursor;
        if (lbl_8030CE94.horizontal != 0)
            fldStartHorizontalShakeFade(fadeFrames, lbl_8030CE94.periodFrames, lbl_8030CE94.amplitude, 0.0f);
        else fldStartVerticalShakeFade(fadeFrames, lbl_8030CE94.periodFrames, lbl_8030CE94.amplitude, 0.0f);
        scptSetRumbleMode(2, (f32)fadeFrames);
    }
    if (flags & 8) return 1;
    return 0;
}

s32 scptCmdCameraShakeStart(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        s32 horizontal = scriptInteger(&cursor);
        f32 amplitude = scptAnarize(&cursor);
        s32 periodFrames;
        lbl_8030CE94.amplitude = amplitude;
        periodFrames = scriptInteger(&cursor);
        lbl_8030CE94.periodFrames = periodFrames;
        record->cursor = cursor;
        if (horizontal != 0) {
            fldStartHorizontalShakeFade(1, periodFrames, 0.0f, amplitude);
            lbl_8030CE94.horizontal = 1;
        } else {
            fldStartVerticalShakeFade(1, periodFrames, 0.0f, amplitude);
            lbl_8030CE94.horizontal = 0;
        }
        scptSetRumbleMode(1, lbl_8030CE94.amplitude);
    }
    if (flags & 8) return 1;
    return 0;
}

s32 scptCmdSoundStopAll(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        record->cursor++;
        sndStopAllSequencesAndStreams();
    }
    if (flags & 8) return 1;
    return 0;
}

s32 scptCmdSoundStopEffects(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        record->cursor++;
        sndStopEffectSequences();
    }
    if (flags & 8) return 1;
    return 0;
}

s32 scptCmdSoundStop(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        u32 soundId = (u32)scriptInteger(&cursor);
        record->cursor = cursor;
        sndStopHandle(soundId);
    }
    if (flags & 8) return 1;
    return 0;
}

s16 scptCmdSoundPlay(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        u32 priority = scriptInteger(&cursor);
        s8 bank = (s8)scriptInteger(&cursor);
        s8 sequence = (s8)scriptInteger(&cursor);
        u32 handle;
        record->cursor = cursor;
        handle = sndPlaySound(priority, bank, sequence);
        if (handle != 0) lbl_8030CEA0.lastSoundHandle = handle;
    }
    return (s16)((flags >> 3) & 1);
}

s16 scptCmdSoundStopExceptMusic(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        u32 soundId = (u32)scriptInteger(&cursor);
        record->cursor = cursor;
        if (soundId >= 3) sndStopHandle(soundId);
    }
    return (s16)((flags >> 3) & 1);
}

s32 scptCmdSoundEmitterStop(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        u32 serialId = (u32)scriptInteger(&cursor);
        record->cursor = cursor;
        sndStopEmitterBySerialId(serialId);
    }
    if (flags & 8) return 1;
    return 0;
}

/* NON_MATCHING: scptCmdSoundCreatePlayerEmitter - Register assignment and byte argument extensions differ. */
s32 scptCmdSoundCreatePlayerEmitter(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        u16 objectId = (u16)scriptInteger(&cursor);
        f32 offsetX = scptAnarize(&cursor);
        f32 offsetY = scptAnarize(&cursor);
        f32 offsetZ = scptAnarize(&cursor);
        s8 volume = (s8)scriptInteger(&cursor);
        f32 radius = scptAnarize(&cursor);
        s32 group = scriptInteger(&cursor);
        s8 bank = (s8)scriptInteger(&cursor);
        s8 sequence = (s8)scriptInteger(&cursor);
        u32 serialOutputSlot = (u32)scriptInteger(&cursor);
        record->cursor = cursor;
        serialOutputSlot = serialOutputSlot == 0x7FFFFFFFU ? 0 : serialOutputSlot + 1U;
        sndCreatePlayerEmitterTask(group, (u8)bank, (u8)sequence, (u8)volume, objectId,
                    (u8)serialOutputSlot, offsetX, offsetY, offsetZ, radius);
    }
    if (flags & 8) return 1;
    return 0;
}

/* NON_MATCHING: scptCmdSoundCreateCameraEmitter - Register assignment and byte argument extensions differ. */
s32 scptCmdSoundCreateCameraEmitter(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        u16 objectId = (u16)scriptInteger(&cursor);
        f32 offsetX = scptAnarize(&cursor);
        f32 offsetY = scptAnarize(&cursor);
        f32 offsetZ = scptAnarize(&cursor);
        s8 volume = (s8)scriptInteger(&cursor);
        f32 radius = scptAnarize(&cursor);
        s32 group = scriptInteger(&cursor);
        s8 bank = (s8)scriptInteger(&cursor);
        s8 sequence = (s8)scriptInteger(&cursor);
        u32 serialOutputSlot = (u32)scriptInteger(&cursor);
        record->cursor = cursor;
        serialOutputSlot = serialOutputSlot == 0x7FFFFFFFU ? 0 : serialOutputSlot + 1U;
        sndCreateCameraEmitterTask(group, (u8)bank, (u8)sequence, volume, objectId,
                    (u8)serialOutputSlot, offsetX, offsetY, offsetZ, radius);
    }
    if (flags & 8) return 1;
    return 0;
}

/* NON_MATCHING: scptCmdSoundCreateSequenceTask - Register assignment and byte argument extensions differ. */
s32 scptCmdSoundCreateSequenceTask(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        s32 group = scriptInteger(&cursor);
        s8 bank = (s8)scriptInteger(&cursor);
        s8 sequence = (s8)scriptInteger(&cursor);
        u32 volume = (u32)scriptInteger(&cursor);
        f32 x = scptAnarize(&cursor);
        f32 y = scptAnarize(&cursor);
        f32 z = scptAnarize(&cursor);
        record->cursor = cursor;
        sndCreateSequenceTask(group, (u8)bank, (u8)sequence, volume, x, y, z);
    }
    if (flags & 8) return 1;
    return 0;
}

s16 scptCmdSoundPlayRanked(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        s32 rank = scriptInteger(&cursor);
        s8 bank = (s8)scriptInteger(&cursor);
        s8 sequence = (s8)scriptInteger(&cursor);
        u32 handle;
        s32 priority;
        skipExpression(&cursor);
        priority = (s32)(16U - (u32)rank);
        record->cursor = cursor;
        if (priority >= 16) priority = 0;
        else if (priority < 1) priority = 1;
        handle = sndPlaySequence(priority, bank, sequence);
        if (handle != 0) lbl_8030CEA0.lastSoundHandle = handle;
    }
    return (s16)((flags >> 3) & 1);
}

/* NON_MATCHING: scptCmdSoundBankLoadWait - pass 1: typed relative-string cursor and external suffix relocation change allocation. */
s16 scptCmdSoundBankLoadWait(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *operand = record->cursor + 1;
        const char *name = (char *)operand + operand->word;
        u32 length;
        char *path;
        record->cursor = operand + 1;
        length = strlen(name);
        path = memCallocField(1, strlen(lbl_80346848) + length + 5);
        strcpy(path, lbl_80346848);
        strcat(path, name);
        strcat(path, lbl_8034C198);
        sndLoadBank(path);
        if (path != 0) memFreeField(path);
    }
    return (s16)((flags >> 3) & 1);
}

s32 scptCmdBgmFadeOut(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        s16 frames = (s16)scriptInteger(&cursor);
        f32 millisecondsPerFrame, milliseconds, roundedMilliseconds;
        if (frames <= 0) frames = 1;
        millisecondsPerFrame = 16.666666f * (f32)lbl_803475B4;
        milliseconds = (f32)frames * millisecondsPerFrame;
        roundedMilliseconds = (f32)ceil((f64)milliseconds);
        sndFadeOutHandle(1, (s32)roundedMilliseconds);
        record->cursor = cursor;
    }
    if (flags & 8) return 1;
    return 0;
}

s32 scptCmdBgmRequest(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        s8 bank = (s8)scriptInteger(&cursor);
        s8 sequence = (s8)scriptInteger(&cursor);
        skipExpression(&cursor);
        record->cursor = cursor;
        sndQueueMusicSequence(0, bank, sequence);
    }
    if (flags & 8) return 1;
    return 0;
}

/* NON_MATCHING: scptCmdSoundBankPairLoadStub - Typed relative string and external suffix pools change allocation. */
s16 scptCmdSoundBankPairLoadStub(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        s32 bankId = scriptInteger(&cursor);
        scptActionWord *operand = cursor;
        const char *name = (char *)operand + operand->word;
        u32 length;
        char *mpbPath, *msbPath;
        cursor++;
        record->cursor = cursor;
        length = strlen(name);
        mpbPath = memCallocField(1, strlen(lbl_80346848) + length + 5);
        strcpy(mpbPath, lbl_80346848);
        strcat(mpbPath, name);
        strcat(mpbPath, lbl_8034C1CC);
        length = strlen(name);
        msbPath = memCallocField(1, strlen(lbl_80346848) + length + 4);
        strcpy(msbPath, lbl_80346848);
        strcat(msbPath, name);
        strcat(msbPath, lbl_8034C1D4);
        fn_80218D80(mpbPath, 0x42504D53, bankId);
        fn_80218D80(msbPath, 0x42534D53, bankId);
        if (mpbPath != 0) memFreeField(mpbPath);
        if (msbPath != 0) memFreeField(msbPath);
    }
    return (s16)((flags >> 3) & 1);
}

/* NON_MATCHING: scptMVJ - Typed three-point payload and diagnostic address reuse change allocation. */
s32 scptMVJ(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        scptActionWaypoint *landingWaypoint, *jumpWaypoints;
        if (work == 0) debugPrintf(lbl_802D4838 + 0x1A8);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.word = 1;
        landingWaypoint = memCallocField(1, 0x30);
        if (landingWaypoint == 0) debugPrintf(lbl_802D4838 + 0x1C0);
        work->argument6.points = landingWaypoint;
        jumpWaypoints = memCallocField(1, 0x90);
        /* [V] 801FA704 tests the earlier 0x30 allocation again. */
        if (landingWaypoint == 0) debugPrintf(lbl_802D4838 + 0x1DC);
        work->argument7.points = jumpWaypoints;
        work->argument7.points[1].groundSelector = scriptInteger(&cursor);
        work->argument7.points[0].position.x = scptAnarize(&cursor);
        work->argument7.points[0].position.y = scptAnarize(&cursor);
        work->argument7.points[0].position.z = scptAnarize(&cursor);
        work->argument7.points[0].speedOrDuration = 3.4028234663852886e38f;
        work->argument7.points[0].motionId = scriptInteger(&cursor);
        work->argument7.points[0].secondaryMotionOrEasing = scriptInteger(&cursor);
        work->argument7.points[0].motionRateDivisor = scptAnarize(&cursor);
        work->argument7.points[0].groundSelector = scriptInteger(&cursor);
        work->argument7.points[0].motionFlags = 1;
        work->argument7.points[1].position.x = 3.4028234663852886e38f;
        work->argument7.points[1].position.y = scptAnarize(&cursor);
        work->argument7.points[1].position.z = 3.4028234663852886e38f;
        work->argument7.points[1].speedOrDuration = 3.4028234663852886e38f;
        work->argument7.points[1].motionId = scriptInteger(&cursor);
        work->argument7.points[1].secondaryMotionOrEasing = scriptInteger(&cursor);
        work->argument7.points[1].motionRateDivisor = scptAnarize(&cursor);
        work->argument7.points[1].motionFlags = 1;
        work->argument7.points[2].position.x = scptAnarize(&cursor);
        work->argument7.points[2].position.y = scptAnarize(&cursor);
        work->argument7.points[2].position.z = scptAnarize(&cursor);
        work->argument7.points[2].speedOrDuration = 3.4028234663852886e38f;
        work->argument7.points[2].motionId = scriptInteger(&cursor);
        work->argument7.points[2].secondaryMotionOrEasing = scriptInteger(&cursor);
        work->argument7.points[2].motionRateDivisor = scptAnarize(&cursor);
        work->argument7.points[2].groundSelector = scriptInteger(&cursor);
        work->argument7.points[2].motionFlags = 1;
        record->cursor = cursor;
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            memFreeField(landingWaypoint);
            memFreeField(jumpWaypoints);
            memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x18, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4838 + 0x1FC);
        else if (work->status == 2) {
            if (work->argument6.pointer != 0) {
                memFreeField(work->argument6.pointer);
                work->argument6.pointer = 0;
            }
            if (work->argument7.pointer != 0) {
                memFreeField(work->argument7.pointer);
                work->argument7.pointer = 0;
            }
            return 0;
        }
    }
    if (flags & 8) {
        scptActionWork *work = record->work;
        if (work->argument6.pointer != 0) {
            memFreeField(work->argument6.pointer);
            work->argument6.pointer = 0;
        }
        if (work->argument7.pointer != 0) {
            memFreeField(work->argument7.pointer);
            work->argument7.pointer = 0;
        }
        return 1;
    }
    return 1;
}

/* NON_MATCHING: scptMVSF - Typed waypoint loops change index/register allocation. */
s32 scptMVSF(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        scptActionWaypoint *allocatedWaypoints;
        u32 pointIndex;
        if (work == 0) debugPrintf(lbl_802D4838 + 0x21C);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.word = cursor->word;
        cursor++;
        work->argument2.pointer = 0;
        allocatedWaypoints = memCallocField(1, work->argument0.word * 0x30U);
        if (allocatedWaypoints == 0) debugPrintf(lbl_802D4838 + 0x234);
        work->argument1.points = allocatedWaypoints;
        for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++) {
            work->argument1.points[pointIndex].position.x = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.y = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.z = scptAnarize(&cursor);
            work->argument1.points[pointIndex].speedOrDuration = scptAnarize(&cursor);
            work->argument1.points[pointIndex].motionId = scriptInteger(&cursor);
            work->argument1.points[pointIndex].secondaryMotionOrEasing = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionRateDivisor = scptAnarize(&cursor);
            work->argument1.points[pointIndex].groundSelector = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionFlags = scriptInteger(&cursor);
            if (work->argument1.points[pointIndex].position.x == 0.0f)
                work->argument1.points[pointIndex].position.x = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.y == 0.0f)
                work->argument1.points[pointIndex].position.y = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.z == 0.0f)
                work->argument1.points[pointIndex].position.z = lbl_8034C1DC;
        }
        record->cursor = cursor;
        {
            scptActionActor *actor;
            if (work->actorId == 0xFFFF) actor = lbl_80347450;
            else {
                UnkTask *task = mldLookupTaskById(work->actorId);
                actor = task->unk24;
            }
            if (actor->scriptContext != 0) {
                scptActionActor *controlledActor = actor->scriptContext->actor;
                f32 savedX, savedActorY, savedZ;
                f32 *savedWaypointHeights;
                if (controlledActor == 0) controlledActor = actor;
                savedX = controlledActor->position.x;
                savedActorY = controlledActor->position.y;
                savedZ = controlledActor->position.z;
                savedWaypointHeights = memCallocField(1, work->argument0.word * 4U);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    savedWaypointHeights[pointIndex] = work->argument1.points[pointIndex].position.y;
                scptResolveWaypointGroundHeights(work->argument0.integer, work->argument1.points, controlledActor);
                work->argument2.pointer = curveCreateFromTimedPoints(work->argument0.integer, work->argument1.points, &controlledActor->position);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    work->argument1.points[pointIndex].position.y = savedWaypointHeights[pointIndex];
                if (savedWaypointHeights != 0) memFreeField(savedWaypointHeights);
                controlledActor->position.x = savedX;
                controlledActor->position.y = savedActorY;
                controlledActor->position.z = savedZ;
            }
        }
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            memFreeField(allocatedWaypoints);
            memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x17, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4838 + 0x254);
        else if (work->status == 2) {
            curveFree(work->argument2.pointer);
            if (work->argument1.points != 0) {
                memFreeField(work->argument1.points);
                work->argument1.points = 0;
            }
            return 0;
        }
    }
    if (flags & 8) {
        scptActionWork *work = record->work;
        if (work->argument2.pointer != 0) curveFree(work->argument2.pointer);
        if (work->argument1.points != 0) {
            memFreeField(work->argument1.points);
            work->argument1.points = 0;
        }
        return 1;
    }
    return 1;
}

/* NON_MATCHING: scptMVS - Typed waypoint loops change index/register allocation. */
s32 scptMVS(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        scptActionWaypoint *allocatedWaypoints;
        u32 pointIndex;
        if (work == 0) debugPrintf(lbl_802D4838 + 0x274);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.word = cursor->word;
        cursor++;
        work->argument2.pointer = 0;
        allocatedWaypoints = memCallocField(1, work->argument0.word * 0x30U);
        if (allocatedWaypoints == 0) debugPrintf(lbl_802D4838 + 0x28C);
        work->argument1.points = allocatedWaypoints;
        for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++) {
            work->argument1.points[pointIndex].position.x = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.y = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.z = scptAnarize(&cursor);
            work->argument1.points[pointIndex].speedOrDuration = scptAnarize(&cursor);
            work->argument1.points[pointIndex].motionId = scriptInteger(&cursor);
            work->argument1.points[pointIndex].secondaryMotionOrEasing = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionRateDivisor = scptAnarize(&cursor);
            work->argument1.points[pointIndex].groundSelector = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionFlags = scriptInteger(&cursor);
            if (work->argument1.points[pointIndex].position.x == 0.0f)
                work->argument1.points[pointIndex].position.x = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.y == 0.0f)
                work->argument1.points[pointIndex].position.y = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.z == 0.0f)
                work->argument1.points[pointIndex].position.z = lbl_8034C1DC;
        }
        record->cursor = cursor;
        {
            scptActionActor *actor;
            if (work->actorId == 0xFFFF) actor = lbl_80347450;
            else {
                UnkTask *task = mldLookupTaskById(work->actorId);
                actor = task->unk24;
            }
            if (actor->scriptContext != 0) {
                scptActionActor *controlledActor = actor->scriptContext->actor;
                f32 savedX, savedActorY, savedZ;
                f32 *savedWaypointHeights;
                if (controlledActor == 0) controlledActor = actor;
                savedX = controlledActor->position.x;
                savedActorY = controlledActor->position.y;
                savedZ = controlledActor->position.z;
                savedWaypointHeights = memCallocField(1, work->argument0.word * 4U);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    savedWaypointHeights[pointIndex] = work->argument1.points[pointIndex].position.y;
                scptResolveWaypointGroundHeights(work->argument0.integer, work->argument1.points, controlledActor);
                work->argument2.pointer = curveCreateFromSpeedWaypoints(work->argument0.integer, work->argument1.points, &controlledActor->position);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    work->argument1.points[pointIndex].position.y = savedWaypointHeights[pointIndex];
                if (savedWaypointHeights != 0) memFreeField(savedWaypointHeights);
                controlledActor->position.x = savedX;
                controlledActor->position.y = savedActorY;
                controlledActor->position.z = savedZ;
            }
        }
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            memFreeField(allocatedWaypoints);
            memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x16, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4838 + 0x2A8);
        else if (work->status == 2) {
            curveFree(work->argument2.pointer);
            if (work->argument1.points != 0) {
                memFreeField(work->argument1.points);
                work->argument1.points = 0;
            }
            return 0;
        }
    }
    if (flags & 8) {
        scptActionWork *work = record->work;
        if (work->argument2.pointer != 0) curveFree(work->argument2.pointer);
        if (work->argument1.points != 0) {
            memFreeField(work->argument1.points);
            work->argument1.points = 0;
        }
        return 1;
    }
    return 1;
}

/* NON_MATCHING: scptMVF - Typed waypoint loops change index/register allocation. */
s32 scptMVF(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        scptActionWaypoint *allocatedWaypoints;
        u32 pointIndex;
        if (work == 0) debugPrintf(lbl_802D4838 + 0x2C8);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.word = cursor->word;
        cursor++;
        work->argument2.pointer = 0;
        allocatedWaypoints = memCallocField(1, work->argument0.word * 0x30U);
        if (allocatedWaypoints == 0) debugPrintf(lbl_802D4838 + 0x2E0);
        work->argument1.points = allocatedWaypoints;
        for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++) {
            work->argument1.points[pointIndex].position.x = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.y = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.z = scptAnarize(&cursor);
            work->argument1.points[pointIndex].speedOrDuration = scptAnarize(&cursor);
            work->argument1.points[pointIndex].motionId = scriptInteger(&cursor);
            work->argument1.points[pointIndex].secondaryMotionOrEasing = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionRateDivisor = scptAnarize(&cursor);
            work->argument1.points[pointIndex].groundSelector = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionFlags = scriptInteger(&cursor);
            if (work->argument1.points[pointIndex].position.x == 0.0f)
                work->argument1.points[pointIndex].position.x = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.y == 0.0f)
                work->argument1.points[pointIndex].position.y = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.z == 0.0f)
                work->argument1.points[pointIndex].position.z = lbl_8034C1DC;
        }
        record->cursor = cursor;
        {
            scptActionActor *actor;
            if (work->actorId == 0xFFFF) actor = lbl_80347450;
            else {
                UnkTask *task = mldLookupTaskById(work->actorId);
                actor = task->unk24;
            }
            if (actor->scriptContext != 0) {
                scptActionActor *controlledActor = actor->scriptContext->actor;
                f32 savedX, savedActorY, savedZ;
                f32 *savedWaypointHeights;
                if (controlledActor == 0) controlledActor = actor;
                savedX = controlledActor->position.x;
                savedActorY = controlledActor->position.y;
                savedZ = controlledActor->position.z;
                savedWaypointHeights = memCallocField(1, work->argument0.word * 4U);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    savedWaypointHeights[pointIndex] = work->argument1.points[pointIndex].position.y;
                scptResolveWaypointGroundHeights(work->argument0.integer, work->argument1.points, controlledActor);
                work->argument2.pointer = curveCreateFromTimedPoints(work->argument0.integer, work->argument1.points, &controlledActor->position);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    work->argument1.points[pointIndex].position.y = savedWaypointHeights[pointIndex];
                if (savedWaypointHeights != 0) memFreeField(savedWaypointHeights);
                controlledActor->position.x = savedX;
                controlledActor->position.y = savedActorY;
                controlledActor->position.z = savedZ;
            }
        }
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            memFreeField(allocatedWaypoints);
            memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x15, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4838 + 0x2FC);
        else if (work->status == 2) {
            curveFree(work->argument2.pointer);
            if (work->argument1.points != 0) {
                memFreeField(work->argument1.points);
                work->argument1.points = 0;
            }
            return 0;
        }
    }
    if (flags & 8) {
        scptActionWork *work = record->work;
        if (work->argument2.pointer != 0) curveFree(work->argument2.pointer);
        if (work->argument1.points != 0) {
            memFreeField(work->argument1.points);
            work->argument1.points = 0;
        }
        return 1;
    }
    return 1;
}

/* NON_MATCHING: scptDefMO - Cursor setup and the retry diagnostic test differ. */
s32 scptDefMO(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        if (work == 0) debugPrintf(lbl_802D4B54);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.integer = scriptInteger(&cursor);
        work->argument1.integer = scriptInteger(&cursor);
        work->argument2.number = scptAnarize(&cursor);
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x12, lbl_8030CEA0.requestSerial, work);
        record->cursor = cursor;
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4B70);
        else if (work->status == 2) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptPlayColMO - Cursor setup and the retry diagnostic test differ. */
s32 scptPlayColMO(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        if (work == 0) debugPrintf(lbl_802D4B94);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.integer = scriptInteger(&cursor);
        work->argument1.integer = scriptInteger(&cursor);
        work->argument2.number = scptAnarize(&cursor);
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x14, lbl_8030CEA0.requestSerial, work);
        record->cursor = cursor;
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4BB4);
        else if (work->status == 2) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptPlayMO - Cursor setup and the retry diagnostic test differ. */
s32 scptPlayMO(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        if (work == 0) debugPrintf(lbl_802D4BDC);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.integer = scriptInteger(&cursor);
        work->argument1.integer = scriptInteger(&cursor);
        work->argument2.number = scptAnarize(&cursor);
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0x13, lbl_8030CEA0.requestSerial, work);
        record->cursor = cursor;
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4BF8);
        else if (work->status == 2) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptRollP - Cursor setup and the retry diagnostic test differ. */
s32 scptRollP(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        if (work == 0) debugPrintf(lbl_802D4C18);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.number = scptAnarize(&cursor);
        work->argument1.number = scptAnarize(&cursor);
        work->argument2.number = scptAnarize(&cursor);
        work->argument3.integer = scriptInteger(&cursor);
        work->argument4.integer = scriptInteger(&cursor);
        work->argument5.integer = scriptInteger(&cursor);
        work->argument6.number = scptAnarize(&cursor);
        record->cursor = cursor;
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0xB, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4C34);
        else if (work->status == 2) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptRollA - Cursor setup and the retry diagnostic test differ. */
s32 scptRollA(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        if (work == 0) debugPrintf(lbl_802D4C58);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.number = scptAnarize(&cursor);
        work->argument1.number = scptAnarize(&cursor);
        work->argument2.number = scptAnarize(&cursor);
        work->argument3.integer = scriptInteger(&cursor);
        work->argument4.integer = scriptInteger(&cursor);
        work->argument5.integer = scriptInteger(&cursor);
        work->argument6.number = scptAnarize(&cursor);
        record->cursor = cursor;
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 0xA, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4C74);
        else if (work->status == 2) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: scptMVR - Waypoint index, floating and diagnostic-address allocation differ. */
s32 scptMVR(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        scptActionWaypoint *allocatedWaypoints;
        u32 pointIndex;
        if (work == 0) debugPrintf(lbl_802D4838 + 0x460);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.word = cursor->word;
        cursor++;
        allocatedWaypoints = memCallocField(1, work->argument0.word * 0x30U);
        if (allocatedWaypoints == 0) debugPrintf(lbl_802D4838 + 0x478);
        work->argument1.points = allocatedWaypoints;
        for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++) {
            work->argument1.points[pointIndex].position.x = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.y = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.z = scptAnarize(&cursor);
            work->argument1.points[pointIndex].speedOrDuration = scptAnarize(&cursor);
            work->argument1.points[pointIndex].motionId = scriptInteger(&cursor);
            work->argument1.points[pointIndex].secondaryMotionOrEasing = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionRateDivisor = scptAnarize(&cursor);
            work->argument1.points[pointIndex].groundSelector = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionFlags = scriptInteger(&cursor);
            if (work->argument1.points[pointIndex].position.x == 0.0f)
                work->argument1.points[pointIndex].position.x = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.y == 0.0f)
                work->argument1.points[pointIndex].position.y = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.z == 0.0f)
                work->argument1.points[pointIndex].position.z = lbl_8034C1DC;
        }
        record->cursor = cursor;
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            if (allocatedWaypoints != 0) memFreeField(allocatedWaypoints);
            if (work != 0) memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 7, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4838 + 0x494);
        else if (work->status == 2) {
            if (work->argument1.points != 0) {
                memFreeField(work->argument1.points);
                work->argument1.points = 0;
            }
            return 0;
        }
    }
    if (flags & 8) {
        scptActionWork *work = record->work;
        if (work->argument1.points != 0) {
            memFreeField(work->argument1.points);
            work->argument1.points = 0;
        }
        return 1;
    }
    return 1;
}

/* NON_MATCHING: scptMV - Typed waypoint loops change index/register allocation. */
s32 scptMV(u16 flags, scptActionRecord *record)
{
    if (flags & 1) {
        scptActionWord *cursor = record->cursor + 1;
        scptActionWork *work = memCallocField(1, 0x44);
        scptActionWaypoint *allocatedWaypoints;
        u32 pointIndex;
        if (work == 0) debugPrintf(lbl_802D4838 + 0x4B4);
        record->work = work;
        work->actorId = (u16)scriptInteger(&cursor);
        work->argument0.word = cursor->word;
        cursor++;
        work->argument2.pointer = 0;
        allocatedWaypoints = memCallocField(1, work->argument0.word * 0x30U);
        if (allocatedWaypoints == 0) debugPrintf(lbl_802D4838 + 0x4CC);
        work->argument1.points = allocatedWaypoints;
        for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++) {
            work->argument1.points[pointIndex].position.x = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.y = scptAnarize(&cursor);
            work->argument1.points[pointIndex].position.z = scptAnarize(&cursor);
            work->argument1.points[pointIndex].speedOrDuration = scptAnarize(&cursor);
            work->argument1.points[pointIndex].motionId = scriptInteger(&cursor);
            work->argument1.points[pointIndex].secondaryMotionOrEasing = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionRateDivisor = scptAnarize(&cursor);
            work->argument1.points[pointIndex].groundSelector = scriptInteger(&cursor);
            work->argument1.points[pointIndex].motionFlags = scriptInteger(&cursor);
            if (work->argument1.points[pointIndex].position.x == 0.0f)
                work->argument1.points[pointIndex].position.x = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.y == 0.0f)
                work->argument1.points[pointIndex].position.y = lbl_8034C1DC;
            if (work->argument1.points[pointIndex].position.z == 0.0f)
                work->argument1.points[pointIndex].position.z = lbl_8034C1DC;
        }
        record->cursor = cursor;
        {
            scptActionActor *actor;
            if (work->actorId == 0xFFFF) actor = lbl_80347450;
            else {
                UnkTask *task = mldLookupTaskById(work->actorId);
                actor = task->unk24;
            }
            if (actor->scriptContext != 0) {
                scptActionActor *controlledActor = actor->scriptContext->actor;
                f32 savedX, savedActorY, savedZ;
                f32 *savedWaypointHeights;
                if (controlledActor == 0) controlledActor = actor;
                savedX = controlledActor->position.x;
                savedActorY = controlledActor->position.y;
                savedZ = controlledActor->position.z;
                savedWaypointHeights = memCallocField(1, work->argument0.word * 4U);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    savedWaypointHeights[pointIndex] = work->argument1.points[pointIndex].position.y;
                scptResolveWaypointGroundHeights(work->argument0.integer, work->argument1.points, controlledActor);
                work->argument2.pointer = curveCreateFromSpeedWaypoints(work->argument0.integer, work->argument1.points, &controlledActor->position);
                for (pointIndex = 0; pointIndex < work->argument0.word; pointIndex++)
                    work->argument1.points[pointIndex].position.y = savedWaypointHeights[pointIndex];
                if (savedWaypointHeights != 0) memFreeField(savedWaypointHeights);
                controlledActor->position.x = savedX;
                controlledActor->position.y = savedActorY;
                controlledActor->position.z = savedZ;
            }
        }
        if ((flags & 4) && scptEventFindFirstRecord(6, work->actorId) != 0) {
            memFreeField(allocatedWaypoints);
            memFreeField(work);
            return 0;
        }
        work->status = 0;
        scptRegisterCommandWorkEvent(record, 6, work->actorId, 6, lbl_8030CEA0.requestSerial, work);
    }
    if (flags & 2) {
        scptActionWork *work = record->work;
        if (record->requestAccepted == 0) retryEntry(record, lbl_802D4838 + 0x4E8);
        else if (work->status == 2) {
            curveFree(work->argument2.pointer);
            if (work->argument1.points != 0) {
                memFreeField(work->argument1.points);
                work->argument1.points = 0;
            }
            return 0;
        }
    }
    if (flags & 8) {
        scptActionWork *work = record->work;
        if (work->argument2.pointer != 0) curveFree(work->argument2.pointer);
        if (work->argument1.points != 0) {
            memFreeField(work->argument1.points);
            work->argument1.points = 0;
        }
        return 1;
    }
    return 1;
}
