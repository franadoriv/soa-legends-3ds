#include "game/ship_battle/sb_camera_motion_pose.h"

typedef sbCameraMotion State;
typedef sbVector Vec;
typedef sbAngles Angles;

extern s32 njPushMatrixEx(void),njPopMatrixEx(void);
extern void fn_80286EE8(void),fn_8028B498(void);
extern void njUnitMatrix(void *);
extern void njRotateZXY(void *,s32,s32,s32),njTranslate(void *,f32,f32,f32);
extern void njCalcPoint(void *,Vec *,Vec *);

const sbCameraRotationInitializer sbCameraZeroRotation={{0,0,0},0};

#define CURRENT(state,index) ((state)->parameters.values[index])
#define WRAP(out,value) do { (out)=(value)&0xFFFF; if((out)>=32768) (out)=-(65536-(out)); } while(0)

#pragma dont_inline on

#define ANGLE_OFFSETS(deltaX,deltaY) do { \
    CURRENT(state,6)-=360.0f*(f32)((sbCameraMotionOne-(f64)angleHistoryWeight)*(deltaX))/65536.0f; \
    CURRENT(state,7)-=360.0f*(f32)((sbCameraMotionOne-(f64)angleHistoryWeight)*(deltaY))/65536.0f; \
} while(0)

/* ORIGINAL_BUG: sbComputeCameraMotionPose - state->historyValid == 0 skips assigning sourcePitchDelta/sourceYawDelta and opposingPitchDelta/opposingYawDelta (f25-f28), which modes 0/1 then read. */
/* NON_MATCHING: sbComputeCameraMotionPose - two forms tried; angular-delta integer registers, eye-component FPR reuse and some floating operand orders still differ. */
void sbComputeCameraMotionPose(State *state)
{
    Vec worldTargetOffset,localTargetOffset;
    Angles viewAngles,opposingAngles;
    Vec opposingDirection;
    Angles orbitAngles;
    Vec localEyeOffset,unfilteredEyePosition,viewDirection;
    f32 lookAtX,lookAtY,lookAtZ,eyeX,eyeY,eyeZ;
    /* [V] The first update skips all four angular-difference assignments. */
    f32 sourcePitchDelta,sourceYawDelta,opposingPitchDelta,opposingYawDelta;
    f32 targetHistoryWeight=CURRENT(state,4)/lbl_8034A830;
    f32 angleHistoryWeight=CURRENT(state,5)/lbl_8034A830;
    f32 eyeHistoryWeight=CURRENT(state,9)/lbl_8034A830;
    f32 opposingBlendWeight=CURRENT(state,3)/lbl_8034A830;
    s32 sourceRoll,sourceYaw,sourcePitch,opposingRoll,opposingYaw,opposingPitch,pitchDelta,yawDelta;

    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    lookAtX=state->sourcePosition->x; lookAtY=state->sourcePosition->y; lookAtZ=state->sourcePosition->z;
    localTargetOffset.x=CURRENT(state,1); localTargetOffset.y=CURRENT(state,2); localTargetOffset.z=CURRENT(state,0);
    if(state->auxiliaryOffset!=0) {
        localTargetOffset.x+=state->auxiliaryOffset->x; localTargetOffset.y+=state->auxiliaryOffset->y; localTargetOffset.z+=state->auxiliaryOffset->z;
    }
    if(state->subjectOffset!=0) {
        localTargetOffset.x+=state->subjectOffset->x; localTargetOffset.y+=state->subjectOffset->y; localTargetOffset.z+=state->subjectOffset->z;
    }
    njUnitMatrix(0);
    njRotateZXY(0,state->sourceAngles->x,state->sourceAngles->y,state->sourceAngles->z);
    njCalcPoint(0,&localTargetOffset,&worldTargetOffset);
    lookAtX+=worldTargetOffset.x; lookAtY+=worldTargetOffset.y; lookAtZ+=worldTargetOffset.z;
    if(state->opposingPosition!=0 && opposingBlendWeight!=lbl_8034A834) {
        lookAtX+=opposingBlendWeight*(state->opposingPosition->x-lookAtX);
        lookAtY+=opposingBlendWeight*(state->opposingPosition->y-lookAtY);
        lookAtZ+=opposingBlendWeight*(state->opposingPosition->z-lookAtZ);
    }
    if(state->historyValid!=0 && targetHistoryWeight!=0.0) {
        if(targetHistoryWeight==sbCameraMotionOne) {
            lookAtX=state->smoothedTargetPosition.x; lookAtY=state->smoothedTargetPosition.y; lookAtZ=state->smoothedTargetPosition.z;
        } else {
            lookAtX=(f32)((sbCameraMotionOne-(f64)targetHistoryWeight)*(lookAtX-state->smoothedTargetPosition.x)+state->smoothedTargetPosition.x);
            lookAtY=(f32)((sbCameraMotionOne-(f64)targetHistoryWeight)*(lookAtY-state->smoothedTargetPosition.y)+state->smoothedTargetPosition.y);
            lookAtZ=(f32)((sbCameraMotionOne-(f64)targetHistoryWeight)*(lookAtZ-state->smoothedTargetPosition.z)+state->smoothedTargetPosition.z);
        }
    }
    state->smoothedTargetPosition.x=lookAtX; state->smoothedTargetPosition.y=lookAtY; state->smoothedTargetPosition.z=lookAtZ;
    WRAP(sourcePitch,state->sourceAngles->x); WRAP(sourceYaw,state->sourceAngles->y); WRAP(sourceRoll,state->sourceAngles->z);
    if(state->historyValid!=0) {
        pitchDelta=(s32)((u32)sourcePitch-(u32)state->previousSourceAngles.x); yawDelta=(s32)((u32)sourceYaw-(u32)state->previousSourceAngles.y);
        WRAP(pitchDelta,pitchDelta); WRAP(yawDelta,yawDelta);
        sourcePitchDelta=(f32)pitchDelta; sourceYawDelta=(f32)yawDelta;
    }
    state->previousSourceAngles.x=sourcePitch; state->previousSourceAngles.y=sourceYaw; state->previousSourceAngles.z=sourceRoll;
    opposingDirection.x=state->opposingPosition->x; opposingDirection.y=state->opposingPosition->y; opposingDirection.z=state->opposingPosition->z;
    opposingDirection.x-=state->sourcePosition->x; opposingDirection.y-=state->sourcePosition->y; opposingDirection.z-=state->sourcePosition->z;
    sbVectorToFacingAngles(&opposingAngles,&opposingDirection);
    WRAP(opposingPitch,opposingAngles.x); WRAP(opposingYaw,opposingAngles.y); WRAP(opposingRoll,opposingAngles.z);
    if(state->historyValid!=0) {
        pitchDelta=(s32)((u32)opposingPitch-(u32)state->previousOpposingAngles.x); yawDelta=(s32)((u32)opposingYaw-(u32)state->previousOpposingAngles.y);
        WRAP(pitchDelta,pitchDelta); opposingPitchDelta=(f32)pitchDelta;
        WRAP(yawDelta,yawDelta); opposingYawDelta=(f32)yawDelta;
    }
    state->previousOpposingAngles.x=opposingPitch; state->previousOpposingAngles.y=opposingYaw; state->previousOpposingAngles.z=opposingRoll;
    if(lbl_8034A834!=eyeHistoryWeight) angleHistoryWeight=(f32)((f64)angleHistoryWeight*(sbCameraMotionOne-(f64)(eyeHistoryWeight/lbl_8034A830)));
    orbitAngles=sbCameraZeroRotation.angles;
    switch(state->rotationMode) {
    case 0:
        orbitAngles.x=sourcePitch; orbitAngles.y=sourceYaw; orbitAngles.z=sourceRoll;
        ANGLE_OFFSETS(sourcePitchDelta,sourceYawDelta);
        orbitAngles.x=(s32)((u32)sourcePitch+(u32)(s32)(65536.0f*CURRENT(state,6)/360.0f));
        orbitAngles.y=(s32)((u32)sourceYaw+(u32)(s32)(65536.0f*CURRENT(state,7)/360.0f));
        break;
    case 1:
        orbitAngles.x=opposingPitch; orbitAngles.y=opposingYaw; orbitAngles.z=opposingRoll;
        ANGLE_OFFSETS(opposingPitchDelta,opposingYawDelta);
        orbitAngles.x=(s32)((u32)opposingPitch+(u32)(s32)(65536.0f*CURRENT(state,6)/360.0f));
        orbitAngles.y=(s32)((u32)opposingYaw+(u32)(s32)(65536.0f*CURRENT(state,7)/360.0f));
        break;
    }
    njUnitMatrix(0); njTranslate(0,lookAtX,lookAtY,lookAtZ); njRotateZXY(0,orbitAngles.x,orbitAngles.y,0);
    if(eyeHistoryWeight<sbCameraMotionOne) {
        localEyeOffset.x=lbl_8034A834; localEyeOffset.y=lbl_8034A834; localEyeOffset.z=CURRENT(state,8);
        njCalcPoint(0,&localEyeOffset,&unfilteredEyePosition);
        if(state->historyValid!=0 && eyeHistoryWeight!=0.0) {
            eyeX=(f32)((sbCameraMotionOne-(f64)eyeHistoryWeight)*(unfilteredEyePosition.x-state->smoothedEyePosition.x)+state->smoothedEyePosition.x);
            eyeY=(f32)((sbCameraMotionOne-(f64)eyeHistoryWeight)*(unfilteredEyePosition.y-state->smoothedEyePosition.y)+state->smoothedEyePosition.y);
            eyeZ=(f32)((sbCameraMotionOne-(f64)eyeHistoryWeight)*(unfilteredEyePosition.z-state->smoothedEyePosition.z)+state->smoothedEyePosition.z);
        } else {
            eyeX=unfilteredEyePosition.x; eyeY=unfilteredEyePosition.y; eyeZ=unfilteredEyePosition.z;
        }
        state->smoothedEyePosition.x=eyeX; state->smoothedEyePosition.y=eyeY; state->smoothedEyePosition.z=eyeZ;
    } else {
        eyeX=state->smoothedEyePosition.x; eyeY=state->smoothedEyePosition.y; eyeZ=state->smoothedEyePosition.z;
    }
    eyeY+=CURRENT(state,10);
    viewDirection.x=lookAtX-eyeX; viewDirection.y=lookAtY-eyeY; viewDirection.z=lookAtZ-eyeZ;
    sbVectorToFacingAngles(&viewAngles,&viewDirection);
    state->previousTargetPosition.x=state->targetPosition.x; state->previousTargetPosition.y=state->targetPosition.y; state->previousTargetPosition.z=state->targetPosition.z;
    state->targetPosition.x=lookAtX; state->targetPosition.y=lookAtY; state->targetPosition.z=lookAtZ;
    state->previousEyePosition.x=state->eyePosition.x; state->previousEyePosition.y=state->eyePosition.y; state->previousEyePosition.z=state->eyePosition.z;
    state->eyePosition.x=eyeX; state->eyePosition.y=eyeY; state->eyePosition.z=eyeZ;
    state->previousViewAngles.x=state->viewAngles.x; state->previousViewAngles.y=state->viewAngles.y; state->previousViewAngles.z=state->viewAngles.z;
    state->viewAngles.x=viewAngles.x; state->viewAngles.y=viewAngles.y; state->viewAngles.z=viewAngles.z;
    state->fieldOfView=CURRENT(state,11); state->historyValid=1;
    njPopMatrixEx();
}
