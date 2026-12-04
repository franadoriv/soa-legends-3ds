#include "game/script/scpt_runtime.h"
#include "game/memory.h"

/* [V] Complete functional unit with an assembly fallback. The diagnostic
 * pool and command table match. The small-data pool still has a different
 * order/alignment, and the functions marked below are not byte matches. */
#pragma readonly_strings on

extern scptRuntimeState lbl_8030CEA0;
extern scptRuntimeActorView *lbl_80347450;
extern s32 lbl_8034757C, lbl_803473E4, lbl_803473B4, lbl_803475D8;
extern u8 lbl_80310B3C[], lbl_80310A1C[], lbl_80311970[];
extern s32 scptEventTryAddRecord(u32, u32, u32, void *);
extern void scptEventRemoveRecordByKey(u32, u32, u32);
extern s16 scptReserveEnteredActorSlot(u32), scptFindEnteredActorSlot(u32);
extern void debugPrintf(const char *, ...);
extern UnkTask *mldLookupTaskById(u32);
extern void *taskGetWorkById(u32);
extern void lightSetPrimaryParams(s32, f32, f32, f32, f32, f32, f32, f32, f32);
extern void lightSetAmbientParams(s32, f32, f32, f32);
extern void lightSetDirectionalParams(s32, f32, f32, f32, f32, f32, f32);
extern void lightSetPointParams(s32, s32, f32, f32, f32, f32, f32, f32, f32, f32);
extern s32 rand(void);
extern s32 padHasRumbleMotor(s32);
extern s32 padRumbleStop(s32);
extern s32 padRumbleUpdate(s32, scptRumbleRequest *);
extern void *memset(void *, s32, u32);
extern u32 strlen(const char *);
extern s32 strcmp(const char *, const char *);
extern void scptUpdateLoopingCameraPath(void), scptFreeCameraPath(void);
extern void effResetAttachmentCache(void), effScreenInit(void), scptInitializeProgressVariables(void);
extern s8 cameraGetActiveMode(void);
extern void cameraSubmitRequest(void *, void *, void *);
extern void __stwbrx(u32, void *, s32);

/* [V] Only binary diagnostic and control strings occur here; no script data. */
const char scptEnterSlotOverflowMessage[] = "tolObjSendEnter: buffer over No:%d";
const char scptEnterTableFullMessage[] = "ENTER:ENTER TABLE OVER!!";
const char scptInvalidRecordIndexMessage[] = "scptDestruct: wrong enter rable ! call programer %d";
const char scptDestructMissingTaskMessage[] = "scptTskDestruct: no Task #%d";
const char scptMissingInitLabelMessage[42] = "scptInitial: Not found Initial in script.";
__declspec(section ".rodata") const u16 gap_04_802D672E_rodata = 0;
__declspec(section ".sdata2") extern const f32 scptOnePercent, scptRandomUnitScale, scptFloatOne, scptRumbleStopThreshold;
__declspec(section ".sdata2") extern const f32 scptRumbleLevelSeven, scptRumbleLevelSix, scptRumbleLevelFive, scptRumbleLevelFour;
__declspec(section ".sdata2") extern const f32 scptRumbleLevelThree, scptRumbleLevelTwo, scptRumbleAlternatingThreshold;
__declspec(section ".sdata2") extern const char scptLoopLabelName[5], scptInitLabelName[5];

/* Command declarations and the owned dispatch table follow the functions. */
extern scptCommandDefinition scptCommandTable[266];

#define WORD(o) (*(s32 *)((u8 *)&lbl_8030CEA0 + (o)))
#define HALF(o) (*(s16 *)((u8 *)&lbl_8030CEA0 + (o)))
#define PTR(o) ((u8 *)&lbl_8030CEA0 + (o))

/* [V] This helper is expanded at all five reference cleanup sites. The
 * u16 truncation and 0x100 limit are intentional, despite 0x180 slots. */
#define CLEANUP(index) do { \
    u32 cleanupIndex = (u16)(index); \
    if (cleanupIndex < 0x100) { \
        scptRuntimeCommandRecord *record = &lbl_8030CEA0.records[cleanupIndex]; \
        if (record->eventType != 0 || record->eventOrder != 0) { \
            scptEventRemoveRecordByKey(record->eventType, record->actorId, record->eventOrder); \
            record->eventOrder = 0; \
            record->eventType = 0; \
        } \
        record->active = 0; \
        if (record->allocatedWork != 0) { \
            memFreeField(record->allocatedWork); \
            record->allocatedWork = 0; \
        } \
        if (lbl_8030CEA0.activeRecordCount >= 1) { \
            lbl_8030CEA0.activeRecordCount--; \
        } \
    } else { \
        /* [V] The original supplies no value for the diagnostic's %d. */ \
        debugPrintf(scptInvalidRecordIndexMessage); \
    } \
} while (0)

scptRuntimeCommandWork *scptAllocateActorRemovalCommand(scptRuntimeCommandRecord *record, u32 actorId)
{
    u32 key;
    scptRuntimeCommandWork *work = memCallocField(1, 0x44);
    if (work == 0) {
        return 0;
    }
    record->allocatedWork = work;
    work->actorId = actorId;
    work->status = 0;
    key = (u16)lbl_8030CEA0.requestSerial | 0xD0000;
    work->phase = 0;
    work->unkC = 0;
    work->unk10 = 0;
    record->requestAccepted = scptEventTryAddRecord(6, actorId, key, work);
    record->eventType = 6;
    record->actorId = (u16)actorId;
    record->eventOrder = key;
    record->eventPayload = work;
    record->commandWork = work;
    lbl_8030CEA0.requestSerial++;
    return work;
}

scptRuntimeCommandWork *tolObjSendEnter(scptRuntimeCommandRecord *record, u32 actorId)
{
    s16 number;
    u32 key;
    scptRuntimeCommandWork *work = memCallocField(1, 0x44);
    if (work != 0) {
        record->allocatedWork = work;
        work->actorId = actorId;
        work->status = 0;
        number = (s16)scptReserveEnteredActorSlot(actorId);
        if (number != -1) {
            if (number > 0x100) {
                debugPrintf(scptEnterSlotOverflowMessage, actorId);
            }
            work->enteredActorSlot = (u16)number;
            key = (u16)lbl_8030CEA0.requestSerial | 0x20000;
            work->phase = 0;
            work->unkC = 0;
            work->unk10 = 0;
            record->requestAccepted = scptEventTryAddRecord(6, actorId, key, work);
            record->eventType = 6;
            record->actorId = (u16)actorId;
            record->eventOrder = key;
            record->eventPayload = work;
            record->commandWork = work;
            lbl_8030CEA0.requestSerial++;
        } else {
            number = (s16)scptFindEnteredActorSlot(actorId);
            if (number != -1) {
                work->enteredActorSlot = (u16)number;
                key = (u16)lbl_8030CEA0.requestSerial | 0x20000;
                work->phase = 0;
                work->unkC = 0;
                work->unk10 = 0;
                record->requestAccepted = scptEventTryAddRecord(6, actorId, key, work);
                record->eventType = 6;
                record->actorId = (u16)actorId;
                record->eventOrder = key;
                record->eventPayload = work;
                record->commandWork = work;
                lbl_8030CEA0.requestSerial++;
            } else {
                debugPrintf(scptEnterTableFullMessage);
            }
        }
    }
    return work;
}

/* NON_MATCHING: scptTskDestructForActor - Cleanup index and record registers differ after macro, inline-helper, halfword and temporary-allocation probes; callback, null-chain and cleanup paths were reviewed. */
void scptTskDestructForActor(s32 recordIndex, scptRuntimeActorView *actor)
{
    if ((s16)scptCommandTable[lbl_8030CEA0.records[recordIndex].opcode].handler(
            8, &lbl_8030CEA0.records[recordIndex]) == 1) {
        if (lbl_8030CEA0.records[recordIndex].requestAccepted == 1 && actor != 0 &&
            actor->scriptContext != 0 && actor->scriptContext->actor != 0) {
            actor->scriptContext->actor->commandPhase = 0;
        }
        CLEANUP(recordIndex);
    }
}

#pragma dont_inline on
/* NON_MATCHING: scptTskDestruct - Cleanup index and record registers differ after inline-helper, argument-width and temporary probes; the reference's indeterminate actor on failed lookup is retained. */
void scptTskDestruct(s32 recordIndex)
{
    scptRuntimeActorView *actor;
    UnkTask *task;
    if ((s16)scptCommandTable[lbl_8030CEA0.records[recordIndex].opcode].handler(
            8, &lbl_8030CEA0.records[recordIndex]) == 1) {
        if (lbl_8030CEA0.records[recordIndex].requestAccepted == 1) {
            u32 actorId = lbl_8030CEA0.records[recordIndex].actorId;
            if ((u16)actorId == 0xFFFF) {
                actor = lbl_80347450;
            } else {
                task = mldLookupTaskById(actorId);
                if (task != 0) {
                    actor = task->unk24;
                } else {
                    /* [V] The reference leaves actor indeterminate here. */
                    debugPrintf(scptDestructMissingTaskMessage, lbl_8030CEA0.records[recordIndex].actorId);
                }
            }
            if (actor != 0 && actor->scriptContext != 0 && actor->scriptContext->actor != 0) {
                actor->scriptContext->actor->commandPhase = 0;
            }
        }
        CLEANUP(recordIndex);
    }
}
#pragma dont_inline off

void scptTskDestructCameraCommands(void)
{
    s32 recordIndex;
    for (recordIndex = 0; recordIndex < 0x180; recordIndex++) {
        if (lbl_8030CEA0.records[recordIndex].active == 1 &&
            scptCommandTable[lbl_8030CEA0.records[recordIndex].opcode].tag == 0xFFFE) {
            scptTskDestruct(recordIndex);
        }
    }
}

/* NON_MATCHING: scptReleaseActorCommandRecords - Cleanup base/index registers differ after shared-helper, halfword and qualifier probes; the full scan, lookup guard and 0x100 cleanup limit are preserved. */
void scptReleaseActorCommandRecords(u32 actorId)
{
    s32 recordIndex;
    if (lbl_8030CEA0.records != 0 && taskGetWorkById((u16)actorId) != 0) {
        for (recordIndex = 0; recordIndex < 0x180; recordIndex++) {
            scptRuntimeCommandRecord *record = &lbl_8030CEA0.records[recordIndex];
            if ((record->eventType == 6 || record->eventType == 9) &&
                (u16)actorId == (u16)record->actorId) {
                CLEANUP(recordIndex);
            }
        }
    }
}

void scptTskDestructByIdAndTag(u32 actorId, s32 tag)
{
    scptRuntimeActorView *actor;
    UnkTask *task;
    s32 recordIndex;
    if ((u16)actorId == 0xFFFF) {
        actor = lbl_80347450;
    } else {
        task = mldLookupTaskById(actorId);
        if (task != 0) {
            actor = task->unk24;
        }
        /* [V] The reference also leaves actor indeterminate on lookup failure. */
    }
    if (actor != 0) {
        for (recordIndex = 0; recordIndex < 0x180; recordIndex++) {
            scptRuntimeCommandRecord *record = &lbl_8030CEA0.records[recordIndex];
            if ((record->eventType == 6 || record->eventType == 9) &&
                (u16)actorId == (u16)record->actorId &&
                tag == scptCommandTable[record->opcode].tag) {
                scptTskDestruct(recordIndex);
            }
        }
    }
}

s32 scptAddActiveCommandRecord(scptRuntimeCommandRecord *record)
{
    scptRuntimeCommandRecord *entry = lbl_8030CEA0.records;
    s32 recordIndex;
    for (recordIndex = 0; recordIndex < 0x180; entry++, recordIndex++) {
        if (entry->active == 0) {
            lbl_8030CEA0.records[recordIndex] = *record;
            lbl_8030CEA0.records[recordIndex].recordIndex = recordIndex;
            lbl_8030CEA0.activeRecordCount++;
            if (record->commandWork != 0) {
                record->commandWork->recordIndex = recordIndex;
            }
            return 1;
        }
    }
    return 0;
}

void scptRegisterCommandWorkEvent(scptRuntimeCommandRecord *record, u32 eventType, u32 actorId,
                 u32 eventSubtype, u32 eventOrder, scptRuntimeCommandWork *work)
{
    eventOrder = (eventSubtype << 16) | (eventOrder & 0xFFFF);
    work->phase = 0;
    work->unkC = 0;
    work->unk10 = 0;
    record->requestAccepted = scptEventTryAddRecord(eventType, actorId, eventOrder, work);
    record->eventType = eventType;
    record->actorId = (u16)actorId;
    record->eventOrder = eventOrder;
    record->eventPayload = work;
    record->commandWork = work;
    lbl_8030CEA0.requestSerial++;
}

void scptRegisterCommandPayloadEvent(scptRuntimeCommandRecord *record, u32 eventType, u32 actorId,
                 u32 eventSubtype, u32 eventOrder, void *work)
{
    eventOrder = (eventSubtype << 16) | (eventOrder & 0xFFFF);
    record->commandWork = 0;
    record->requestAccepted = scptEventTryAddRecord(eventType, actorId, eventOrder, work);
    record->eventType = eventType;
    record->actorId = (u16)actorId;
    record->eventOrder = eventOrder;
    record->eventPayload = work;
    lbl_8030CEA0.requestSerial++;
}

s32 scptIsCommandRunning(u32 opcode)
{
    s32 recordIndex;
    scptRuntimeCommandRecord *record = lbl_8030CEA0.records;
    for (recordIndex = 0; recordIndex < 0x180; record++, recordIndex++) {
        if (record->active != 0 && opcode == record->opcode) {
            return 1;
        }
    }
    return 0;
}

#pragma dont_inline on
/* NON_MATCHING: scptDispatchCommand - Byte-swap, callback-result and expanded insertion-loop registers differ after intrinsic-argument, result-width, helper-inline and initialization-order probes; every dispatch path was reviewed. */
s32 scptDispatchCommand(u32 **pc, s32 singleCommand)
{
    scptRuntimeCommandRecord record;
    s16 result;
    if (lbl_8030CEA0.activeRecordCount > 0x180) {
        return 1;
    }
    record.cursor = *pc;
    record.allocatedWork = 0;
    record.continueScript = 0;
    record.requestAccepted = 0;
    record.commandWork = 0;
    record.eventOrder = 0;
    record.eventType = 0;
    if (**pc == 0xD) {
        (*pc)++;
        record.cursor = *pc;
        record.continueScript = 1;
    }
    if (**pc > 0x10000) {
        __stwbrx(**pc, *pc, 0);
    }
    record.opcode = **pc;
    record.continueScript |= scptCommandTable[record.opcode].continueScript;
    record.tag = scptCommandTable[record.opcode].tag;
    result = scptCommandTable[record.opcode].handler(1, &record);
    *pc = record.cursor;
    if (result == 1) {
        s32 recordIndex;
        scptRuntimeCommandRecord *entry = lbl_8030CEA0.records;

        record.active = 1;
        record.retryCount = recordIndex = 0;
        /* [V] scptAddActiveCommandRecord is expanded here in the reference. */
        for (; recordIndex < 0x180; entry++, recordIndex++) {
            if (entry->active == 0) {
                lbl_8030CEA0.records[recordIndex] = record;
                lbl_8030CEA0.records[recordIndex].recordIndex = recordIndex;
                lbl_8030CEA0.activeRecordCount++;
                if (record.commandWork != 0) {
                    record.commandWork->recordIndex = recordIndex;
                }
                break;
            }
        }
    }
    if (singleCommand == 0 && record.continueScript != 0) {
        scptDispatchCommand(pc, singleCommand);
    }
    return 1;
}
#pragma dont_inline off

s32 scptDeferCommand(s32 delayFrames, u32 *pc)
{
    scptDeferredCommand *entry = lbl_8030CEA0.deferredCommands;
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < 0x180; entry++, slotIndex++) {
        if (lbl_8030CEA0.deferredCommands[slotIndex].cursor == 0) {
            lbl_8030CEA0.deferredCommands[slotIndex].delayFrames = delayFrames;
            lbl_8030CEA0.deferredCommands[slotIndex].cursor = pc;
            return 1;
        }
    }
    return 0;
}

/* [V] The first three channels consume a segment at >= duration and scan
 * count+1 entries. The three indexed lights use > duration and count entries. */
#define FIND_KEYS(group, light) \
    u32 frameInSegment = lbl_8030CEA0.lightFrame[group]; \
    s32 keyCount = lbl_8030CEA0.lightKeyCount[group]; \
    s32 currentKeyIndex, nextKeyIndex; \
    scptLightKeyframe *currentKey, *nextKey; \
    f32 blendFraction; \
    for (currentKeyIndex = 0; currentKeyIndex < keyCount + ((light) ? 0 : 1); currentKeyIndex++) { \
        u32 duration = lbl_8030CEA0.lightKeys[group][currentKeyIndex].durationFrames; \
        if ((light) ? frameInSegment <= duration : frameInSegment < duration) break; \
        frameInSegment -= duration; \
    } \
    if (currentKeyIndex == keyCount) currentKeyIndex = 1; \
    nextKeyIndex = currentKeyIndex == keyCount - 1 ? 1 : (currentKeyIndex + 1) % keyCount; \
    currentKey = &lbl_8030CEA0.lightKeys[group][currentKeyIndex]; \
    nextKey = &lbl_8030CEA0.lightKeys[group][nextKeyIndex]; \
    blendFraction = (f32)(s32)frameInSegment / (f32)currentKey->durationFrames

#define LERP(member) (blendFraction * (nextKey->member - currentKey->member) + currentKey->member)
#define ATTENUATE(group, red, green, blue) \
    if (lbl_8030CEA0.lightAttenuationEnabled[group] == 1) { \
        s32 strength = lbl_8030CEA0.lightAttenuationPercent[group]; \
        f32 random, factor; \
        if (strength > 100) strength = 100; \
        random = scptRandomUnitScale * (f32)rand(); \
        factor = scptOnePercent * ((f32)(100 - strength) * random); \
        red = red - red * factor; \
        green = green - green * factor; \
        blue = blue - blue * factor; \
    }

#pragma dont_inline on
/* NON_MATCHING: lightAdvanceKeyframeAnimation - Key-array addressing, floating-point scheduling and conversion-pool relocations differ after loop-bound, index, duration and expression-order probes; all six active channel paths were reviewed. */
void lightAdvanceKeyframeAnimation(void)
{
    s32 lightIndex;
    if (lbl_8030CEA0.lightTrackActive[0] != 0 && lbl_8030CEA0.lightKeyCount[0] != 0) {
        FIND_KEYS(0, 0);
        lightSetPrimaryParams(1, LERP(vectorAndColor[0]), LERP(vectorAndColor[1]), LERP(vectorAndColor[2]),
                    LERP(unk1C), LERP(unk20), LERP(vectorAndColor[3]),
                    LERP(vectorAndColor[4]), LERP(vectorAndColor[5]));
        if (++lbl_8030CEA0.lightFrame[0] == lbl_8030CEA0.lightDuration[0]) {
            lbl_8030CEA0.lightFrame[0] = lbl_8030CEA0.lightKeys[0][0].durationFrames + 1;
        }
    }
    if (lbl_8030CEA0.lightTrackActive[1] != 0 && lbl_8030CEA0.lightKeyCount[1] != 0) {
        f32 red, green, blue;
        FIND_KEYS(1, 0);
        red = LERP(vectorAndColor[3]);
        green = LERP(vectorAndColor[4]);
        blue = LERP(vectorAndColor[5]);
        ATTENUATE(1, red, green, blue);
        lightSetAmbientParams(1, red, green, blue);
        if (++lbl_8030CEA0.lightFrame[1] == lbl_8030CEA0.lightDuration[1]) {
            lbl_8030CEA0.lightFrame[1] = lbl_8030CEA0.lightKeys[1][0].durationFrames + 1;
        }
    }
    if (lbl_8030CEA0.lightTrackActive[2] != 0 && lbl_8030CEA0.lightKeyCount[2] != 0) {
        f32 lightX, lightY, lightZ, red, green, blue;
        FIND_KEYS(2, 0);
        lightX = LERP(vectorAndColor[0]);
        lightY = LERP(vectorAndColor[1]);
        lightZ = LERP(vectorAndColor[2]);
        red = LERP(vectorAndColor[3]);
        green = LERP(vectorAndColor[4]);
        blue = LERP(vectorAndColor[5]);
        ATTENUATE(2, red, green, blue);
        lightSetDirectionalParams(1, lightX, lightY, lightZ, red, green, blue);
        if (++lbl_8030CEA0.lightFrame[2] == lbl_8030CEA0.lightDuration[2]) {
            lbl_8030CEA0.lightFrame[2] = lbl_8030CEA0.lightKeys[2][0].durationFrames + 1;
        }
    }
    for (lightIndex = 1; lightIndex <= 3; lightIndex++) {
        s32 trackIndex = lightIndex + 3;
        if (lbl_8030CEA0.lightTrackActive[trackIndex] != 0 && lbl_8030CEA0.lightKeyCount[trackIndex] != 0) {
            f32 lightX, lightY, lightZ;
            f32 lightParameterA, lightParameterB, red, green, blue;
            FIND_KEYS(trackIndex, 1);
            if (WORD(0x14DC + lightIndex * 4) == 1) {
                lightX = *(f32 *)PTR(0x1510 + lightIndex * 12);
                lightY = *(f32 *)PTR(0x1514 + lightIndex * 12);
                lightZ = *(f32 *)PTR(0x1518 + lightIndex * 12);
            } else {
                lightX = LERP(vectorAndColor[0]);
                lightY = LERP(vectorAndColor[1]);
                lightZ = LERP(vectorAndColor[2]);
            }
            lightParameterA = LERP(unk1C);
            lightParameterB = LERP(unk20);
            red = LERP(vectorAndColor[3]);
            green = LERP(vectorAndColor[4]);
            blue = LERP(vectorAndColor[5]);
            ATTENUATE(trackIndex, red, green, blue);
            lightSetPointParams(lightIndex, 1, lightX, lightY, lightZ, lightParameterA, lightParameterB, red, green, blue);
            lbl_8030CEA0.lightFrame[trackIndex]++;
            if (lbl_8030CEA0.lightFrame[trackIndex] >= lbl_8030CEA0.lightDuration[trackIndex]) {
                lbl_8030CEA0.lightFrame[trackIndex] = lbl_8030CEA0.lightKeys[trackIndex][0].durationFrames + 1;
            }
        }
    }
}
#pragma dont_inline off

#pragma dont_inline on
void rumbleStepPatternPlayback(void)
{
    scptRuntimeState *state = &lbl_8030CEA0;
    u32 patternIndex = state->rumblePatternIndex;
    u16 *frameDurations = &state->rumblePattern[0].durationFrames;
    s8 *loopControls = &state->rumblePattern[0].loopControl;

    state->rumbleRequest.strength = state->rumblePattern[patternIndex].strength;
    state->rumbleRequest.unk3 = loopControls[patternIndex * 4];
    state->rumblePatternFrame++;
    if (state->rumblePatternFrame % (frameDurations[patternIndex * 2] + 1) != 0) {
        padRumbleUpdate(state->rumbleChannel, &state->rumbleRequest);
    } else {
        lbl_8030CEA0.rumblePatternIndex++;
        if (frameDurations[lbl_8030CEA0.rumblePatternIndex * 2] == 0) {
            if (loopControls[lbl_8030CEA0.rumblePatternIndex * 4] == 0) {
                lbl_8030CEA0.rumblePatternIndex = 0;
                padRumbleUpdate(lbl_8030CEA0.rumbleChannel, &lbl_8030CEA0.rumbleRequest);
                lbl_8030CEA0.rumblePatternFrame = 0;
                return;
            }
            lbl_8030CEA0.rumbleRepeatCount++;
            if (lbl_8030CEA0.rumbleRepeatCount >= lbl_8030CEA0.rumbleRepeatLimit) {
                padRumbleStop(lbl_8030CEA0.rumbleChannel);
                lbl_8030CEA0.rumbleMode = 4;
                return;
            }
            lbl_8030CEA0.rumblePatternIndex = 0;
        }
        padRumbleUpdate(lbl_8030CEA0.rumbleChannel, &lbl_8030CEA0.rumbleRequest);
        lbl_8030CEA0.rumblePatternFrame = 0;
    }
}
#pragma dont_inline off

void scptSetRumbleMode(s32 mode, f32 value)
{
    s32 channel = padHasRumbleMotor(lbl_8034757C) != 0 ? lbl_8034757C : -1;
    lbl_8030CEA0.rumbleChannel = channel;
    if (lbl_8030CEA0.rumbleMode == 3 && (s16)mode == 1) {
        return;
    }
    lbl_8030CEA0.rumbleMode = (s16)mode;
    if ((s16)mode == 1) {
        lbl_8030CEA0.rumbleRequest.unk3 = 30;
        if (value >= scptRumbleLevelSeven) lbl_8030CEA0.rumbleStrength = scptRumbleLevelSeven;
        else if (value >= scptRumbleLevelSix) lbl_8030CEA0.rumbleStrength = scptRumbleLevelSix;
        else if (value >= scptRumbleLevelFive) lbl_8030CEA0.rumbleStrength = scptRumbleLevelFive;
        else if (value >= scptRumbleLevelFour) lbl_8030CEA0.rumbleStrength = scptRumbleLevelFour;
        else if (value >= scptRumbleLevelThree) lbl_8030CEA0.rumbleStrength = scptRumbleLevelThree;
        else if (value >= scptRumbleLevelTwo) lbl_8030CEA0.rumbleStrength = scptRumbleLevelTwo;
        else if (value >= scptFloatOne) lbl_8030CEA0.rumbleStrength = scptFloatOne;
        else if (value >= scptRumbleAlternatingThreshold) {
            lbl_8030CEA0.rumbleStrength = value;
            lbl_8030CEA0.rumbleRequest.strength = 7;
            lbl_8030CEA0.rumbleRequest.unk3 = 59;
        } else {
            lbl_8030CEA0.rumbleStrength = value;
            lbl_8030CEA0.rumbleRequest.strength = 1;
            lbl_8030CEA0.rumbleRequest.unk3 = 59;
        }
    } else if ((s16)mode == 2) {
        lbl_8030CEA0.rumbleFadeDivisor = (s32)value;
    }
}

s32 scptGetRumbleChannel(void)
{
    return padHasRumbleMotor(lbl_8034757C) != 0 ? lbl_8034757C : -1;
}

/* NON_MATCHING: scptResetRumble - Instructions match except the signed-to-float bias relocation; constant-definition order, alignment and pooling probes do not reproduce the assigned small-data pool. */
void scptResetRumble(void)
{
    scptRuntimeState *state;
    s32 channel = scptGetRumbleChannel();
    state = &lbl_8030CEA0;
    state->rumbleChannel = channel;
    memset(state->rumblePattern, 0, 0x400);
    padRumbleStop(state->rumbleChannel);
    lbl_8030CEA0.rumbleStrength = lbl_8030CEA0.rumbleFadeDivisor = lbl_8030CEA0.rumbleMode = 0;
    lbl_8030CEA0.rumbleRequest.unk0 = 1;
    lbl_8030CEA0.rumbleRequest.modeFlags = 1;
    lbl_8030CEA0.rumbleRequest.unk4 = 0;
    lbl_8030CEA0.rumbleRequest.unk3 = 0;
    lbl_8030CEA0.rumbleRequest.strength = 0;
}

/* [V] The original redundantly compares both text and string length and
 * clears the low two bits of a script offset before adding the script base. */
#define FIND_LABEL(name, result) do { \
    s32 nameLength; \
    u32 labelIndex; \
    result = 0; \
    if (name != 0) { \
        nameLength = strlen(name); \
        for (labelIndex = 0; labelIndex < lbl_8030CEA0.labelCount; labelIndex++) { \
            if (strcmp(name, lbl_8030CEA0.labels[labelIndex].labelName) == 0 && \
                strlen(lbl_8030CEA0.labels[labelIndex].labelName) == nameLength) { \
                result = (u32 *)((u8 *)lbl_8030CEA0.bytecode + \
                    (lbl_8030CEA0.labels[labelIndex].codeOffset & ~3)); \
                break; \
            } \
        } \
    } \
} while (0)

/* NON_MATCHING: scptUpdate - Label-search expansion, cleanup registers, switch layout and pool relocations differ after label-exit, index-width, explicit-zero-case and no-inline probes; all update and vibration paths were reviewed. */
void scptUpdate(void)
{
    s32 index;
    u32 *label;
    s32 channel;
    struct {
        u16 priority, mode;
        u8 unk4[0x24];
        u32 roll;
        f32 fieldOfView;
    } parameters;
    if (lbl_803473E4 == 1 || lbl_803473B4 == 1 || lbl_803475D8 == 1) return;
    scptUpdateLoopingCameraPath();
    if (*lbl_8030CEA0.cursor == 0xC && HALF(0x187A) == 0) {
        FIND_LABEL(scptLoopLabelName, label);
        if (label != 0) lbl_8030CEA0.cursor = label;
    }
    for (index = 0; index < 0x180; index++) {
        if (lbl_8030CEA0.records[index].continueScript == 0 && lbl_8030CEA0.records[index].active != 0) break;
    }
    if (index == 0x180) scptDispatchCommand(&lbl_8030CEA0.cursor, 0);
    for (index = 0; index < 0x180; index++) {
        scptDeferredCommand *entry = &lbl_8030CEA0.deferredCommands[index];
        if (entry->cursor != 0) {
            if (entry->delayFrames == 0) {
                scptDispatchCommand(&entry->cursor, 1);
                lbl_8030CEA0.deferredCommands[index].cursor = 0;
            }
            lbl_8030CEA0.deferredCommands[index].delayFrames--;
        }
    }
    for (index = 0; index < 0x180; index++) {
        scptRuntimeCommandRecord *record = &lbl_8030CEA0.records[index];
        if (record->active != 0 &&
            (s16)scptCommandTable[record->opcode].handler(2, record) == 0) {
            CLEANUP(index);
        }
    }
    channel = scptGetRumbleChannel();
    lbl_8030CEA0.rumbleChannel = channel;
    if (*(u32 *)(lbl_80310B3C + 0x88) & 0x10) {
        switch (lbl_8030CEA0.rumbleMode) {
        case 0:
            break;
        case 1:
            if (lbl_8030CEA0.rumbleStrength < scptFloatOne) {
                lbl_8030CEA0.rumbleRequest.strength = -lbl_8030CEA0.rumbleRequest.strength;
            } else {
                lbl_8030CEA0.rumbleRequest.strength = (s32)lbl_8030CEA0.rumbleStrength;
            }
            padRumbleUpdate(lbl_8030CEA0.rumbleChannel, &lbl_8030CEA0.rumbleRequest);
            break;
        case 2:
            if ((f32)lbl_8030CEA0.rumbleFadeDivisor <= scptOnePercent) {
                lbl_8030CEA0.rumbleMode = 4;
            } else {
                /* [V] Separate multiply and subtract, unlike the fused
                 * attenuation in lightAdvanceKeyframeAnimation. */
#pragma fp_contract off
                lbl_8030CEA0.rumbleStrength -= lbl_8030CEA0.rumbleStrength * (scptFloatOne / (f32)lbl_8030CEA0.rumbleFadeDivisor);
#pragma fp_contract on
                lbl_8030CEA0.rumbleRequest.strength = (s32)lbl_8030CEA0.rumbleStrength;
                padRumbleUpdate(channel, &lbl_8030CEA0.rumbleRequest);
                if (lbl_8030CEA0.rumbleStrength < scptRumbleStopThreshold) lbl_8030CEA0.rumbleMode = 4;
            }
            break;
        case 3:
            rumbleStepPatternPlayback();
            break;
        case 4:
            padRumbleStop(channel);
            lbl_8030CEA0.rumbleMode = 0;
            break;
        }
    }
    {
        u32 a = WORD(0x17A0), b = WORD(0x17A4);
        lbl_80310A1C[0x4E] = a;
        lbl_80310A1C[0x4F] = a >> 8;
        lbl_80310A1C[0x50] = a >> 16;
        lbl_80310A1C[0x51] = a >> 24;
        lbl_80310A1C[0x52] = b;
        lbl_80310A1C[0x53] = b >> 8;
        lbl_80310A1C[0x54] = b >> 16;
        lbl_80310A1C[0x55] = b >> 24;
    }
    lightAdvanceKeyframeAnimation();
    index = (u8)(cameraGetActiveMode() + 1) <= 1;
    parameters.fieldOfView = *(f32 *)(lbl_80311970 + 0x50);
    parameters.mode = 2;
    parameters.priority = index != 0 ? 2 : 5;
    parameters.roll = WORD(0x1910);
    cameraSubmitRequest(PTR(0x18FC), PTR(0x1908), &parameters);
}

/* NON_MATCHING: scptInitial - Inlined reset/label lookup and initialization registers differ after label-exit, index-width, literal and inline probes; missing-label fallthrough and the terminating-PC choice are preserved. */
void scptInitial(void)
{
    s32 actorWordIndex;
    u32 *initialCode, *loopCode, *endCode;
    effResetAttachmentCache();
    effScreenInit();
    scptInitializeProgressVariables();
    lbl_8030CEA0.requestSerial = 0;
    lbl_8030CEA0.activeRecordCount = 0;
    WORD(0xC5C) = 0;
    lbl_8030CEA0.rumbleChannel = scptGetRumbleChannel();
    scptResetRumble();
    scptFreeCameraPath();
    lbl_8030CEA0.lightTrackActive[6] = lbl_8030CEA0.lightTrackActive[5] =
        lbl_8030CEA0.lightTrackActive[4] = lbl_8030CEA0.lightTrackActive[3] =
        lbl_8030CEA0.lightTrackActive[2] = lbl_8030CEA0.lightTrackActive[1] = lbl_8030CEA0.lightTrackActive[0] = 0;
    lbl_8030CEA0.lightAttenuationEnabled[6] = lbl_8030CEA0.lightAttenuationEnabled[5] =
        lbl_8030CEA0.lightAttenuationEnabled[4] = lbl_8030CEA0.lightAttenuationEnabled[3] =
        lbl_8030CEA0.lightAttenuationEnabled[2] = lbl_8030CEA0.lightAttenuationEnabled[1] = lbl_8030CEA0.lightAttenuationEnabled[0] = 0;
    WORD(0x156C) = 0xFFFF;
    WORD(0x15D0) = 0xFFFE;
    lbl_80310A1C[0x11] = 0;
    FIND_LABEL(scptInitLabelName, initialCode);
    if (initialCode == 0) debugPrintf(scptMissingInitLabelMessage);
    for (actorWordIndex = 0; actorWordIndex < 512; actorWordIndex++) lbl_8030CEA0.enteredActorWords[actorWordIndex] = 0;
    WORD(0x1874) = 0;
    lbl_8030CEA0.cursor = initialCode;
    for (;;) {
        endCode = lbl_8030CEA0.cursor;
        if (*endCode == 0xC && HALF(0x187A) == 0) break;
        scptDispatchCommand(&lbl_8030CEA0.cursor, 1);
    }
    FIND_LABEL(scptLoopLabelName, loopCode);
    lbl_8030CEA0.cursor = loopCode == 0 ? lbl_8030CEA0.endInstructionWords : endCode;
}

/* [V] 266 command records: flags, two halfwords, callback.
 * Reconstructed code dispatch metadata; no script payloads. */
extern s32 scptCmdActorParticleEffect(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdWaitFrames(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdDefer(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdHalt(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdInventoryRemoveItem(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdInventoryAddItem(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdToggleFlag(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdClearFlag(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetFlag(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdYield(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdReturnOrEnd(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdGosub(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdGoto(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetFloat(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetSystemVar(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetByte(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSwitch(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdIf(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSkipExpression(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundBankWaitIdle(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundBankLoadAsync(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdScreenEffectStop(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdScreenEffectStart(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdActorChildSetPose(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdActorMoveTimedCurveWithRotation(s32, scptRuntimeCommandRecord *);
extern s32 scptPlayMO3(s32, scptRuntimeCommandRecord *);
extern s32 scptMV2(s32, scptRuntimeCommandRecord *);
extern s32 scptPlayMO2(s32, scptRuntimeCommandRecord *);
extern s32 scptParentOff(s32, scptRuntimeCommandRecord *);
extern s32 scptParentOn(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraShakeFadeOut(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraShakeStart(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundStopAll(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundStopEffects(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundStop(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundPlay(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundStopExceptMusic(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundEmitterStop(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundCreatePlayerEmitter(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundCreateCameraEmitter(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundCreateSequenceTask(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundPlayRanked(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundBankLoadWait(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdBgmFadeOut(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdBgmRequest(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSoundBankPairLoadStub(s32, scptRuntimeCommandRecord *);
extern s32 scptMVJ(s32, scptRuntimeCommandRecord *);
extern s32 scptMVSF(s32, scptRuntimeCommandRecord *);
extern s32 scptMVS(s32, scptRuntimeCommandRecord *);
extern s32 scptMVF(s32, scptRuntimeCommandRecord *);
extern s32 scptDefMO(s32, scptRuntimeCommandRecord *);
extern s32 scptPlayColMO(s32, scptRuntimeCommandRecord *);
extern s32 scptPlayMO(s32, scptRuntimeCommandRecord *);
extern s32 scptRollP(s32, scptRuntimeCommandRecord *);
extern s32 scptRollA(s32, scptRuntimeCommandRecord *);
extern s32 scptMVR(s32, scptRuntimeCommandRecord *);
extern s32 scptMV(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPartySkillFlag(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetRumbleFadeDivisor(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetVibrationPattern(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdDeleteTaskList(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdExitFieldToTitle(s32, scptRuntimeCommandRecord *);
extern s32 scptParentOffD(s32, scptRuntimeCommandRecord *);
extern s32 scptParentOnD(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSkyMapConvert(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPartyRestoreMp(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPartyRestoreHp(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdShipRestoreHp(s32, scptRuntimeCommandRecord *);
extern s32 scptKeyWait(s32, scptRuntimeCommandRecord *);
extern s32 scptSkipExpression(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdOpenRankedShop(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdShopOpen(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetModelCaptureRegion(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdDisableAutomaticBrightness(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdItemCountGet(s32, scptRuntimeCommandRecord *);
extern s32 scptActorTransformGet(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdRandomVariable(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdFadeOutColor(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdFadeInColor(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdFadeOutGray(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdFadeInGray(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPartyMergeBackup(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPartySwapBackup(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPartyRemoveMemberAndEquipment(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPartyOutMember(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPartyMemberAdd(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdRestorePlayerPose(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdNop(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSaveMenu(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdHaltThread(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdStartPreparedStream(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdStreamPrepare(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdDeleteBackgroundUnsupported(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdInsertBackgroundUnsupported(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdMapChangeFixed(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetCollisionObjectKey(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdWaitModelFileLoaded(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdModelUnload(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdModelLoadWait(s32, scptRuntimeCommandRecord *);
extern s32 scptKill(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdRequestBattle(s32, scptRuntimeCommandRecord *);
extern s32 fn_801FF380(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdReleaseResourceActors(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdEnterResourceActors(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdTaskOffListContinue(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdTaskOnListContinue(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdTaskOff(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdTaskOn(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetEnvironmentSource(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetEnvironmentVisibility(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetEnvironmentPlayerSource(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPointLightFlicker(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdAmbientLightFlicker(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdDirectionalLightFlicker(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdLightPointKeys(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdLightDirectionalKeys(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdLightAmbientKeys(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdLightPrimaryKeys(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetPointLight(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetDirectionalLight(s32, scptRuntimeCommandRecord *);
extern s32 scptLightAmbientSet(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetPrimaryLight(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdDisableFog(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdFogSetLevels(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdFogSet(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdActorDepthTest(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdScreenFadeOut(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdScreenFadeIn(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdHclr(s32, scptRuntimeCommandRecord *);
extern s32 scptHset(s32, scptRuntimeCommandRecord *);
extern s32 scptHSetTask(s32, scptRuntimeCommandRecord *);
extern s32 scptHread(s32, scptRuntimeCommandRecord *);
extern s32 scptHchange(s32, scptRuntimeCommandRecord *);
extern s32 scptHclose(s32, scptRuntimeCommandRecord *);
extern s32 scptHopen(s32, scptRuntimeCommandRecord *);
extern s32 scptMVCA3(s32, scptRuntimeCommandRecord *);
extern s32 scptMVCALP(s32, scptRuntimeCommandRecord *);
extern s32 scptMVCA(s32, scptRuntimeCommandRecord *);
extern s32 scptMVCB2(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraTrackActorFromPosition(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraSetLookAt(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraSetPose(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdFovBlend(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraSetFov(s32, scptRuntimeCommandRecord *);
extern s32 scptCameraLookAtSmooth(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetSelector(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdTrackUp(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraRotateTo(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraRestoreSavedState(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraSetGridView(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraDisplacementResetPitch(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraMode11Displacement(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraFrameActor(s32, scptRuntimeCommandRecord *);
extern s32 fn_80205E48(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraOrbitAngles(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraPlayObjectMotions(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraChaseDisplacement(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraChasePosition(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraTargetOrbit(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraPositionTargetOffset(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraCollisionSearch(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraDeferredFollow(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraTrackActor(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraDisplacement(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraPosition(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraCaptureGamePose(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraCancelCommands(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCameraKeepState(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdMapChange(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdMapChangeReset(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSkyMapWarp(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCancelActorMoveCommands(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdStopActorMotion(s32, scptRuntimeCommandRecord *);
extern s32 scptCl(s32, scptRuntimeCommandRecord *);
extern s32 scptRet(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPlayerModelSwap(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdNecM(s32, scptRuntimeCommandRecord *);
extern s32 scptNecA(s32, scptRuntimeCommandRecord *);
extern s32 scptPutP(s32, scptRuntimeCommandRecord *);
extern s32 scptPutA(s32, scptRuntimeCommandRecord *);
extern s32 scptNormalFace(s32, scptRuntimeCommandRecord *);
extern s32 scptFace(s32, scptRuntimeCommandRecord *);
extern s32 scptLetsTalk(s32, scptRuntimeCommandRecord *);
extern s32 scptEnter(s32, scptRuntimeCommandRecord *);
extern s32 scptChangeParts(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdTextChange(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCWait(s32, scptRuntimeCommandRecord *);
extern s32 scptClF(s32, scptRuntimeCommandRecord *);
extern s32 scptFin(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdProll(s32, scptRuntimeCommandRecord *);
extern s32 scptMapDefMO(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPartsScale(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdScale(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdReSetShadow(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetShadow(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPlayerPlace(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPlayerPlacePose(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSelectorFromPlayerState(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSelect(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSelect1(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdStall(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPrintMessage(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdPrint(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdMessageWithTitleList(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdDiscoveryCountMessage(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdProgressMessage(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetMinimapMarker(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdMinimapSelect(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdShipSetType(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdCrewJoin(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSonarUiMode(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdHideFlightHudExtra(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdShowFlightHudExtra(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdHideFlightHud(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdShowFlightHud(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSequenceVolumeFade(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdAwardItemOnce(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdOpenTreasure(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdGiveFixedItemOnce(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdActorRestoreHome(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSetGroundObjectIds(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdUkitome(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdUkinoru(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdUkisugu1(s32, scptRuntimeCommandRecord *);
extern s32 scptUkisuguR(s32, scptRuntimeCommandRecord *);
extern s32 scptGetHakken(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbCallHook(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbHideTurnHud(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbShowTurnHud(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSetMenuRows(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSetCameraGroup(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSetSceneRoute(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbDefineCamera(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSetCameraPhaseTable(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbExitToScript(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbReturnToFieldScript(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbEnterBattleScript(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbDisableCameraMotion(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbEnableCameraMotion(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbGetFrame(s32, scptRuntimeCommandRecord *);
extern s32 fn_80214AA0(s32, scptRuntimeCommandRecord *);
extern s32 fn_80214B28(s32, scptRuntimeCommandRecord *);
extern s32 fn_80214C04(s32, scptRuntimeCommandRecord *);
extern s32 fn_80214CDC(s32, scptRuntimeCommandRecord *);
extern s32 fn_80214D6C(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbGetInfo(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSetCurrentScene(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSceneTableEnd(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSceneTableStart(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbStopClock(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbRunClock(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbBeginCommandMenu(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbCommandEnemy(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSetCameraRootTasks(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSetShipOrCameraPath(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbSetMenuOptions(s32, scptRuntimeCommandRecord *);
extern s32 scptCmdSbScene(s32, scptRuntimeCommandRecord *);
extern s32 scptSTUB(s32, scptRuntimeCommandRecord *);

scptCommandDefinition scptCommandTable[266] = {
    {1, 0x0000, 0x0000, scptCmdIf},
    {1, 0x0000, 0x0000, scptSTUB},
    {1, 0x0000, 0x0000, scptSTUB},
    {1, 0x0000, 0x0000, scptCmdSwitch},
    {1, 0x0000, 0x0000, scptSTUB},
    {1, 0x0000, 0x0000, scptCmdSetByte},
    {1, 0x0000, 0x0000, scptCmdSetSystemVar},
    {1, 0x0000, 0x0000, scptCmdSetFloat},
    {1, 0x0000, 0x0000, scptSTUB},
    {1, 0x0000, 0x0000, scptCmdSkipExpression},
    {1, 0x0000, 0x0000, scptCmdGoto},
    {1, 0x0000, 0x0000, scptCmdGosub},
    {0, 0x0000, 0x0000, scptCmdReturnOrEnd},
    {1, 0x0000, 0x0000, scptSTUB},
    {1, 0x0000, 0x0000, scptSTUB},
    {0, 0x0000, 0x0000, scptCmdYield},
    {1, 0x0000, 0x0000, scptCmdWaitFrames},
    {1, 0x0000, 0x0000, scptCmdSetFlag},
    {1, 0x0000, 0x0000, scptCmdClearFlag},
    {1, 0x0000, 0x0000, scptCmdToggleFlag},
    {1, 0x0000, 0x0000, scptCmdInventoryAddItem},
    {1, 0x0000, 0x0000, scptCmdInventoryRemoveItem},
    {1, 0x0000, 0x0000, scptCmdHalt},
    {0, 0x0000, 0x0000, scptCmdModelLoadWait},
    {0, 0x0001, 0x0000, scptCmdPrint},
    {0, 0x0001, 0x0000, scptCmdSelect1},
    {1, 0x0001, 0x0000, scptEnter},
    {1, 0x0001, 0x0000, scptLetsTalk},
    {1, 0x0002, 0x0000, scptDefMO},
    {0, 0x0002, 0x0000, scptPlayMO},
    {0, 0x0002, 0x0000, scptFace},
    {0, 0x0005, 0x0000, scptPutA},
    {0, 0x0005, 0x0000, scptPutP},
    {0, 0xFFFE, 0x0000, scptMVCB2},
    {0, 0x0005, 0x0000, scptMVR},
    {0, 0x0005, 0x0000, scptMV},
    {0, 0x0005, 0x0000, scptRollA},
    {0, 0x0005, 0x0000, scptRollP},
    {0, 0x0002, 0x0000, scptCmdNecM},
    {0, 0x0002, 0x0000, scptNecA},
    {0, 0x0001, 0x0000, scptCmdCameraTrackActor},
    {1, 0x0001, 0x0000, scptRet},
    {1, 0x0001, 0x0000, scptCl},
    {0, 0x0000, 0x0000, scptCmdMapChange},
    {1, 0x0006, 0x0000, scptCmdHaltThread},
    {0, 0x0001, 0x0000, scptCmdCameraCaptureGamePose},
    {0, 0xFFFE, 0x0000, scptCmdCameraRotateTo},
    {0, 0xFFFE, 0x0000, scptCameraLookAtSmooth},
    {0, 0x0001, 0x0000, scptCmdSetSelector},
    {0, 0xFFFE, 0x0000, scptCmdCameraSetFov},
    {1, 0xFFFE, 0x0000, scptCmdCameraSetPose},
    {1, 0x0001, 0x0000, scptCmdSoundPlayRanked},
    {1, 0xFFFE, 0x0000, scptCmdCameraSetLookAt},
    {1, 0x0005, 0x0000, scptMVJ},
    {1, 0x0001, 0x0000, scptCmdSoundBankPairLoadStub},
    {1, 0x0001, 0x0000, scptCmdBgmRequest},
    {1, 0x0001, 0x0000, scptCmdBgmFadeOut},
    {1, 0x0001, 0x0000, scptCmdInsertBackgroundUnsupported},
    {1, 0x0001, 0x0000, scptCmdDeleteBackgroundUnsupported},
    {0, 0x0001, 0x0000, scptCmdScreenFadeIn},
    {0, 0x0001, 0x0000, scptCmdScreenFadeOut},
    {0, 0x0004, 0x0000, scptHopen},
    {0, 0x0004, 0x0000, scptHclose},
    {0, 0x0004, 0x0000, scptHchange},
    {0, 0x0004, 0x0000, scptHread},
    {0, 0x0004, 0x0000, scptHset},
    {0, 0x0001, 0x0000, scptCmdSoundPlay},
    {0, 0x0001, 0x0000, scptKill},
    {0, 0x0001, 0x0000, scptCmdSelectorFromPlayerState},
    {0, 0x0001, 0x0000, scptCmdSoundBankLoadWait},
    {0, 0x0001, 0x0000, scptCmdCameraPosition},
    {0, 0x0001, 0x0000, scptCmdCameraDisplacement},
    {0, 0x0001, 0x0000, scptCmdCameraDeferredFollow},
    {0, 0x0001, 0x0000, scptCmdCameraCollisionSearch},
    {0, 0x0001, 0x0000, scptCmdCameraPositionTargetOffset},
    {0, 0x0001, 0x0000, scptCmdCameraTargetOrbit},
    {0, 0x0001, 0x0000, scptCmdCameraRestoreSavedState},
    {0, 0x0001, 0x0000, scptCmdPlayerPlace},
    {0, 0x0002, 0x0000, scptPlayColMO},
    {1, 0x0001, 0x0000, scptCmdFogSet},
    {1, 0x0001, 0x0000, scptCmdDisableFog},
    {1, 0x0001, 0x0000, scptCmdSetPrimaryLight},
    {1, 0x0001, 0x0000, scptLightAmbientSet},
    {1, 0x0001, 0x0000, scptCmdSetDirectionalLight},
    {1, 0x0001, 0x0000, scptCmdSetPointLight},
    {1, 0x0001, 0x0000, scptUkisuguR},
    {1, 0x0001, 0x0000, scptCmdUkisugu1},
    {1, 0x0001, 0x0000, scptCmdUkinoru},
    {1, 0x0001, 0x0000, scptCmdUkitome},
    {0, 0x0005, 0x0000, scptMVF},
    {0, 0x0005, 0x0000, scptMVS},
    {1, 0x0001, 0x0000, scptCmdSetGroundObjectIds},
    {1, 0x0001, 0x0000, scptCmdSetEnvironmentPlayerSource},
    {1, 0x0001, 0x0000, scptCmdSetEnvironmentVisibility},
    {1, 0x0001, 0x0000, scptCmdSetEnvironmentSource},
    {1, 0x0001, 0x0000, scptCmdCameraChasePosition},
    {1, 0x0001, 0x0000, scptCmdCameraChaseDisplacement},
    {1, 0x0001, 0x0000, scptChangeParts},
    {1, 0x0001, 0x0000, scptCmdTaskOn},
    {1, 0x0001, 0x0000, scptCmdTaskOff},
    {0, 0x0001, 0x0000, scptCmdTextChange},
    {1, 0x0001, 0x0000, scptCmdSoundStopExceptMusic},
    {1, 0x0001, 0x0000, scptCmdSoundStop},
    {1, 0x0001, 0x0000, scptCmdSoundStopEffects},
    {1, 0xFFFE, 0x0000, scptCmdCameraShakeStart},
    {1, 0xFFFE, 0x0000, scptCmdCameraShakeFadeOut},
    {1, 0x0001, 0x0000, scptParentOn},
    {1, 0x0001, 0x0000, scptParentOff},
    {1, 0x0005, 0x0000, scptMVSF},
    {1, 0x0001, 0x0000, scptCmdFogSetLevels},
    {1, 0x0001, 0x0000, scptCmdModelUnload},
    {1, 0xFFFE, 0x0000, scptCmdCameraPlayObjectMotions},
    {1, 0x0001, 0x0000, scptCmdRequestBattle},
    {0, 0x0001, 0x0000, scptCmdWaitModelFileLoaded},
    {0, 0x0001, 0x0000, scptCmdSetCollisionObjectKey},
    {0, 0x0001, 0x0000, scptCmdMapChangeFixed},
    {0, 0x0001, 0x0000, scptCmdSoundCreateSequenceTask},
    {0, 0x0001, 0x0000, scptCmdCWait},
    {0, 0x0001, 0x0000, scptFin},
    {0, 0x0001, 0x0000, scptClF},
    {0, 0x0002, 0x0000, scptPlayMO3},
    {0, 0xFFFE, 0x0000, scptMVCA},
    {0, 0x0001, 0x0000, scptCmdCameraOrbitAngles},
    {0, 0xFFFE, 0x0000, scptCmdTrackUp},
    {0, 0xFFFE, 0x0000, scptCmdFovBlend},
    {0, 0xFFFE, 0x0000, scptCmdCameraCancelCommands},
    {0, 0x0001, 0x0000, scptCmdCancelActorMoveCommands},
    {0, 0x0001, 0x0000, scptCmdStopActorMotion},
    {0, 0x0002, 0x0000, scptPlayMO2},
    {0, 0x0001, 0x0000, scptCmdDefer},
    {0, 0x0005, 0x0000, scptMV2},
    {0, 0x0001, 0x0000, scptCmdLightAmbientKeys},
    {0, 0x0001, 0x0000, scptCmdLightDirectionalKeys},
    {0, 0x0001, 0x0000, scptCmdLightPointKeys},
    {0, 0x0002, 0x0000, scptCmdProll},
    {0, 0x0001, 0x0000, scptCmdActorDepthTest},
    {0, 0x0005, 0x0000, scptCmdScale},
    {0, 0x0001, 0x0000, scptCmdPlayerModelSwap},
    {0, 0x0001, 0x0000, scptCmdSaveMenu},
    {0, 0xFFFE, 0x0000, scptMVCALP},
    {0, 0x0001, 0x0000, scptCmdFadeInGray},
    {0, 0x0001, 0x0000, scptCmdFadeOutGray},
    {0, 0x0001, 0x0000, scptCmdFadeInColor},
    {0, 0x0001, 0x0000, scptCmdStall},
    {0, 0x0001, 0x0000, scptCmdPrintMessage},
    {0, 0x0001, 0x0000, scptCmdRandomVariable},
    {0, 0x0001, 0x0000, scptActorTransformGet},
    {0, 0x0001, 0x0000, scptCmdSoundCreateCameraEmitter},
    {0, 0x0001, 0x0000, scptCmdLightPrimaryKeys},
    {0, 0x0001, 0x0000, scptCmdEnterResourceActors},
    {0, 0x0001, 0x0000, scptCmdReleaseResourceActors},
    {0, 0x0001, 0x0000, fn_801FF380},
    {0, 0x0001, 0x0000, scptCmdActorRestoreHome},
    {1, 0x0001, 0x0000, scptCmdSetVibrationPattern},
    {0, 0x0001, 0x0000, scptCmdOpenTreasure},
    {0, 0x0001, 0x0000, scptCmdSelect},
    {0, 0x0001, 0x0000, scptCmdRestorePlayerPose},
    {1, 0x0001, 0x0000, scptCmdPartyMemberAdd},
    {1, 0x0001, 0x0000, scptCmdPartyOutMember},
    {0, 0xFFFE, 0x0000, scptMVCA3},
    {0, 0x0001, 0x0000, scptCmdPlayerPlacePose},
    {0, 0x0005, 0x0000, scptCmdActorMoveTimedCurveWithRotation},
    {1, 0x0001, 0x0000, fn_80205E48},
    {1, 0x0001, 0x0000, scptCmdCameraFrameActor},
    {1, 0x0001, 0x0000, scptCmdHclr},
    {1, 0x0001, 0x0000, scptCmdSbScene},
    {1, 0x0001, 0x0000, scptCmdSbSetShipOrCameraPath},
    {1, 0x0001, 0x0000, scptCmdSbBeginCommandMenu},
    {1, 0x0001, 0x0000, scptCmdDisableAutomaticBrightness},
    {1, 0x0001, 0x0000, scptCmdSetModelCaptureRegion},
    {1, 0x0001, 0x0000, scptCmdSbRunClock},
    {1, 0x0001, 0x0000, scptCmdSbStopClock},
    {1, 0x0001, 0x0000, scptCmdSbSceneTableStart},
    {1, 0x0001, 0x0000, scptCmdSbSceneTableEnd},
    {1, 0x0001, 0x0000, scptCmdSbSetCurrentScene},
    {0, 0x0001, 0x0000, scptCmdActorParticleEffect},
    {0, 0x0001, 0x0000, scptCmdPartsScale},
    {0, 0x0001, 0x0000, scptGetHakken},
    {1, 0x0001, 0x0000, scptCmdCameraTrackActorFromPosition},
    {1, 0x0001, 0x0000, scptCmdCameraDisplacementResetPitch},
    {0, 0x0001, 0x0000, scptHSetTask},
    {0, 0x0001, 0x0000, scptCmdShopOpen},
    {0, 0x0001, 0x0000, scptSTUB},
    {1, 0x0001, 0x0000, scptCmdItemCountGet},
    {1, 0x0001, 0x0000, scptCmdCameraSetGridView},
    {1, 0x0001, 0x0000, scptCmdShowFlightHud},
    {1, 0x0001, 0x0000, scptCmdHideFlightHud},
    {1, 0x0001, 0x0000, scptCmdShowFlightHudExtra},
    {1, 0x0001, 0x0000, scptCmdHideFlightHudExtra},
    {0, 0x0001, 0x0000, scptSTUB},
    {1, 0x0001, 0x0000, scptMapDefMO},
    {1, 0x0001, 0x0000, scptCmdSbGetInfo},
    {1, 0x0001, 0x0000, fn_80214D6C},
    {1, 0x0001, 0x0000, fn_80214CDC},
    {1, 0x0001, 0x0000, fn_80214C04},
    {0, 0x0001, 0x0000, scptKeyWait},
    {1, 0x0001, 0x0000, scptCmdCameraKeepState},
    {1, 0x0001, 0x0000, scptCmdSbSetCameraRootTasks},
    {1, 0x0001, 0x0000, scptCmdSetShadow},
    {1, 0x0001, 0x0000, scptCmdReSetShadow},
    {0, 0x0001, 0x0000, scptSTUB},
    {1, 0x0001, 0x0000, scptCmdPartyRestoreHp},
    {1, 0x0001, 0x0000, scptCmdPartyRestoreMp},
    {0, 0x0001, 0x0000, scptCmdSoundEmitterStop},
    {1, 0x0001, 0x0000, fn_80214B28},
    {1, 0x0001, 0x0000, fn_80214AA0},
    {1, 0x0001, 0x0000, scptCmdSbGetFrame},
    {1, 0x0001, 0x0000, scptCmdSequenceVolumeFade},
    {1, 0x0001, 0x0000, scptCmdSbEnableCameraMotion},
    {1, 0x0001, 0x0000, scptCmdSbDisableCameraMotion},
    {1, 0x0001, 0x0000, scptCmdSbEnterBattleScript},
    {1, 0x0001, 0x0000, scptCmdSbReturnToFieldScript},
    {1, 0x0001, 0x0000, scptCmdSbCommandEnemy},
    {1, 0x0001, 0x0000, scptCmdSbSetMenuOptions},
    {0, 0x0001, 0x0000, scptCmdMapChangeReset},
    {1, 0x0001, 0x0000, scptCmdStreamPrepare},
    {1, 0x0001, 0x0000, scptCmdStartPreparedStream},
    {1, 0x0001, 0x0000, scptCmdSonarUiMode},
    {1, 0x0001, 0x0000, scptCmdCrewJoin},
    {1, 0x0001, 0x0000, scptCmdSkyMapConvert},
    {1, 0x0001, 0x0000, scptParentOnD},
    {1, 0x0001, 0x0000, scptParentOffD},
    {1, 0x0001, 0x0000, scptCmdShipSetType},
    {1, 0x0001, 0x0000, scptCmdSbSetCameraPhaseTable},
    {1, 0x0001, 0x0000, scptCmdSbDefineCamera},
    {1, 0x0001, 0x0000, scptCmdSbSetSceneRoute},
    {1, 0x0001, 0x0000, scptCmdSbSetMenuRows},
    {1, 0x0001, 0x0000, scptCmdPartyRemoveMemberAndEquipment},
    {1, 0x0001, 0x0000, scptCmdPartySwapBackup},
    {1, 0x0001, 0x0000, scptCmdPartyMergeBackup},
    {1, 0x0001, 0x0000, scptCmdCameraMode11Displacement},
    {0, 0x0001, 0x0000, scptCmdOpenRankedShop},
    {1, 0x0001, 0x0000, scptCmdSbSetCameraGroup},
    {0, 0x0001, 0x0000, scptCmdGiveFixedItemOnce},
    {0, 0x0001, 0x0000, scptCmdNop},
    {1, 0x0001, 0x0000, scptCmdMinimapSelect},
    {1, 0x0001, 0x0000, scptCmdSetMinimapMarker},
    {0, 0x0001, 0x0000, scptCmdExitFieldToTitle},
    {0, 0x0001, 0x0000, scptCmdSkyMapWarp},
    {1, 0x0001, 0x0000, scptCmdSetRumbleFadeDivisor},
    {1, 0x0001, 0x0000, scptCmdScreenEffectStart},
    {1, 0x0001, 0x0000, scptCmdScreenEffectStop},
    {1, 0x0001, 0x0000, scptCmdPartySkillFlag},
    {0, 0x0001, 0x0000, scptCmdSoundCreatePlayerEmitter},
    {0, 0x0001, 0x0000, scptCmdAwardItemOnce},
    {1, 0x0001, 0x0000, scptCmdTaskOnListContinue},
    {1, 0x0001, 0x0000, scptCmdTaskOffListContinue},
    {0, 0x0001, 0x0000, scptCmdSoundStopAll},
    {0, 0x0001, 0x0000, scptCmdSoundBankLoadAsync},
    {1, 0x0001, 0x0000, scptNormalFace},
    {0, 0x0001, 0x0000, scptCmdSoundBankWaitIdle},
    {1, 0x0001, 0x0000, scptCmdDirectionalLightFlicker},
    {1, 0x0001, 0x0000, scptCmdAmbientLightFlicker},
    {1, 0x0001, 0x0000, scptCmdPointLightFlicker},
    {1, 0x0001, 0x0000, scptCmdSbShowTurnHud},
    {1, 0x0001, 0x0000, scptCmdSbHideTurnHud},
    {0, 0x0001, 0x0000, scptSkipExpression},
    {1, 0x0001, 0x0000, scptCmdSbExitToScript},
    {1, 0x0001, 0x0000, scptCmdDeleteTaskList},
    {0, 0x0001, 0x0000, scptCmdProgressMessage},
    {0, 0x0001, 0x0000, scptCmdShipRestoreHp},
    {0, 0x0001, 0x0000, scptCmdDiscoveryCountMessage},
    {0, 0x0001, 0x0000, scptCmdFadeOutColor},
    {0, 0x0001, 0x0000, scptCmdSbCallHook},
    {0, 0x0005, 0x0000, scptCmdActorChildSetPose},
    {0, 0x0001, 0x0000, scptCmdMessageWithTitleList},
};

/* [V] Scalar/string pool owned by this unit. Compiler-generated signed and
 * unsigned conversion doubles supply the two bias literals. */
const f32 scptOnePercent = 0.01f;
const f32 scptRandomUnitScale = 1.0f / 32768.0f;
const f32 scptFloatOne = 1.0f;
const f32 scptRumbleStopThreshold = 0.1f;
const f32 scptRumbleLevelSeven = 7.0f;
const f32 scptRumbleLevelSix = 6.0f;
const f32 scptRumbleLevelFive = 5.0f;
const f32 scptRumbleLevelFour = 4.0f;
const f32 scptRumbleLevelThree = 3.0f;
const f32 scptRumbleLevelTwo = 2.0f;
const f32 scptRumbleAlternatingThreshold = 0.5f;
const char scptLoopLabelName[5] = "loop";
const char scptInitLabelName[5] = "init";
const u32 gap_09_8034C32C_sdata2 = 0;
