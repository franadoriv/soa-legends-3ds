#ifndef GAME_SCRIPT_SCPT_ACTOR_SOUND_EFFECT_COMMANDS_H
#define GAME_SCRIPT_SCPT_ACTOR_SOUND_EFFECT_COMMANDS_H

#include "types.h"

/* [V] Access widths/layouts checked in 801F7B14-801FCFF0 and the
 * 80211298/802109E8 script dispatchers. Names describe observed uses;
 * [I] these are not recovered source type names. */
typedef union scptActionWord {
    u32 word;
    f32 number;
} scptActionWord;

typedef struct scptActionRecord {
    u32 active, continueScript;
    s32 requestAccepted;
    void *command;
    s16 retryCount;
    u8 unknown12[0xA];
    scptActionWord *cursor;
    u32 eventType, actorId, eventOrder;
    void *eventPayload;
    void *work;
} scptActionRecord;

typedef struct scptActionVector { f32 x, y, z; } scptActionVector;
typedef struct scptActionWaypoint {
    scptActionVector position;
    scptActionVector rotationDegrees;
    f32 speedOrDuration;
    s32 motionId, secondaryMotionOrEasing;
    f32 motionRateDivisor;
    s32 groundSelector, motionFlags;
} scptActionWaypoint;

typedef struct scptActionActor scptActionActor;
typedef struct scptActionActorContext {
    u8 unknown0[8];
    scptActionActor *actor;
} scptActionActorContext;
struct scptActionActor {
    u8 unknown0[0x38];
    scptActionVector position;
    u8 unknown44[0x194];
    scptActionActorContext *scriptContext;
};

/* [V] The same 0x44-byte allocation carries several command payloads.
 * Union members preserve the word/float/pointer views at the same slots. */
typedef union scptActionOperand {
    s32 integer;
    u32 word;
    f32 number;
    void *pointer;
    scptActionWaypoint *points;
} scptActionOperand;
typedef struct scptActionWork {
    u32 status;
    u8 unknown4[0x14];
    u16 actorId, commandActorId;
    scptActionOperand argument0, argument1, argument2, argument3, argument4, argument5, argument6, argument7, argument8, argument9;
} scptActionWork;

typedef struct scptActionStateView {
    u8 unknown0[8];
    s16 requestSerial;
    u8 unknownA[0x1572];
    u32 lastSoundHandle;
} scptActionStateView;
typedef struct scptCameraShakeParameters {
    s32 horizontal;
    f32 amplitude;
    s32 periodFrames;
} scptCameraShakeParameters;

#ifdef __MWERKS__
typedef char scptActionRecordSize[sizeof(scptActionRecord) == 0x34 ? 1 : -1];
typedef char scptActionWaypointSize[sizeof(scptActionWaypoint) == 0x30 ? 1 : -1];
typedef char scptActionWorkSize[sizeof(scptActionWork) == 0x44 ? 1 : -1];
typedef char scptActionActorSize[sizeof(scptActionActor) == 0x1DC ? 1 : -1];
#endif

s32 scptCmdSoundBankWaitIdle(u16, scptActionRecord *);
s16 scptCmdSoundBankLoadAsync(u16, scptActionRecord *);
s32 scptCmdScreenEffectStop(u16, scptActionRecord *);
s16 scptCmdScreenEffectStart(u16, scptActionRecord *);
s32 scptCmdActorChildSetPose(u16, scptActionRecord *);
s32 scptCmdActorMoveTimedCurveWithRotation(u16, scptActionRecord *);
s32 scptPlayMO3(u16, scptActionRecord *);
s32 scptMV2(u16, scptActionRecord *);
s32 scptPlayMO2(u16, scptActionRecord *);
s32 scptParentOff(u16, scptActionRecord *);
s32 scptParentOn(u16, scptActionRecord *);
s32 scptCmdCameraShakeFadeOut(u16, scptActionRecord *);
s32 scptCmdCameraShakeStart(u16, scptActionRecord *);
s32 scptCmdSoundStopAll(u16, scptActionRecord *);
s32 scptCmdSoundStopEffects(u16, scptActionRecord *);
s32 scptCmdSoundStop(u16, scptActionRecord *);
s16 scptCmdSoundPlay(u16, scptActionRecord *);
s16 scptCmdSoundStopExceptMusic(u16, scptActionRecord *);
s32 scptCmdSoundEmitterStop(u16, scptActionRecord *);
s32 scptCmdSoundCreatePlayerEmitter(u16, scptActionRecord *);
s32 scptCmdSoundCreateCameraEmitter(u16, scptActionRecord *);
s32 scptCmdSoundCreateSequenceTask(u16, scptActionRecord *);
s16 scptCmdSoundPlayRanked(u16, scptActionRecord *);
s16 scptCmdSoundBankLoadWait(u16, scptActionRecord *);
s32 scptCmdBgmFadeOut(u16, scptActionRecord *);
s32 scptCmdBgmRequest(u16, scptActionRecord *);
s16 scptCmdSoundBankPairLoadStub(u16, scptActionRecord *);
s32 scptMVJ(u16, scptActionRecord *);
s32 scptMVSF(u16, scptActionRecord *);
s32 scptMVS(u16, scptActionRecord *);
s32 scptMVF(u16, scptActionRecord *);
s32 scptDefMO(u16, scptActionRecord *);
s32 scptPlayColMO(u16, scptActionRecord *);
s32 scptPlayMO(u16, scptActionRecord *);
s32 scptRollP(u16, scptActionRecord *);
s32 scptRollA(u16, scptActionRecord *);
s32 scptMVR(u16, scptActionRecord *);
s32 scptMV(u16, scptActionRecord *);

#endif
