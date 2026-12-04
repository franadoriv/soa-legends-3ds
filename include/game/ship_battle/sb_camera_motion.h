#ifndef GAME_SHIP_BATTLE_SB_CAMERA_MOTION_H
#define GAME_SHIP_BATTLE_SB_CAMERA_MOTION_H

#include "types.h"

/* [V] Twelve-parameter banks, pointer order and the complete 0x1F4 extent
 * checked in 801514C4-80152284 and the protected 801512DC caller.
 * [I] Names and original source declarations remain unknown. */
typedef struct sbCameraMotionVector { f32 x,y,z; } sbCameraMotionVector;
typedef struct sbCameraMotionAngles { s32 x,y,z; } sbCameraMotionAngles;
typedef struct sbCameraMotionParameters { f32 values[12]; } sbCameraMotionParameters;
typedef struct sbCameraMotion {
    s32 rotationMode;
    sbCameraMotionParameters savedParameters,parameters,parameterDeltas,parameterLowerLimits,parameterUpperLimits,deltaLowerLimits,deltaUpperLimits;
    sbCameraMotionAngles *sourceAngles;
    sbCameraMotionVector *sourcePosition,*subjectOffset,*auxiliaryOffset,*opposingPosition;
    s32 historyValid;
    sbCameraMotionAngles previousSourceAngles,previousOpposingAngles;
    u8 unk184[0xC];
    sbCameraMotionVector smoothedEyePosition,smoothedTargetPosition,eyePosition;
    sbCameraMotionAngles viewAngles;
    f32 fieldOfView;
    sbCameraMotionVector targetPosition,previousTargetPosition,previousEyePosition;
    sbCameraMotionAngles previousViewAngles;
} sbCameraMotion;

#ifdef __MWERKS__
typedef char sbCameraMotionSize[sizeof(sbCameraMotion)==0x1F4 ? 1 : -1];
typedef char sbCameraMotionParameterSize[sizeof(sbCameraMotionParameters)==0x30 ? 1 : -1];
typedef char sbCameraMotionVectorSize[sizeof(sbCameraMotionVector)==0xC ? 1 : -1];
typedef char sbCameraMotionAnglesSize[sizeof(sbCameraMotionAngles)==0xC ? 1 : -1];
#endif

#ifdef __MWERKS__
extern __declspec(section ".sdata2") const f64 sbCameraMotionOne;
extern __declspec(section ".sdata2") const f32 lbl_8034A830,lbl_8034A834;
#else
extern const f64 sbCameraMotionOne;
extern const f32 lbl_8034A830,lbl_8034A834;
#endif

void sbUpdateCameraMotion(sbCameraMotion *,s32),sbResetCameraMotionHistory(sbCameraMotion *);
void sbBindCameraMotionInputs(sbCameraMotion *,sbCameraMotionVector *,sbCameraMotionAngles *,sbCameraMotionVector *,sbCameraMotionVector *,sbCameraMotionVector *);
void sbClampCameraMotionParameters(sbCameraMotion *,s32),sbRestoreCameraMotionParameters(sbCameraMotion *),sbSaveCameraMotionParameters(sbCameraMotion *);
/* [V] The missing 8015184C body consumes incoming nonvolatile FPRs on the
 * first-update path; its original assembly remains in the matching build. */
void sbComputeCameraMotionPose(sbCameraMotion *),sbInitCameraMotion(sbCameraMotion *);

#endif
