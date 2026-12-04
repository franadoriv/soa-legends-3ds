#ifndef GAME_FIELD_FLD_PLAYER_H
#define GAME_FIELD_FLD_PLAYER_H

#include "game/task.h"

/* [V] Observed accesses and copy/allocation extents checked throughout
 * 8011605C-8011A2A8. [I] Original type and member names remain unknown. */
typedef struct fldPlayerVector { f32 x,y,z; } fldPlayerVector;
typedef struct fldPlayerAngles { s32 x,y,z; } fldPlayerAngles;
typedef struct fldPlayerPose {
    fldPlayerVector position; fldPlayerAngles angles; fldPlayerVector scale;
} fldPlayerPose;
typedef struct fldPlayerGroundContact {
    fldPlayerVector unk0,unkC; fldPlayerVector *unk18,*unk1C;
    fldPlayerAngles *unk20; u16 surfaceFlags,reserved26,slotId,objectId;
    s16 slotIndex,objectIndex; u16 options,polygonIndex;
} fldPlayerGroundContact;
typedef struct fldPlayerCollider {
    u32 unk0,unk4,actorId,unkC; u16 mask,kind; s16 flags,unk16;
    fldPlayerVector *position,*scale; fldPlayerAngles *angles;
    fldPlayerVector *translationOffset; fldPlayerAngles *rotationOffset; u8 unk2C[0x34];
} fldPlayerCollider;
typedef struct fldPlayerInteractionContacts { fldPlayerCollider *contactHit,*lastContactHit,*actionHit,*lastActionHit,*traversalHit,*unk14; } fldPlayerInteractionContacts;
typedef struct fldPlayerParameters { s32 count; u32 values[1]; } fldPlayerParameters;
typedef struct fldPlayerModelEntry { void *model; u32 unk4; u8 textureList[1]; } fldPlayerModelEntry;
typedef struct fldPlayerModelTable { s32 count; fldPlayerModelEntry *entries[1]; } fldPlayerModelTable;
typedef struct fldPlayerMotionTracks { void *translationKeys,*rotationKeys; } fldPlayerMotionTracks;
typedef struct fldPlayerMotion { fldPlayerMotionTracks *tracks; u32 frameCount; } fldPlayerMotion;
typedef struct fldPlayerMotionTable { s32 count; fldPlayerMotion *entries[1]; } fldPlayerMotionTable;
typedef struct fldPlayerResource {
    u32 unk0,actorId; u8 unk8[8]; fldPlayerParameters *parameters;
    fldPlayerModelTable *models; u32 unk18; fldPlayerMotionTable *motions;
} fldPlayerResource;
typedef struct fldActorCameraParameters {
    u16 priority,mode; f32 positionStep; u32 angleStep; f32 distance; s32 pitch;
    u32 yaw,angleRoll,targetOffsetX; f32 targetOffsetY; u32 targetOffsetZ,roll; f32 fov;
    s32 unk30,unk34; u32 unk38,transition;
} fldActorCameraParameters;
typedef struct fldPlayerScriptContext { u8 unk0[0x178]; s32 attachmentState; } fldPlayerScriptContext;
typedef struct fldPlayerWork {
    u32 unk0,unk4; u8 unk8[0x14]; f32 visibilityOffset; u8 unk20[0x18];
    fldPlayerPose pose; fldPlayerVector movement; u8 unk68[0xC];
    fldActorCameraParameters cameraParameters;
    fldPlayerVector translationOffset; fldPlayerAngles rotationOffset; fldPlayerVector unkCC,unkD8;
    void *model; fldPlayerMotion *motion; u32 unkEC; fldPlayerMotion *previousMotion;
    u8 unkF4[0xC]; void *textureList; fldPlayerPose previousPose;
    u8 unk128[0x3C]; f32 movementSpeed; u16 unk168,unk16A; s16 attachmentMode,billboardMode;
    u16 state,statePhase,unk174,modelId,unk178,actorId; u8 unk17C[0xC]; u32 unk188;
    f32 motionFrame,motionSpeed; u32 unk194; s32 motionWrapped,motionBlendComplete; f32 previousMotionFrame,motionBlend,motionBlendStep;
    void *unk1AC,*unk1B0; u32 unk1B4; fldPlayerGroundContact *groundContact;
    fldPlayerCollider *bodyCollider,*actionCollider; fldPlayerInteractionContacts *interactionContacts;
    fldPlayerResource *resource; u8 unk1CC[0xC]; fldPlayerScriptContext *scriptContext;
    u8 unk1DC[0x70]; f32 effectFadeInControl,effectFadeInDuration,effectFadeOutStartFrame,effectFadeOutDuration; UnkTask *unk25C,*unk260;
} fldPlayerWork;
typedef struct fldPlayerTask {
    UnkTaskCallback callback; UnkTask *next,*parent; u8 unkC[4]; u32 workSize; s32 unk14;
    u8 flags,unk19[2],unk1B,unk1C[4]; f32 sortKey; fldPlayerWork *work; u8 unk28[0x18];
} fldPlayerTask;
typedef struct fldPlayerFootstepDefinition {
    f32 frames[2]; fldPlayerVector offsets[2]; s32 effectCount,modelIndices[3],motionIndices[3];
    f32 fadeInControls[3],fadeInDurations[3],fadeOutStartFrames[3],fadeOutDurations[3];
} fldPlayerFootstepDefinition;
typedef struct fldPlayerSceneKey { s32 number; s8 part; u8 unk5[3]; } fldPlayerSceneKey;

#ifdef __MWERKS__
typedef char fldPlayerWorkSize[sizeof(fldPlayerWork)==0x264 ? 1 : -1];
typedef char fldPlayerPoseSize[sizeof(fldPlayerPose)==0x24 ? 1 : -1];
typedef char fldPlayerGroundContactSize[sizeof(fldPlayerGroundContact)==0x34 ? 1 : -1];
typedef char fldPlayerColliderSize[sizeof(fldPlayerCollider)==0x60 ? 1 : -1];
typedef char fldActorCameraParametersSize[sizeof(fldActorCameraParameters)==0x40 ? 1 : -1];
typedef char fldPlayerFootstepDefinitionSize[sizeof(fldPlayerFootstepDefinition)==0x6C ? 1 : -1];
#endif

void fldPlayerRebuildActionCollider(s32); s32 fldPlayerGetCharacterIndex(void); void fldPlayerApplyModelSwap(u32),fldPlayerRequestModelSwap(u32);
void fldPlayerApplyMovingGroundAndSavePose(fldPlayerWork *);
f32 fldPlayerMoveFromStickTowardTarget(fldPlayerWork *,fldPlayerVector *);
void fldPlayerSmoothStickInput(fldPlayerVector *,fldPlayerVector *);
s32 fldPlayerFindWalkableGround(fldPlayerVector *,fldPlayerGroundContact *);
s32 fldPlayerTryGroundShift(s32,fldPlayerPose *,fldPlayerGroundContact *,f32,f32);
s32 fldPlayerTestGroundPlacement(s32,fldPlayerPose *,fldPlayerVector *,fldPlayerGroundContact *);
s32 fldPlayerResolveGroundEdges(fldPlayerWork *);
s32 fldPlayerTryGroundSlideArc(fldPlayerPose *,fldPlayerPose *,fldPlayerGroundContact *,f32,f32,f32);
void fldActorResolveSolidCollisions(fldPlayerWork *),fldActorSetCameraPreset(s32,fldPlayerWork *),fldPlayerResolveMovementCollisions(fldPlayerWork *);
s32 fldPlayerGetStateCategory(void); void fldActorReleaseBodyCollider(fldPlayerTask *);
s32 fldPlayerHandleActionHit(fldPlayerWork *,fldPlayerCollider *),fldPlayerHandleContactHit(fldPlayerWork *,fldPlayerCollider *);
void fldPlayerClearAttachmentOffsets(fldPlayerWork *);
s32 fldPlayerScanInteractionCollider(s32,fldPlayerWork *,fldPlayerCollider *),fldPlayerScanContactCollider(fldPlayerWork *,fldPlayerCollider *),fldPlayerScanInteractions(fldPlayerWork *);
void fldPlayerApplyPlacementRequest(fldPlayerWork *),fldPlayerResetPlacementRequest(void);
void fldPlayerRequestPlacement(u32,f32,f32,f32,f32),fldPlayerRequestPosePlacement(u32,f32,f32,f32,f32,f32,f32);
void playFootstepSound(fldPlayerWork *); u32 fldPlayerSpawnFootstepEffects(fldPlayerWork *);
void fldActorDrawWithPlayerPause(fldPlayerWork *),fldPlayerDraw(fldPlayerWork *),fldActorDrawShadow(fldPlayerWork *),fldPlayerSelectShadowSceneMode(void);
void motionSamplePoseOffset(fldPlayerPose *,fldPlayerWork *,fldPlayerMotion *,f32);
void fldPlayerInit(fldPlayerWork *),fldPlayerUpdateFirstPersonVisibility(fldPlayerWork *),fldPlayerUpdate(fldPlayerTask *);
void fldPlayerInheritScriptMotion(fldPlayerTask *,fldPlayerWork *),objPlayerAct(UnkTask *);

#endif
