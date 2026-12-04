#ifndef GAME_SCRIPT_SCPT_ACTOR_MOVEMENT_H
#define GAME_SCRIPT_SCPT_ACTOR_MOVEMENT_H

#include "game/task.h"
#include "game/math/motion_math.h"

/* [V] Typed views checked against all accesses in 8015F6C0-80165C84.
 * [I] Original declarations and unnamed field meanings are unknown. */
typedef vecMathVector3 scptMoveVector;
typedef vecMathAngles3 scptMoveAngles;
typedef vecMathMatrix4 scptMoveMatrix;
typedef struct scptMoveActor scptMoveActor;
typedef struct scptMoveMotion { void *unk0; u32 frameCount; u16 unk8,unkA; } scptMoveMotion;
typedef struct scptMoveGroundContact {
    u8 unk0[0x28]; u16 slotId,objectId; s16 slotIndex,objectIndex; u16 options; u8 unk32[2];
} scptMoveGroundContact;
typedef struct scptMoveFloorProbe { scptMoveVector position; f32 height; s16 valid; u16 surfaceFlags,slotId,objectId; } scptMoveFloorProbe;
typedef struct scptMoveFloorCeilingSample {
    scptMoveVector position; f32 ceilingHeight,floorHeight; s16 ceilingValid,floorValid; u16 ceilingFlags,floorFlags,ceilingSlotId,ceilingObjectId,floorSlotId,floorObjectId;
} scptMoveFloorCeilingSample;
typedef struct scptMoveCollider {
    u8 unk0[0x18]; scptMoveVector *position; u8 unk1C[4]; scptMoveAngles *rotation;
} scptMoveCollider;
typedef struct scptMoveContext {
    u32 unk0; UnkTask *task; scptMoveActor *actor; u8 unkC[0xE];
    s16 pathFrameOrPoint; u16 pathSegment; u8 unk1E[2]; f32 savedMotionSpeed; u8 unk24[0x6C];
    scptMoveMotion *defaultMotion; u8 unk94[0xE4];
    s32 attachmentState; u32 attachmentTarget,attachmentNodeFlags; scptMoveVector attachmentPosition; scptMoveAngles attachmentRotation;
    u8 unk19C[0x184];
} scptMoveContext;
struct scptMoveActor {
    u8 unk0[0x38]; scptMoveVector position; scptMoveAngles rotation;
    scptMoveVector scale; u8 unk5C[0xC]; scptMoveAngles rotationStep;
    u8 unk74[0x40]; scptMoveVector attachmentPosition; scptMoveAngles attachmentRotation; u8 unkCC[0x1C];
    scptMoveMotion *motion,*secondaryMotion,*previousMotion,*previousSecondaryMotion; u8 unkF8[0xC];
    scptMoveVector targetPosition; scptMoveAngles targetRotation; scptMoveVector targetScale;
    u8 unk128[0x40]; s16 commandPhase; u8 unk16A[2]; s16 attachmentMode; u8 unk16E[2]; u16 commandMotionId,defaultMotionId;
    u8 unk174[0x18]; f32 motionFrame,motionSpeed; u32 unk194; s32 motionWrapped,motionBlendComplete;
    f32 previousMotionFrame,motionBlend,motionBlendStep; u8 unk1AC[0xC];
    scptMoveGroundContact *groundContact; scptMoveCollider *collider;
    u8 unk1C0[0x18]; scptMoveContext *scriptContext; u8 unk1DC[0x30];
    scptMoveAngles savedRotation; u8 unk218[0x34]; scptMoveVector previousPathPosition;
    f32 blendElapsedFrames; u8 unk25C[0x14];
};
typedef struct scptMoveWaypoint {
    scptMoveVector position,rotationDegrees; f32 speedOrDuration; s32 motionId,secondaryMotionOrEasing; f32 motionRateDivisor; u32 groundSelector,motionFlags;
} scptMoveWaypoint;
typedef struct scptMoveJump { scptMoveWaypoint start,middle,end; } scptMoveJump;
typedef struct scptMoveCurve {
    u32 pointCount,unk4; s32 *segmentFrames; scptMoveVector **points,**handles; u32 unk14,unk18;
} scptMoveCurve;
typedef union scptMoveOperand {
    s32 s; u32 u; f32 f; scptMoveWaypoint *points; scptMoveCurve *curve; scptMoveJump *jump;
} scptMoveOperand;
typedef struct scptMoveCommand {
    u8 unk0[0x14]; s32 unk14; u16 targetId,unk1A;
    scptMoveOperand param0,param1,param2,param3,param4,param5,param6,param7;
} scptMoveCommand;

#ifdef __MWERKS__
typedef char scptMoveActorSize[sizeof(scptMoveActor)==0x270?1:-1];
typedef char scptMoveContextSize[sizeof(scptMoveContext)==0x320?1:-1];
typedef char scptMoveWaypointSize[sizeof(scptMoveWaypoint)==0x30?1:-1];
typedef char scptMoveJumpSize[sizeof(scptMoveJump)==0x90?1:-1];
typedef char scptMoveCurveSize[sizeof(scptMoveCurve)==0x1C?1:-1];
typedef char scptMoveCommandSize[sizeof(scptMoveCommand)==0x3C?1:-1];
typedef char scptMoveGroundContactSize[sizeof(scptMoveGroundContact)==0x34?1:-1];
typedef char scptMoveFloorProbeSize[sizeof(scptMoveFloorProbe)==0x18?1:-1];
typedef char scptMoveFloorCeilingSampleSize[sizeof(scptMoveFloorCeilingSample)==0x24?1:-1];
#endif

void actorAttachToTargetNode(scptMoveActor *,u32,u32,scptMoveVector *,scptMoveAngles *);
s32 actorIsAttachmentActive(scptMoveActor *);
void actorMatrixToAnglesXYZ(scptMoveAngles *,scptMoveAngles *);
s32 snapPositionToGround(scptMoveVector *);
void actorSetSecondaryMotionById(s32,scptMoveActor *);
s32 actorRestartMotionWithBlend(scptMoveMotion *,scptMoveActor *,f32,f32);
s32 actorRestartMotionByIdWithBlend(s32,scptMoveActor *,f32,f32),actorRestartMotionById(s32,scptMoveActor *,f32),motionSetById(s32,scptMoveActor *,f32);
void actorCopyTransformState(scptMoveActor *,scptMoveActor *),actorDetachFromTargetNode(scptMoveActor *);
void scptPrepareActorWaypointTurn(scptMoveActor *,scptMoveCommand *);
s32 curveSampleEasedAtFrame(scptMoveCurve *,scptMoveVector *,s32,f32);
void scptResolveWaypointGroundHeights(s32,scptMoveWaypoint *,scptMoveActor *);
scptMoveCurve *curveCreateFromTimedPoints(s32,scptMoveWaypoint *,scptMoveVector *);
s32 scptCmdSetControlledActorPose(scptMoveActor *,scptMoveCommand *);
s32 scptCmdMoveActorEasedCurveWithRotation(scptMoveActor *,scptMoveCommand *),scptCmdPlayActorMotionWithEasing(scptMoveActor *,scptMoveCommand *),scptCmdMoveActorWithRotation(scptMoveActor *,scptMoveCommand *),scptCmdPlayActorMotionWithBlend(scptMoveActor *,scptMoveCommand *),scptCmdDetachActorFromTarget(scptMoveActor *,scptMoveCommand *),scptCmdAttachActorToTarget(scptMoveActor *,scptMoveCommand *),scptCmdJumpActor(scptMoveActor *,scptMoveCommand *),scptCmdMoveActorTimedCurveFacing3D(scptMoveActor *,scptMoveCommand *),scptCmdMoveActorSpeedCurveFacing3D(scptMoveActor *,scptMoveCommand *),scptCmdMoveActorTimedCurveFacingYaw(scptMoveActor *,scptMoveCommand *),scptCmdTurnActorTowardPoint(scptMoveActor *,scptMoveCommand *),scptCmdTurnActorToAngles(scptMoveActor *,scptMoveCommand *),scptCmdPlayActorColliderMotion(scptMoveActor *,scptMoveCommand *),scptCmdPlayActorMotion(scptMoveActor *,scptMoveCommand *),scptCmdSetActorDefaultMotionById(scptMoveActor *,scptMoveCommand *),scptCmdMoveActorWaypoints(scptMoveActor *,scptMoveCommand *),scptCmdMoveActorSpeedCurveFacingYaw(scptMoveActor *,scptMoveCommand *);

#endif
