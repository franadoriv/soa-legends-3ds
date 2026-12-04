#ifndef GAME_SCRIPT_SCPT_RUNTIME_H
#define GAME_SCRIPT_SCPT_RUNTIME_H

#include "game/task.h"

/* [V] Offsets, widths and strides are from 802107A4-80212A78.
 * [I] Partial layouts and signatures, not recovered historical types. */
typedef struct scptRuntimeCommandWork {
    s32 status;
    s32 recordIndex;
    s16 phase;
    u8 unkA[2];
    u32 unkC, unk10;
    u8 unk14[4];
    u16 actorId;
    u8 unk1A[2];
    u32 enteredActorSlot;
    u8 unk20[0x24];
} scptRuntimeCommandWork;

typedef struct scptRuntimeCommandRecord {
    s32 active, continueScript, requestAccepted;
    scptRuntimeCommandWork *commandWork;
    u16 retryCount, tag;
    s32 recordIndex;
    u32 opcode;
    u32 *cursor;
    u32 eventType, actorId, eventOrder;
    void *eventPayload, *allocatedWork;
} scptRuntimeCommandRecord;

typedef struct scptCommandDefinition {
    u32 continueScript;
    u16 tag, unk6;
    s32 (*handler)(s32, scptRuntimeCommandRecord *);
} scptCommandDefinition;
typedef struct scptDeferredCommand {
    s32 delayFrames;
    u32 *cursor;
} scptDeferredCommand;
typedef struct scptLabelEntry {
    u32 codeOffset;
    char labelName[16];
} scptLabelEntry;
typedef struct scptLightKeyframe {
    f32 vectorAndColor[6];
    u32 durationFrames;
    f32 unk1C, unk20;
} scptLightKeyframe;
typedef struct scptRumblePatternEntry {
    u8 strength;
    s8 loopControl;
    u16 durationFrames;
} scptRumblePatternEntry;
typedef struct scptRumbleRequest {
    u8 unk0, modeFlags, strength, unk3, unk4;
} scptRumbleRequest;
typedef struct scptRuntimeState {
    u32 *bytecode, *cursor;
    s16 requestSerial, activeRecordCount;
    u8 recordCapacityBytes[4];
    scptRuntimeCommandRecord *records;
    scptDeferredCommand *deferredCommands;
    s32 enteredActorWords[512];
    u32 endInstructionWords[2];
    scptLabelEntry *labels;
    u32 labelCount;
    s32 rumbleChannel, rumbleMode;
    f32 rumbleStrength;
    s32 rumbleFadeDivisor;
    u32 rumbleRepeatLimit, rumblePatternFrame;
    u16 rumblePatternCount, rumblePatternIndex;
    u32 rumbleRepeatCount;
    scptRumblePatternEntry rumblePattern[256];
    scptRumbleRequest rumbleRequest;
    u8 unkC4D[0x1B];
    s32 lightTrackActive[7];
    u16 lightKeyCount[7];
    u8 unkC92[2];
    s32 lightFrame[7], lightDuration[7];
    scptLightKeyframe lightKeys[7][8];
    s32 lightAttenuationEnabled[7];
    u8 lightAttenuationPercent[7];
    u8 unk14CF[0x445];
} scptRuntimeState;

typedef struct scptRuntimeActorContext {
    u8 unk0[8];
    struct scptRuntimeActorView *actor;
} scptRuntimeActorContext;
typedef struct scptRuntimeActorView {
    u8 unk0[0x168];
    s16 commandPhase;
    u8 unk16A[0x6E];
    scptRuntimeActorContext *scriptContext;
} scptRuntimeActorView;

/* [V] Four-byte target pointers and the reference's allocation/copy strides. */
typedef char scptRuntimeCommandWorkSizeCheck[(sizeof(scptRuntimeCommandWork) == 0x44) ? 1 : -1];
typedef char scptRuntimeCommandRecordSizeCheck[(sizeof(scptRuntimeCommandRecord) == 0x34) ? 1 : -1];
typedef char scptCommandDefinitionSizeCheck[(sizeof(scptCommandDefinition) == 0xC) ? 1 : -1];
typedef char scptDeferredCommandSizeCheck[(sizeof(scptDeferredCommand) == 8) ? 1 : -1];
typedef char scptLabelEntrySizeCheck[(sizeof(scptLabelEntry) == 0x14) ? 1 : -1];
typedef char scptLightKeyframeSizeCheck[(sizeof(scptLightKeyframe) == 0x24) ? 1 : -1];

scptRuntimeCommandWork *scptAllocateActorRemovalCommand(scptRuntimeCommandRecord *, u32);
scptRuntimeCommandWork *tolObjSendEnter(scptRuntimeCommandRecord *, u32);
void scptTskDestructForActor(s32, scptRuntimeActorView *);
void scptTskDestruct(s32);
void scptTskDestructCameraCommands(void);
void scptReleaseActorCommandRecords(u32);
void scptTskDestructByIdAndTag(u32, s32);
s32 scptAddActiveCommandRecord(scptRuntimeCommandRecord *);
void scptRegisterCommandWorkEvent(scptRuntimeCommandRecord *, u32, u32, u32, u32, scptRuntimeCommandWork *);
void scptRegisterCommandPayloadEvent(scptRuntimeCommandRecord *, u32, u32, u32, u32, void *);
s32 scptIsCommandRunning(u32);
s32 scptDispatchCommand(u32 **, s32);
s32 scptDeferCommand(s32, u32 *);
void lightAdvanceKeyframeAnimation(void);
void rumbleStepPatternPlayback(void);
void scptSetRumbleMode(s32, f32);
s32 scptGetRumbleChannel(void);
void scptResetRumble(void);
void scptUpdate(void);
void scptInitial(void);

#endif
