#ifndef GAME_SHIP_BATTLE_SB_ENEMY_MOTION_H
#define GAME_SHIP_BATTLE_SB_ENEMY_MOTION_H

#include "game/task.h"

extern const f32 lbl_8034A350,lbl_8034A354,lbl_8034A358;

/* [V] Layouts checked against the complete 80124390-80128F2C reference,
 * including allocation sizes and the 14/20-byte selector strides.
 * [I] Original member and type names are unknown. */
typedef struct sbEnemyVector { f32 x,y,z; } sbEnemyVector;
typedef struct sbEnemyAngles { s32 x,y,z; } sbEnemyAngles;
typedef struct sbEnemyPose {
    sbEnemyVector position; sbEnemyAngles angles; sbEnemyVector scale;
} sbEnemyPose;
typedef f32 sbEnemyMatrix[4][4];
typedef struct sbEnemyMotion { void *unk0; u32 frameCount; } sbEnemyMotion;
typedef struct sbEnemyMotionTable { s32 count; sbEnemyMotion *entries[1]; } sbEnemyMotionTable;
typedef struct sbEnemyModel { void *object; } sbEnemyModel;
typedef struct sbEnemyModelTable { s32 count; sbEnemyModel *entries[2]; } sbEnemyModelTable;
typedef struct sbEnemyParameters { s32 count; u32 values[15]; } sbEnemyParameters;
typedef struct sbEnemyResource {
    u8 unk0[0x10]; sbEnemyParameters *parameters; sbEnemyModelTable *models;
    u32 unk18; sbEnemyMotionTable *motions;
} sbEnemyResource;
typedef struct sbEnemyParent { u32 unk0,unk4; struct sbEnemyActorWork *actor; } sbEnemyParent;
typedef struct sbEnemyActorWork {
    u8 unk0[0x1C]; f32 unk1C; u8 unk20[0x18]; sbEnemyPose pose;
    u8 unk5C[0x58]; sbEnemyVector pivotOffset; sbEnemyAngles pivotAngles;
    u8 unkCC[0x18]; void *model; sbEnemyMotion *motion; u32 unkEC;
    sbEnemyMotion *previousMotion; u8 unkF4[0xC]; void *textureList;
    u8 unk104[0x68]; s16 usePivotTransform,billboardMode; u8 unk170[0xA]; u16 actorId;
    u8 unk17C[0x10]; f32 motionFrame,motionRate; u32 unk194; s32 motionWrapped,motionBlendComplete;
    f32 previousMotionFrame,motionBlendWeight; u8 unk1A8[0x20]; sbEnemyResource *resource;
    u8 unk1CC[0xC]; sbEnemyParent *parent; u32 unk1DC,unk1E0;
    void *control; UnkTask *leaderTask; u8 unk1EC[0x50]; struct sbEnemyShipBundle *bundle,*leaderBundle;
    u8 unk244[0x2C];
} sbEnemyActorWork;
typedef struct sbEnemyMotionState { s8 baseMotion,unk1,sequence[12]; } sbEnemyMotionState;
typedef struct sbEnemyMotionAction {
    s8 aimMode,entryMotion,exitMotion,unk3,rampFrames,exitRampFrames; s16 taskStopDelay,taskStartDelay,unkA;
    u32 taskId; s8 timedMotion,unk11; s16 impactFrame;
} sbEnemyMotionAction;
typedef struct sbEnemyMotionConfig {
    sbEnemyMotionState states[5]; s8 unk46[2]; sbEnemyMotionAction actions[5];
    s8 specialMotions[4]; f32 unkB0,movementProbeFrameOffset,unkB8,unkBC,completionLeadFrames,completionOffset;
} sbEnemyMotionConfig;
typedef struct sbEnemyShipState {
    s32 visible; s8 kind,requestedMotion,currentMotion,blendFrames; s16 unk8,unkA,rampCounter,rampFlags;
    s8 pairedMotionRequest,actionIndex,specialMotionState,specialMotionIndex,timedMotionState,timedMotionIndex,unk16,requestedState,stateCount,unk19;
    s16 motionStarted,taskStopCountdown,taskStartCountdown,unk20,unk22; u32 flags,initialFlags,activeTaskId;
    s16 secondaryModelCounter,trackMovementArmed,scriptedUpdateLatched,unk36; sbEnemyVector anchorPosition; sbEnemyAngles anchorAngles;
    s32 initialTrackPoseValid; sbEnemyVector initialTrackPosition; sbEnemyAngles initialTrackAngles;
    sbEnemyMotionConfig config; s32 unk134,trackRiseLatched; void *attachmentMatrix; u32 unk140;
} sbEnemyShipState;
typedef struct sbEnemyControlView { u8 unk0[0x24]; s32 unk24; } sbEnemyControlView;
typedef struct sbEnemyLayoutView {
    u32 unk0,unk4; sbEnemyControlView *control; u32 unkC;
    s16 state,command,stateChanged; u8 unk16[0xA]; s16 specialMotionPending; u8 unk22[0x1A];
    s16 attackStartCount,fireCount; u8 unk40[0x2A4]; s32 unk2E4; u8 unk2E8[8]; s32 unk2F0;
    u8 unk2F4[0x6FC];
} sbEnemyLayoutView;
typedef struct sbEnemyRenderWork {
    sbEnemyMatrix modelMatrix,worldMatrix; sbEnemyLayoutView layout;
    s32 countdown; sbEnemyVector frameDisplacement;
} sbEnemyRenderWork;
typedef struct sbEnemyAngleSpring { s32 initialized; f32 currentAngle,velocity,unkC,targetAngle,radius,damping; } sbEnemyAngleSpring;
typedef struct sbEnemySpringWork {
    s32 initialized; f32 lookAheadFrames,springRadius,damping,bankScale; sbEnemyAngleSpring rollSpring,pitchSpring,yawSpring;
    sbEnemyPose lookAheadPose,previousLookAheadPose,nextPose,currentPose,previousPose;
} sbEnemySpringWork;
typedef struct sbEnemyImpactEffectStorage { u8 unk0[0x70]; } sbEnemyImpactEffectStorage;
typedef struct sbEnemyShipBundle {
    sbEnemyShipState *ship; sbEnemyRenderWork *render;
    sbEnemySpringWork *motionWork; sbEnemyImpactEffectStorage *impactEffect;
} sbEnemyShipBundle;
typedef struct sbEnemyInlineLayoutWork { u8 unk0[0xF0]; sbEnemyLayoutView layout; } sbEnemyInlineLayoutWork;

#ifdef __MWERKS__
typedef char sbEnemyActorWorkSize[sizeof(sbEnemyActorWork)==0x270 ? 1 : -1];
typedef char sbEnemyMotionStateSize[sizeof(sbEnemyMotionState)==14 ? 1 : -1];
typedef char sbEnemyMotionActionSize[sizeof(sbEnemyMotionAction)==20 ? 1 : -1];
typedef char sbEnemyMotionConfigSize[sizeof(sbEnemyMotionConfig)==0xC8 ? 1 : -1];
typedef char sbEnemyShipStateSize[sizeof(sbEnemyShipState)==0x144 ? 1 : -1];
typedef char sbEnemyLayoutViewSize[sizeof(sbEnemyLayoutView)==0x9F0 ? 1 : -1];
typedef char sbEnemyRenderWorkSize[sizeof(sbEnemyRenderWork)==0xA80 ? 1 : -1];
typedef char sbEnemySpringWorkSize[sizeof(sbEnemySpringWork)==0x11C ? 1 : -1];
#endif

void sbCopyEnemyParentPose(sbEnemyActorWork *),sbResetEnemyTrajectoryLayout(sbEnemyActorWork *);
s32 sbGetShipHitPlacementMode(s32);
void sbSignalEnemyMotionFrameEvents(sbEnemyActorWork *,sbEnemyShipState *,UnkTask *);
void sbUpdateEnemyScriptedMotion(sbEnemyActorWork *,sbEnemyShipState *),sbDrawEnemyActiveSecondaryModel(sbEnemyActorWork *,sbEnemyShipState *);
void sbDrawEnemyFlattenedSecondaryModel(sbEnemyActorWork *,sbEnemyShipState *,s32),sbAnimateEnemySecondaryModel(sbEnemyActorWork *,sbEnemyShipState *,s32);
void sbDrawShipModel(sbEnemyActorWork *,sbEnemyShipBundle *),sbUpdateEnemyShipMotion(sbEnemyActorWork *,sbEnemyShipBundle *);
void sbUpdateEnemyKindMotionState(sbEnemyActorWork *,sbEnemyShipState *),sbApplyEnemyLockedAngles(sbEnemyActorWork *,sbEnemyShipState *);
void sbUpdateEnemyMovementMotionState(sbEnemyActorWork *,sbEnemyShipState *),sbAdvanceEnemyMotionSequence(sbEnemyActorWork *,sbEnemyShipState *),sbAdvanceEnemyIdleMotionSequence(sbEnemyActorWork *,sbEnemyShipState *);
void sbFreeEnemyShipBundle(sbEnemyShipBundle *); sbEnemyShipBundle *sbCreateEnemyShipBundle(sbEnemyActorWork *);
void sbUpdateEnemyLayoutMotionRequests(sbEnemyActorWork *,sbEnemyLayoutView *,sbEnemyShipState *),sbUpdateEnemySpecialMotion(sbEnemyActorWork *,sbEnemyShipState *);
void sbBuildEnemyMotionMatrixPair(sbEnemyActorWork *,sbEnemyRenderWork *),sbUpdateEnemyEffectTransform(sbEnemyActorWork *,sbEnemyLayoutView *,u8),sbResetEnemy02TrajectoryLayout(sbEnemyActorWork *);
void sbSampleEnemyTrackPose(sbEnemyPose *,s32,f32),sbUpdateEnemySpringAngles(sbEnemyActorWork *,sbEnemySpringWork *),sbInitEnemyMotionConfig(sbEnemyActorWork *,sbEnemyShipState *);
void sbSetEnemyMotionBlendFrames(sbEnemyShipState *,s32); s32 sbEnemyTrackAnglesDiffer(sbEnemyActorWork *,f32,f32);
void sbStoreEnemyMotionAnchor(sbEnemyActorWork *,sbEnemyShipState *),sbUpdateEnemyMotionRamp(sbEnemyActorWork *,sbEnemyShipState *),sbUpdateEnemyAimBlend(sbEnemyActorWork *,sbEnemyShipState *);
void sbUpdateEnemyTimedMotion(sbEnemyActorWork *,sbEnemyShipState *),sbUpdateEnemyPairedMotion(sbEnemyActorWork *,sbEnemyShipState *),sbRequestEnemyPairedMotion(sbEnemyLayoutView *,sbEnemyShipState *);
void sb_arm(UnkTask *),sbCopyEnemy02ParentPose(sbEnemyActorWork *),sbRefreshEnemyTrackMotionState(sbEnemyActorWork *),sbSelectEnemyTrackAngleSource(sbEnemyActorWork *,sbEnemyShipState *,u32),sb_enemy02(UnkTask *);
s32 sbInitEnemyMotionConfigDefault(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind38(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind51(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind32(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind50(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind28(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKinds30And31(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind29(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKinds40And41(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind36(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind27(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind25(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind24(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind37(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind26(sbEnemyMotionConfig *),sbInitEnemyMotionConfigKind35(sbEnemyMotionConfig *);

#endif
