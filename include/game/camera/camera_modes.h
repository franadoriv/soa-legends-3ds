#ifndef GAME_CAMERA_CAMERA_MODES_H
#define GAME_CAMERA_CAMERA_MODES_H

#include "types.h"
#include "game/math/math3d.h"

/* [V] Object whose halfword at 0x14 the setup handlers mark with 0x8000.
 * [I] Only that field is known. */
typedef struct cameraModeColliderView {
    u8 unk0[0x14];
    s16 flags;
} cameraModeColliderView;

/* [V] Record evaluated by motionSampleTranslationRotationAtFrame; frameCount is the unsigned frame count.
 * [I] The rest of the record is unknown. */
typedef struct cameraModeMotionView {
    u8 unk0[4];
    u32 frameCount;
} cameraModeMotionView;

/* [V] Counted pointer table reached from the object returned by mldFindEntryByIdCachedAlt. */
typedef struct cameraModeMotionTable {
    s32 count;
    cameraModeMotionView *motions[1];
} cameraModeMotionTable;

/* [V] Fields of the object returned by mldFindEntryByIdCachedAlt that this unit reads. */
typedef struct cameraModeObjectView {
    u8 unk0[0x1C];
    cameraModeMotionTable *motionTable;
    u8 unk20[0x24];
    vec3f position;
    u8 unk50[4];
    f32 yawDegrees;
} cameraModeObjectView;

/* [V] Camera state view used by the handler tables at 802E0004 (update) and 802E0044 (setup):
 * every field below is read or written in GEAE8P with the given width and signedness.
 * [I] Original names and the unlisted bytes are unknown; descriptive field names are inferred. */
typedef struct cameraModeState {
    u8 unk0[2];
    s16 flags;                 /* 0x002 flags */
    s16 transition;                 /* 0x004 */
    u8 unk6[6];
    vec3f targetPosition;      /* 0x00C */
    u8 unk18[0xC];
    vec3f lookAt;     /* 0x024 */
    vec3f targetOffset;     /* 0x030 */
    u8 unk3C[4];
    vecAngles3 angles;  /* 0x040 */
    vec3f position;     /* 0x04C */
    vec3f displacement;     /* 0x058 */
    vec3f desiredPosition;     /* 0x064 */
    vecAngles3 desiredAngles;  /* 0x070 */
    vec3f motionPosition;     /* 0x07C */
    s32 motionPitch;                /* 0x088 */
    s32 motionYaw;                /* 0x08C */
    u8 unk90[4];
    vec3f backward;     /* 0x094 */
    vec3f up;     /* 0x0A0 */
    vec3f smoothedPosition;     /* 0x0AC */
    f32 innerFollowRadius;                /* 0x0B8 */
    f32 outerFollowRadius;                /* 0x0BC */
    u8 unkC0[0xC];
    f32 distanceOrFramingScale;                /* 0x0CC */
    f32 distanceLimitOrSearchDepth;                /* 0x0D0 */
    f32 orbitDistance;                /* 0x0D4 */
    s32 yawOffset;                /* 0x0D8 */
    u8 unkDC[0xA];
    s16 searchStepLimit;                /* 0x0E6 */
    s32 trackedActorId;                /* 0x0E8 */
    s32 cachedActorTask;                /* 0x0EC */
    vec3f orbitCenter;     /* 0x0F0 */
    u8 unkFC[0xC];
    cameraModeColliderView *collider;    /* 0x108 */
    s32 turnInput;               /* 0x10C */
    cameraModeMotionView *positionMotion;    /* 0x110 */
    f32 positionMotionFrame;               /* 0x114 */
    f32 positionMotionSpeed;               /* 0x118 */
    cameraModeMotionView *targetMotion;    /* 0x11C */
    f32 targetMotionFrame;               /* 0x120 */
    f32 targetMotionSpeed;               /* 0x124 */
    s32 positionTestCollider;               /* 0x128 */
    u8 unk12C[0x2C];
    f32 fieldOfViewDegrees;               /* 0x158 */
} cameraModeState;

/* [V] Setup parameters passed as the second argument of the setup handlers.
 * [I] Descriptive field names are inferred; several setup slots have mode-dependent meanings. */
typedef struct cameraModeSetupParameters {
    u8 unk0[2];
    s16 fields;                 /* 0x02 flags */
    u8 unk4[0x48];
    f32 innerFollowRadius;                /* 0x4C */
    f32 outerFollowRadius;                /* 0x50 */
    f32 distanceOrFramingScale;                /* 0x54 */
    u16 yawOffset;                /* 0x58 */
    u8 unk5A[2];
    f32 distanceLimitOrSearchDepth;                /* 0x5C */
    u16 objectIdOrActorId;                /* 0x60 */
    s16 motionIndexOrSearchSteps;                /* 0x62 */
    f32 motionSpeedOrTargetHeight;                /* 0x64 */
    u16 targetMotionObjectId;                /* 0x68 */
    s16 targetMotionIndex;                /* 0x6A */
    f32 targetMotionSpeed;                /* 0x6C */
} cameraModeSetupParameters;

void cameraInitPlayerOrbitMode(cameraModeState *, cameraModeSetupParameters *);
void cameraUpdateFrameTwoTargets(cameraModeState *);
void cameraInitTwoTargetFramingMode(cameraModeState *, cameraModeSetupParameters *);
void cameraUpdatePlayerBasisFollowMode(cameraModeState *);
void cameraInitPlayerBasisFollowMode(cameraModeState *, cameraModeSetupParameters *);
void cameraUpdateCollisionYawFollowMode(cameraModeState *);
void cameraInitCollisionYawFollowMode(cameraModeState *, cameraModeSetupParameters *);
void cameraUpdateObjectMotionMode(cameraModeState *);
void cameraInitObjectMotionMode(cameraModeState *, cameraModeSetupParameters *);
void cameraUpdateFixedPivotOrbitMode(cameraModeState *);
void cameraInitFixedPivotOrbitMode(cameraModeState *, cameraModeSetupParameters *);
void cameraUpdateFixedEyePlayerLookAtMode(cameraModeState *);
void cameraInitFixedEyePlayerLookAtMode(cameraModeState *, cameraModeSetupParameters *);
void cameraFindClearFollowPosition(vec3f *, cameraModeState *);
void cameraUpdateCollisionSearchFollowMode(cameraModeState *);
void cameraInitCollisionSearchFollowMode(cameraModeState *, cameraModeSetupParameters *);
void cameraUpdateOffsetFollowMode(cameraModeState *);
void cameraInitOffsetFollowMode(cameraModeState *, cameraModeSetupParameters *);
void cameraUpdateTrackedActorLookAtMode(cameraModeState *);
void cameraInitTrackedActorLookAtMode(cameraModeState *, cameraModeSetupParameters *);

#endif
