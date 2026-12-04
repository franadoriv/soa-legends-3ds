#ifndef GAME_SHIP_BATTLE_SB_TRAJECTORY_H
#define GAME_SHIP_BATTLE_SB_TRAJECTORY_H

#include "game/task.h"

/* [V] Access widths, strides and copy extents checked in 80156768-80158200.
 * [I] These are partial observed types, not original declarations. */
typedef struct sbVector { f32 x,y,z; } sbVector;
typedef struct sbAngles { s32 x,y,z; } sbAngles;
typedef struct sbPose { sbVector position; sbAngles angles; } sbPose;
typedef struct sbMotionSample { sbVector position; sbAngles angles; sbVector scale; } sbMotionSample;
typedef struct sbMotion { void *channels; u32 frameCount; u16 channelFlags,interpolationType; } sbMotion;
typedef struct sbObjectParameters { s32 count; u32 values[1]; } sbObjectParameters;
typedef struct sbObjectDefinition {
    u8 unk0[0x10]; sbObjectParameters *parameters; u8 unk14[0x30];
    sbVector position,rotationDegrees;
} sbObjectDefinition;
typedef struct sbTextureList { u32 textures,textureCount; } sbTextureList;
typedef struct sbActorWork {
    u8 unk0[0x1C]; f32 unk1C; u8 unk20[0x18]; sbPose pose;
    u8 unk50[0x94]; void *model; sbMotion *motion; u32 secondaryMotion;
    u8 unkF0[0x10]; sbTextureList *textureList; u8 unk104[0x72];
    u16 drawMode,unk178,id; u8 unk17C[8]; s32 hidden; u32 unk188;
    f32 motionFrame,motionSpeed; u32 unk194; s32 motionFinished; u8 unk19C[0x2C]; sbObjectDefinition *definition;
} sbActorWork;
typedef struct sbAimLimits {
    s8 yawAllowed[0xA0]; s32 minPitch,maxPitch;
} sbAimLimits;
typedef struct sbActorLayout { u8 unk0[0x38]; sbAimLimits aimLimits[2]; } sbActorLayout;
typedef struct sbEffectSetup { s32 side,mode,taskHandle; u8 unkC[0x1C]; } sbEffectSetup;
typedef struct sbTrajectoryActor {
    s32 taskHandle; sbActorWork *work; void *updateCallback; s32 mode; sbActorLayout *layout;
    u8 unk14[0x5E0]; sbVector aimOffset; u32 unk600; sbEffectSetup effectSetup;
} sbTrajectoryActor;
typedef struct sbTrajectoryTrack {
    sbPose poses[0x3AD]; sbAngles aimAngles[0x3AD];
    s8 aimBlocked199Limit0,aimBlocked199Limit1,aimBlocked439Limit0,aimBlocked439Limit1; s32 motionFrameCount,leadingFrameCount,trailingFrameCount,totalFrameCount;
} sbTrajectoryTrack;
typedef struct sbSideTrajectories { sbTrajectoryTrack tracks[4]; u32 trackCount; } sbSideTrajectories;
typedef struct sbTrajectories { sbSideTrajectories sides[2]; s32 ready; } sbTrajectories;
typedef struct sbSceneAimFlags { s8 facing0,facing1; } sbSceneAimFlags;
typedef struct sbSceneAimMask { sbSceneAimFlags sideFlags[2][4]; } sbSceneAimMask;
typedef struct sbSceneRecord {
    u8 unk0[0x34]; f32 side0Facing0Flags,side0Facing1Flags,side1Facing0Flags,side1Facing1Flags; u8 unk44[0x14];
} sbSceneRecord;

#ifdef __MWERKS__
typedef char sbMotionSampleSize[sizeof(sbMotionSample)==0x24 ? 1 : -1];
typedef char sbPoseSize[sizeof(sbPose)==0x18 ? 1 : -1];
typedef char sbActorWorkSize[sizeof(sbActorWork)==0x1CC ? 1 : -1];
typedef char sbTrajectoryTrackSize[sizeof(sbTrajectoryTrack)==0x8468 ? 1 : -1];
typedef char sbSideTrajectoriesSize[sizeof(sbSideTrajectories)==0x211A4 ? 1 : -1];
typedef char sbTrajectoriesSize[sizeof(sbTrajectories)==0x4234C ? 1 : -1];
typedef char sbAimLimitsSize[sizeof(sbAimLimits)==0xA8 ? 1 : -1];
typedef char sbTrajectoryActorSize[sizeof(sbTrajectoryActor)==0x62C ? 1 : -1];
typedef char sbSceneRecordSize[sizeof(sbSceneRecord)==0x58 ? 1 : -1];
#endif

void sbGetRelativeShipYaw(s32,s32,s32 *,s32 *,f32);
f32 sbGetShipTrackHorizontalDistance(s32,s32,f32,f32);
void sbBindTrajectoryActor(s32,sbActorWork *,sbActorLayout *,void *);
s32 sbAllocateEffectIdRange(void),shipFindIndexById(s32);
void sbBuildAttachedActorMatrix(sbAngles *,sbActorWork *,sbVector *,sbAngles *,void *);
void workApplyTransformToMatrix(void *,sbActorWork *),sbSampleActorMotionPose(sbActorWork *,sbActorWork *);
void sbDrawActorWithMatrix(sbActorWork *,void *),sbDrawAnimatedActorWithMatrix(sbActorWork *,void *);
void sbQueueShipPathWork(s32,s32),sbWriteSceneAimFlags(s32),sbUpdateTrajectoryAimLimitFlags(s32);
void sbUpdateCamera(sbPose *,f32 *,sbVector *);
void sbRecordFirstErrorTwoValues(const char *,u32,u32),setFirstErrorMessage(const char *,u32),fn_801575C0(void),fn_801575C4(void);
void sbSampleShipTrackPathPose(sbMotionSample *,s32,f64),sbSampleShipTrackPose(sbMotionSample *,s32,f32);
void sbBuildTrackRelativeAimAngles(sbTrajectories *,s32,s32,s32);
void sbBuildShipTrajectory(sbTrajectories *,s32,s32,sbActorWork *,s32,s32);
void sbSetSceneAimMasks(s32,s32,s8,s8,s8,s8),sbCopySceneRecordToWorkingBank(s32,s32);
u32 sbSamplePathMotionPose(sbMotionSample *,sbActorWork *,f32);
void sbVectorToFacingAngles(sbAngles *,sbVector *);

#endif
