#ifndef GAME_SCRIPT_SCPT_ACTOR_HELPERS_H
#define GAME_SCRIPT_SCPT_ACTOR_HELPERS_H

#include "game/math/motion_math.h"

/* [V] Access widths, 0x30 waypoints, 0x1C curve allocation and 0x24 pose
 * copies checked in 80165C84-801677D0. [I] Original declarations unknown. */
typedef vecMathVector3 scptPathVector;
typedef union scptPathAngles { s32 v[3]; vecMathAngles3 named; } scptPathAngles;
typedef struct scptPathPose {
    scptPathVector position; scptPathAngles rotation; scptPathVector scale;
} scptPathPose;
typedef struct scptPathCurve {
    u32 pointCount,unk4; s32 *segmentFrames; scptPathVector **points,**controlPoints; u32 unk14,unk18;
} scptPathCurve;
typedef struct scptPathWaypoint {
    scptPathVector position; u8 unkC[0xC]; f32 speed;
    u8 unk1C[0xC]; u32 groundSelector,motionFlags;
} scptPathWaypoint;
typedef struct scptWaypointPathCommand { u8 unk0[0x1C]; u32 waypointCount; scptPathWaypoint *waypoints; } scptWaypointPathCommand;
typedef struct scptPathGroundContact { u8 unk0[0x34]; } scptPathGroundContact;
typedef struct scptPathCollider {
    u8 unk0[0x18]; scptPathVector *position; u32 unk1C; scptPathAngles *rotation;
} scptPathCollider;
typedef struct scptPathModelPart { u8 unk0[0x14]; scptPathAngles rotation; } scptPathModelPart;
typedef struct scptPathTaggedPart { u8 unk0[0x2C]; scptPathModelPart *part; } scptPathTaggedPart;
typedef struct scptPathActor scptPathActor;
typedef struct scptPathContext {
    u8 unk0[8]; scptPathActor *actor; u8 unkC[0xE]; s16 waypointIndex;
    u32 unk1C; f32 savedMotionSpeed; u8 unk24[0x30]; s32 partTurnProgress[3],partRotationOffsets[3];
    u8 unk6C[0x18]; scptPathTaggedPart *taggedPart;
} scptPathContext;
typedef struct scptPathTextureEntry { const char *name; u32 attributes,textureReference; } scptPathTextureEntry;
typedef struct scptPathTextureList { scptPathTextureEntry *entries; u32 count; } scptPathTextureList;
typedef struct scptPathModelTextureList { void *entries; u32 count; u16 unk8,unkA; } scptPathModelTextureList;
typedef struct scptPathModelResource { u32 modelChunk,sizeOrIndex; scptPathModelTextureList textureList; } scptPathModelResource;
typedef struct scptPathModelResourceList { s32 count; scptPathModelResource *entries[1]; } scptPathModelResourceList;
typedef struct scptPathResource {
    u8 unk0[0x14]; scptPathModelResourceList *models; u8 unk18[8]; scptPathTextureList *textures;
} scptPathResource;
struct scptPathActor {
    u8 unk0[0x38]; scptPathPose pose; scptPathVector velocity;
    scptPathAngles rotationStep; u8 unk74[0x40]; scptPathVector attachmentPosition;
    scptPathAngles attachmentRotation; u8 unkCC[0x18]; void *model,*motion;
    u8 unkEC[0x14]; scptPathTextureList *textures; scptPathVector targetPosition;
    scptPathAngles targetRotation; u8 unk11C[0x48]; f32 movementSpeed;
    u8 unk168[4]; s16 useOffsetTransform,billboardMode; u16 motionIndex,defaultMotionIndex; u8 unk174[0x18];
    f32 motionFrame,motionSpeed; u32 unk194; s32 motionWrapped; u8 unk19C[0x1C];
    scptPathGroundContact *ground; scptPathCollider *collider; u8 unk1C0[8];
    scptPathResource *resource; u32 unk1CC; scptPathActor *next;
    u32 unk1D4; scptPathContext *scriptContext;
};
typedef struct scptPathModelNode scptPathModelNode;
typedef struct scptPathChunkModel { u32 vertexChunks; void *polygonChunks; } scptPathChunkModel;
struct scptPathModelNode { u32 unk0; scptPathChunkModel *chunkModel; u8 unk8[0x24]; scptPathModelNode *child,*sibling; };

#ifdef __MWERKS__
typedef char scptPathCurveSize[sizeof(scptPathCurve)==0x1C?1:-1];
typedef char scptPathWaypointSize[sizeof(scptPathWaypoint)==0x30?1:-1];
typedef char scptPathPoseSize[sizeof(scptPathPose)==0x24?1:-1];
typedef char scptPathActorSize[sizeof(scptPathActor)==0x1DC?1:-1];
typedef char scptPathContextSize[sizeof(scptPathContext)==0x88?1:-1];
#endif

void curveFree(scptPathCurve *);
s32 curveSampleAtFrame(scptPathCurve *,s32,scptPathVector *);
scptPathCurve *curveCreateFromSpeedWaypoints(s32,scptPathWaypoint *,scptPathVector *);
s32 scptStepActorWaypointMove(scptPathActor *,scptWaypointPathCommand *),scptStepActorWaypointTurn(scptPathActor *,scptWaypointPathCommand *);
s32 scptHasCurrentWaypoint(scptPathActor *,scptWaypointPathCommand *),scptStepActorTowardWaypoint(scptPathActor *,scptWaypointPathCommand *);
void pathSetWaypointTargetVelocity(scptPathActor *,scptWaypointPathCommand *),vecCalcAnglesToPoint(scptPathVector *,scptPathVector *,scptPathAngles *);
s32 scptRestoreActorPartRotationAxis(scptPathActor *,s32),scptStepActorPartTurnAxis(scptPathActor *,s32);
void scptBeginActorPartTurnAxis(scptPathActor *,s32,s32);
s32 scptBeginClampedActorPartTurn(scptPathActor *,scptPathAngles *),calcAngleTurnSteps(scptPathAngles *,scptPathAngles *);
void scptComputeActorTurnSteps(scptPathActor *,s32);
s32 scptStepActorTurn(scptPathActor *,f32);
void scptBeginActorTurn(scptPathActor *,scptPathAngles *,s32,f32 *),actorSyncColliderTransform(scptPathActor *);
scptPathModelNode *mldFindNodeBySpecularColor(scptPathModelNode *,u32);
void scptResetActorPartPitchYaw(scptPathActor *);
s32 actorSetGroundObjectById(scptPathActor *,s32);
scptPathTextureEntry *actorFindResourceTextureByIndex(scptPathActor *,u32),*actorFindTextureByNamePrefix(scptPathActor *,scptPathTextureEntry *);
scptPathModelTextureList *mldFindModelTextureListByIndex(scptPathActor *,s32);
u32 mldFindModelChunkByIndex(scptPathActor *,s32);
void actorRecordModelWithMotionOffset(scptPathActor *);

#endif
