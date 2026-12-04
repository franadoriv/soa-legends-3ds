#ifndef GAME_FIELD_FLD_HOUSE_H
#define GAME_FIELD_FLD_HOUSE_H

#include "game/task.h"

/* [V] Partial layouts checked against 800DE228-800E126C, including the
 * 8-byte request and the callback tables. [I] Historical types are unknown. */
typedef struct fldHouseTransitionRequest {
    s8 status, targetIndex, visibilityLimit;
    u8 unk3;
    s32 createdFrame;
} fldHouseTransitionRequest;

typedef struct fldHouseVisibilityCommand {
    s32 status;
    u8 unk4[0x18];
    u32 visibilityLimit, targetIndex;
} fldHouseVisibilityCommand;

typedef struct fldHouseEventRecord {
    u32 kind, key;
    union { u32 word; fldHouseTransitionRequest *request; } orderOrRequest;
    fldHouseVisibilityCommand *command;
} fldHouseEventRecord;

typedef struct fldHouseParameters {
    s32 count;
    u8 unk4[0xC];
    s32 drawOrderOffset;
    u8 unk14[0x10];
    u32 houseIndex, yawSpeed;
    s32 targetYawDegrees;
} fldHouseParameters;

typedef struct fldHouseTable { u32 unk0, unk4; void *unk8; } fldHouseTable;
typedef struct fldHouseResource {
    u32 unk0, id;
    u8 unk8[8];
    fldHouseParameters *parameters;
    u8 unk14[8];
    fldHouseTable *motions;
    u8 unk20[0x34];
    f32 baseYawDegrees;
} fldHouseResource;
typedef struct fldHouseTextureList { u32 unk0; void *textureCount; } fldHouseTextureList;
typedef struct fldHouseMldFile { u32 recordCount; } fldHouseMldFile;
typedef struct fldHouseCollider { void (*acceptCollision)(void); } fldHouseCollider;

typedef struct fldHouseWork {
    u8 unk0[0x1C];
    f32 visibilityOffset;
    u8 unk20[0x28];
    s32 yaw;
    u8 unk4C[0x28];
    s16 unk74;
    u8 unk76[0x72];
    fldHouseTable *motion;
    void *secondaryMotion;
    u8 unkF0[0x10];
    fldHouseTextureList *textureList;
    u8 unk104[0xC];
    s32 targetPitch, targetYaw, targetRoll;
    u8 unk11C[0x48];
    f32 yawStepDegrees;
    s16 loadState;
    u8 unk16A[0x10];
    u16 id;
    u8 unk17C[4];
    s32 transitionFrames;
    u8 unk184[8];
    f32 motionFrame, motionSpeed;
    u8 unk194[4];
    s32 motionComplete;
    u8 unk19C[0x20];
    fldHouseCollider *collider;
    u8 unk1C0[8];
    fldHouseResource *resource;
    u8 unk1CC[0x20];
    s8 visibilityActive, visibilityLimit, targetIndex;
    u8 unk1EF[0x4D];
    fldHouseTransitionRequest *transitionRequest;
    u8 unk240[0x10];
    f32 fadeStep, targetYawDegrees;
    u8 unk258[4];
    void *loadTask;
    fldHouseMldFile *loadedMld;
    UnkTask **childTasks;
    fldHouseVisibilityCommand *activeCommand;
} fldHouseWork;

typedef struct fldHouseTransitionCallbacks {
    void (*initialize)(fldHouseWork *);
    void (*startEnter)(fldHouseWork *);
    void (*finishEnter)(fldHouseWork *);
    void (*startExit)(fldHouseWork *);
    void (*reset)(fldHouseWork *);
    s32 (*step)(fldHouseWork *);
} fldHouseTransitionCallbacks;

#ifdef __MWERKS__
typedef char fldHouseWorkSize[sizeof(fldHouseWork) == 0x26C ? 1 : -1];
typedef char fldHouseTransitionRequestSize[sizeof(fldHouseTransitionRequest) == 8 ? 1 : -1];
typedef char fldHouseTransitionCallbacksSize[sizeof(fldHouseTransitionCallbacks) == 0x18 ? 1 : -1];
#endif

s32 fldVisibilityStepFadeToEndpoint(f32 *value, f32 step);
void fldHouseReadVisibilityEvent(fldHouseEventRecord *, s8 *, s8 *, s8 *);
s32 fldHouseMatchOtherEventKey(fldHouseEventRecord *, fldHouseEventRecord *);
s32 fldHouseMatchEventKey(fldHouseEventRecord *, fldHouseEventRecord *);
fldHouseEventRecord *fldHouseFindVisibilityEvent(fldHouseWork *);
s32 fldVisibilityGetIdSide(u32);
s32 fldVisibilityGetIdDigit(u32);
s32 fldVisibilityGetIdKey(u32);
u16 fldHouseResolveLoadEventState(fldHouseWork *);
void fldHouseUpdateModelLoad(UnkTask *);
void hload(UnkTask *);
void fldHouseUpdateInteriorTransition(UnkTask *, const fldHouseTransitionCallbacks *);
s32 fldHouseIsMotionComplete(fldHouseWork *);
void fldHouseResetMotionTransition(fldHouseWork *);
void fldHouseStartReverseMotion(fldHouseWork *);
void fldHouseSetMotionToLastFrame(fldHouseWork *);
void fldHouseStartForwardMotion(fldHouseWork *);
void fldHouseInitializeMotionTransition(fldHouseWork *);
void housein2(UnkTask *);
s32 fldHouseStepYawTransition(fldHouseWork *);
void fldHouseResetYawTransition(fldHouseWork *);
void fldHouseStartYawToZero(fldHouseWork *);
void fldHouseSetConfiguredYaw(fldHouseWork *);
void fldHouseStartYawToConfiguredAngle(fldHouseWork *);
void fldHouseResetTargetRotation(fldHouseWork *);
void housein1(UnkTask *);
s32 fldVisibilityTestThreshold(s32, s32, s32);
s32 fldVisibilityTestActorThreshold(fldHouseWork *, s32);
s32 fldVisibilityIsEncodedId(u32);
void house(UnkTask *);

#endif
