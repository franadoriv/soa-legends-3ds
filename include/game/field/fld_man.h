#ifndef GAME_FIELD_FLD_MAN_H
#define GAME_FIELD_FLD_MAN_H

#include "game/task.h"

/* [V] Reference .sdata2 at 80349A38 contains the turn speed factor 0.5f. */
extern const f32 lbl_80349A38;

/* [V] Reference speed scale: .sdata2 at 80349A54 has bits 3C23D70A (0.01f). */
extern const f32 lbl_80349A54;

/* [V] Reference .sdata2 at 80349A6C contains BF800000 (-1.0f), checked in the target object. */
extern const f32 lbl_80349A6C;

#define SET_MODE_SPEED(w,motionId) do { \
    if (w) { f32 speed=0.0f; \
        if (fldActorHasParameterCount(w,14)) speed=lbl_80349A54*(w)->record->parameters->movementSpeedHundredths; \
        (w)->movementSpeed=speed; (w)->movementMotionIndex=(motionId); } \
} while (0)

/* [V] Access widths, copied extents and links checked in 800F1DB4-800F8A50.
 * [I] Partial declarations describe observed accesses; original names are open. */
typedef struct fldManVector { f32 x, y, z; } fldManVector;
typedef struct fldManAngles { s32 x, y, z; } fldManAngles;
typedef struct fldManGroundContact {
    u8 unk0[0x24];
    u16 surfaceFlags;
    u8 unk26[0xE];
} fldManGroundContact;
typedef struct fldManColliderView {
    u8 unk0[0x18];
    fldManVector *position;
    u8 unk1C[4];
    fldManAngles *angles;
} fldManColliderView;
typedef struct fldManParameters {
    s32 count;
    u32 groundObjectId;
    u8 unk8[8];
    s32 unk10;
    u8 unk14[0x14];
    u32 behaviorKind, rangeQuarterUnits, movementSpeedHundredths, unk34, motionMode;
} fldManParameters;
typedef struct fldManMotionList {
    u32 count;
    void *entries[1];
} fldManMotionList;
typedef struct fldManRecord {
    u8 unk0[0x10];
    fldManParameters *parameters;
    u8 unk14[8];
    fldManMotionList *motions;
    u8 unk20[0x24];
    fldManVector homePosition;
} fldManRecord;
typedef struct fldManTextureList { void *entries; u32 textureCount; } fldManTextureList;
typedef struct fldManScriptContext { u8 unk0[0x18]; s16 defaultMotionIndex; } fldManScriptContext;
typedef struct fldManWork {
    u32 unk0, unk4;
    u8 unk8[0x14];
    f32 visibilityOffset;
    u8 unk20[0x18];
    fldManVector position;
    fldManAngles angles;
    fldManVector scale, velocity;
    fldManAngles angularStep;
    s16 cameraPriority;
    u8 unk76[0x72];
    void *motion;
    u8 unkEC[4];
    void *previousMotion;
    u8 unkF4[0xC];
    fldManTextureList *textureList;
    fldManVector movementReference;
    fldManAngles targetAngles;
    u8 unk11C[0x48];
    f32 movementSpeed;
    s16 behaviorState;
    u8 unk16A[6];
    u16 motionIndex, movementMotionIndex, unk174, unk176;
    u8 unk178[8];
    s32 idleTimer;
    u8 unk184[8];
    f32 motionFrame, motionSpeed;
    u32 unk194;
    s32 motionWrapped, motionBlendComplete;
    f32 previousMotionFrame, motionBlend, motionBlendStep;
    u8 unk1AC[0xC];
    fldManGroundContact *groundContact;
    fldManColliderView *collider;
    u8 unk1C0[8];
    fldManRecord *record;
    u8 unk1CC[0xC];
    fldManScriptContext *scriptContext;
    u8 unk1DC[0x22];
    s16 randomMotionTimer, homeMotionTimer;
    u8 unk202[0x16];
    s32 desiredYaw;
    u8 defaultMotionIndex, routeIndexOrResumeState;
    u8 unk21E[0x36];
    f32 savedTurnMotionSpeed, unk258;
} fldManWork;

#ifdef __MWERKS__
typedef char fldManWorkSize[sizeof(fldManWork)==0x25C ? 1 : -1];
typedef char fldManGroundContactSize[sizeof(fldManGroundContact)==0x34 ? 1 : -1];
#endif

void fldManStartTurnToYaw(fldManWork *, s16, s32, f32 *);
s32 fldManCanMoveToOffset(fldManWork *, fldManAngles *, fldManVector *);
void fldManGetPatrolCorner(fldManWork *, u8, fldManVector *);
void fldManUpdateCornerPatrol(fldManWork *);
u8 fldManChooseLineDirection(fldManWork *, u8);
void fldManUpdateLinePatrol(fldManWork *);
u8 fldManPickClearDirectionInRange(fldManWork *, u8, u8);
u8 fldManPickNearbyClearDirection(fldManWork *, u8);
u16 fldManChooseReturnHomeState(fldManWork *, s32);
u16 fldManChooseRadiusRecoveryState(fldManWork *, s32);
u16 fldManChooseWanderState(fldManWork *, s32);
void fldManUpdateWander(fldManWork *);
void fldManResumeWander(fldManWork *);
void fldManUpdateIdleMotions(fldManWork *);
u8 fldManResumeBehavior(fldManWork *);
s32 fldManOnScriptRelease(UnkTask *);
u8 fldManInitBehavior(fldManWork *);
void fldManUpdateBehavior(UnkTask *);
void man(UnkTask *);

#endif
