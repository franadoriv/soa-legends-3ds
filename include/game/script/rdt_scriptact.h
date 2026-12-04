#ifndef GAME_SCRIPT_RDT_SCRIPTACT_H
#define GAME_SCRIPT_RDT_SCRIPTACT_H

#include "types.h"
#include "game/system/game_state.h"

/* [V] Access widths and offsets checked against 801F5468-801F7B14.
 * [I] Offset names and partial types are not recovered source declarations.
 * Pointers have the matching target's four-byte size. */
typedef union scptWord {
    u32 word;
    f32 floatValue;
} scptWord;

typedef struct scptParticleEffect {
    u8 unk0[0x1C];
    void *quads;
    void *particles;
    u8 unk24[0x64];
} scptParticleEffect;

typedef struct scptActorParticleRequest {
    u32 status;
    u8 unk4[0x14];
    u16 actorId;
    u8 unk1A[2];
    scptParticleEffect *effect;
    u8 unk20[0x24];
} scptActorParticleRequest;

typedef struct scptCommandRecord {
    u32 active;
    u32 continueScript;
    s32 requestAccepted;
    void *command;
    s16 retryCount;
    u8 unk12[0xA];
    scptWord *cursor;
    u32 eventType;
    u32 actorId;
    u32 eventOrder;
    void *eventPayload;
    scptActorParticleRequest *work;
} scptCommandRecord;

typedef struct scptCameraPath {
    u32 pointCount;
    u32 segmentIndex;
    s32 *segmentFrames;
    f32 **positions;
    f32 **positionControls;
    f32 **targets;
    f32 **targetControls;
    f32 *rollDegrees;
} scptCameraPath;

typedef struct scptEnteredActorSlot {
    s32 occupied;
    s32 actorId;
} scptEnteredActorSlot;

/* [V] Return-stack slot 32 at +18FC overlaps the first camera float.
 * The push and pop handlers use one-based slots and allow this last slot. */
typedef union scptReturnStackCameraOverlay {
    scptWord *returnAddresses[33];
    struct {
        scptWord *returnAddresses[32];
        f32 position[3];
    } cameraOverlay;
} scptReturnStackCameraOverlay;

typedef struct scptState {
    void *bytecode;
    scptWord *cursor;
    s16 requestSerial;
    s16 activeRecordCount;
    u32 recordCapacity;
    void *records;
    void *deferredJobs;
    scptEnteredActorSlot enteredActors[256];
    scptWord endInstruction;
    u8 unk81C[4];
    void *labelTable;
    u32 labelCount;
    u8 unk828[0xD1C];
    s32 systemVariables[76];
    f32 floatVariables[128];
    u32 executionActive;
    s16 returnStackCapacity;
    s16 returnStackDepth;
    scptReturnStackCameraOverlay returnStackCamera;
    s32 cameraAngles[2];
    s32 cameraRoll;
    scptCameraPath *cameraPath;
    s32 cameraFrame;
    u32 unk191C;
} scptState;

#ifdef __MWERKS__
typedef char scptWordSizeCheck[sizeof(scptWord) == 4 ? 1 : -1];
typedef char scptCommandRecordSizeCheck[sizeof(scptCommandRecord) == 0x34 ? 1 : -1];
typedef char scptParticleEffectSizeCheck[sizeof(scptParticleEffect) == 0x88 ? 1 : -1];
typedef char scptActorParticleRequestSizeCheck[sizeof(scptActorParticleRequest) == 0x44 ? 1 : -1];
typedef char scptStateSizeCheck[sizeof(scptState) == 0x1920 ? 1 : -1];
#endif

extern scptState lbl_8030CEA0;
extern u8 lbl_80310A1C[];
extern u32 lbl_80310B3C[];
extern s32 lbl_80347474;
extern const u32 effBurstParticleCount;
extern s32 scptWaitFrameCount;
extern s32 scptWaitElapsedFrames;

s32 scptCmdActorParticleEffect(u16 flags, scptCommandRecord *record);
s32 scptCmdWaitFrames(u16 flags, scptCommandRecord *record);
s32 scptCmdDefer(u16 flags, scptCommandRecord *record);
s32 scptCmdHalt(u16 flags, scptCommandRecord *record);
s32 scptCmdInventoryRemoveItem(u16 flags, scptCommandRecord *record);
s32 scptCmdInventoryAddItem(u16 flags, scptCommandRecord *record);
s32 scptCmdToggleFlag(u16 flags, scptCommandRecord *record);
s32 scptCmdClearFlag(u16 flags, scptCommandRecord *record);
s32 scptCmdSetFlag(u16 flags, scptCommandRecord *record);
s32 scptCmdYield(u16 flags, scptCommandRecord *record);
s32 scptCmdReturnOrEnd(u16 flags, scptCommandRecord *record);
s32 scptCmdGosub(u16 flags, scptCommandRecord *record);
s32 scptCmdGoto(u16 flags, scptCommandRecord *record);
s32 scptCmdSetFloat(u16 flags, scptCommandRecord *record);
s32 scptCmdSetSystemVar(u16 flags, scptCommandRecord *record);
s32 scptCmdSetByte(u16 flags, scptCommandRecord *record);
s32 scptCmdSwitch(u16 flags, scptCommandRecord *record);
s32 scptCmdIf(u16 flags, scptCommandRecord *record);
s32 scptCmdSkipExpression(u16 flags, scptCommandRecord *record);
s32 scptSTUB(u16 flags, scptCommandRecord *record);
f32 scptAnarize(scptWord **cursorRef);
s16 scptFindEnteredActorSlot(s32 actorId);
s16 scptReserveEnteredActorSlot(s32 actorId);
s32 scptLoad(const char *fileName);
s32 scptUnload(void);
void scptFreeCameraPath(void);
void scptUpdateLoopingCameraPath(void);
s32 scptArrayAlloc(void);
void scptSetSystemVar15(s32 value);

/* [V] Call registers and callee accesses inspected in the generated assembly.
 * [I] Return values ignored here are declared void; API names remain unknown. */
void scptRegisterCommandWorkEvent(scptCommandRecord *, u32, u16, u16, s16, scptActorParticleRequest *);
s32 scptEventTryAddRecord(u32, u32, u32, void *);
s32 scptDeferCommand(s32, scptWord *);
void inventoryRemoveItem(s16);
void inventoryAddItem(s16);
void playerCalcRank(void);
void sndTrimSceneAudio(void);
void effScreenReleaseAndReset(void);
void scptResetRumble(void);
void bezierEvalCubicVec3(f32 *, f32 *, f32 *, f32 *, f32 *, f32, f32);
void vecCalcPitchYawBetweenPoints(f32 *, f32 *, s32 *);
void *memcpy(void *, const void *, u32);
void *memset(void *, s32, u32);

#endif
