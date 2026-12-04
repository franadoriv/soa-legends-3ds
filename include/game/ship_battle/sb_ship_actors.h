#ifndef GAME_SHIP_BATTLE_SB_SHIP_ACTORS_H
#define GAME_SHIP_BATTLE_SB_SHIP_ACTORS_H

#include "game/task.h"
#include "game/ship_battle/sb_motion.h"

/* [V] Widths, allocation sizes and 0xA8/0x34/0xD0/0x70 record strides
 * checked in 8014B6F8-8014EF34 and the called ship/effect helpers.
 * [I] Original declarations and unnamed field meanings remain unknown. */
typedef struct sbShipActorWork sbShipActorWork;
typedef struct sbShipActorState sbShipActorState;
typedef struct sbShipActorLayout sbShipActorLayout;
typedef struct sbShipActorControl sbShipActorControl;
typedef struct sbActorVector { f32 x,y,z; } sbActorVector;
typedef struct sbActorAngles { s32 components[3]; } sbActorAngles;
typedef struct sbActorPose { sbActorVector position; sbActorAngles angles; sbActorVector scale; } sbActorPose;
typedef struct sbActorMatrix { f32 elements[16]; } sbActorMatrix;
typedef struct sbActorParameters { s32 count; u32 values[1]; } sbActorParameters;
typedef struct sbActorMotion { void *data; u32 frameCount; } sbActorMotion;
typedef struct sbActorMotionList { u32 count; void *entries[1]; } sbActorMotionList;
typedef struct sbActorResource {
    u8 unk0[0x10]; sbActorParameters *parameters; u8 unk14[8];
    sbActorMotionList *motions; u8 unk20[0x24];
    sbActorVector position,rotationDegrees;
} sbActorResource;
typedef struct sbActorParentLink { u32 unk0,unk4; sbShipActorWork *actor; } sbActorParentLink;
struct sbShipActorWork {
    u8 unk0[0x38]; sbActorPose pose; u8 unk5C[0x88];
    void *model; sbActorMotion *motion; void *secondaryMotion; u8 unkF0[0x10]; void *textureList;
    u8 unk104[0x76]; u16 objectId; u8 unk17C[0x10]; f32 motionFrame,motionSpeed;
    u32 unk194; s32 motionFinished; u8 unk19C[0x2C]; sbActorResource *resource;
    u8 unk1CC[0xC]; sbActorParentLink *parentLink; u8 unk1DC[8];
    sbShipActorControl *control; UnkTask *leaderTask; u8 unk1EC[3]; s8 shotComplete;
    u8 unk1F0[0x4C]; void *state; u8 unk240[0x30];
};
typedef struct sbActorMotionState {
    sbShipActorWork *actor; s32 priority,defaultMotion,unkC,currentMotion; f32 requestedSpeed; s32 loop;
} sbActorMotionState;
typedef struct sbActorWeaponCommand { s32 phase,presentationIndex,unk8,unkC,unk10,unk14,shotCount; } sbActorWeaponCommand;
struct sbShipActorControl {
    s32 state,command,stateVariant; u32 unkC; void *peerTask; sbActorWeaponCommand weapons[4]; void *active;
};
typedef struct sbActorWeaponCounters {
    s16 alternationCounter,aimedGunCount,attackStartCount,fireCount,weaponCount,aimCheckPhase; void *aimBlockMask; s16 eventDelay,eventDelayRemaining;
    s8 yawCoverage[128]; u8 unk94[0xC]; s32 minPitch,maxPitch;
} sbActorWeaponCounters;
typedef struct sbActorWeaponEvent {
    s16 phase; u8 unk2[2]; s32 aiming,attackStarted,unkC,firing,fireStarted,returning,returnStarted,specialFiring,specialFireStarted,unk28,unk2C;
    s8 variant; u8 unk31[3];
} sbActorWeaponEvent;
typedef struct sbActorEventFrame { sbActorWeaponEvent weapons[4]; } sbActorEventFrame;
struct sbShipActorLayout {
    u32 taskAddress,actorAddress; sbShipActorControl *control; s16 modelKind,side,state,command,stateChanged,commandChanged;
    s32 unk18,pendingSoundId; s16 unk20,unk22,commandSoundPending,unk26; s32 soundCommandIndex;
    s16 shotAnimationPending,shotAnimationCooldown,shotPending,unk32; s32 shotYaw; sbActorWeaponCounters weapons[4]; s32 commandEffectLatched;
    sbActorEventFrame eventHistory[8]; u8 unk95C[0x4C]; s32 effectLoadDelay,pendingEffectId,streamPrepareDelay,pendingStreamIndex,bankLoadDelay,pendingBankId;
    u8 unk9C0[0x14]; sbActorAngles attackYawAngles; u8 unk9E0[0x10]; s32 resetFrames; sbActorVector frameDisplacement;
};
struct sbShipActorState {
    char tag[4]; s32 smoothingEnabled,side; sbShipActorWork *actor; sbActorMotionState animation;
    f32 frameTravelDistance,smoothedAcceleration,horizontalTravelDistance,verticalDisplacement,lookAheadTravelDistance,lookAheadAcceleration,lookAheadFrames; sbActorVector previousPosition;
    u8 unk54[0xC]; sbActorAngles relativeCameraAngles; f32 horizontalFrameDistance; s32 cameraYaw,cameraPitch,cameraRoll,poseInitialized;
    f32 rollDegrees,springResponse,springDamping; sbActorPose lookAheadPose,previousLookAheadPose,nextPose,currentPose,previousPose;
    sbSpringOscillator rollSpring,pitchSpring,yawSpring; sbActorMatrix modelMatrix,worldMatrix; sbShipActorLayout layout;
};
typedef struct sbShipActorRoot {
    UnkTask *task; sbShipActorWork *actor; void *unk8; s32 unkC; sbShipActorLayout *layout;
    sbActorMatrix *modelMatrix,*worldMatrix; u8 unk1C[0x90]; sbShipActorWork *unkAC;
} sbShipActorRoot;
typedef struct sbActorWeaponEffect {
    s32 side,weaponId,slotIndex; sbActorVector localOffset,worldPosition; u32 projectileTaskId; UnkTask *projectileTask;
    s32 ready; u32 launchEffectId,launchCopyId,muzzleEffectId,muzzleCopyId,unk40; UnkTask *muzzleTask;
    s32 shotMode; u32 impactEffectId,impactCopyId,specialImpactEffectId,specialImpactCopyId; void *launchTask,*impactTask,*specialImpactTask;
    sbShipActorControl *control; void *impactTrigger;
} sbActorWeaponEffect;
typedef struct sbLargeGunState {
    s32 enabled; sbShipActorState *leaderShip; s32 eventDelayIndex; sbActorMotionState animation;
    sbActorWeaponEffect primaryEffect,specialEffect; void *soundHandle; s32 effectActive;
} sbLargeGunState;
typedef struct sbGunActorState {
    s32 enabled,side,leaderModelKind; sbShipActorLayout *layout; s32 eventDelayIndex; sbActorMotionState animation;
    s32 weaponSlot,maxCoverageYaw,minCoverageYaw,minCoveragePitch,maxCoveragePitch,maxAimYaw,minAimYaw,leftProjectileId,leftShotDelay,rightProjectileId,rightShotDelay,baseYaw,maxTargetYaw,minTargetYaw;
    s8 aimEnabled; u8 unk69[3]; s32 leftShotCountdown,rightShotCountdown; sbInterpolationGroup *aimInterpolation; sbActorAngles aimAngles;
    s8 targetInRange,attackPhase,attackPending,firing,returning,targetYawLatched; u8 unk8A[2]; s32 targetYawOffsets[2];
    s8 skipAttack; u8 unk95[3]; sbActorWeaponEffect leftEffect,rightEffect; void *leftSoundHandle,*rightSoundHandle; u32 unk180;
} sbGunActorState;
typedef struct sbStaticAttachmentState { s32 enabled; sbShipActorState *leaderShip; u32 unk8; } sbStaticAttachmentState;
typedef struct sbAnimatedAttachmentState { s32 enabled; sbShipActorState *leaderShip; sbActorMotionState animation; } sbAnimatedAttachmentState;
typedef struct sbUvDirectionPair { s8 x,y; } sbUvDirectionPair;
typedef struct sbWindowAttachmentState {
    s32 enabled; sbShipActorState *leaderShip; sbUvDirectionPair uvDirections[5]; u8 unk12[2];
    s32 travelAccumulator,unk18,appliedTravel,unk20,appliedYaw,appliedPitch,angleX,angleY,unk34,unk38;
} sbWindowAttachmentState;
typedef struct sbRudderAttachmentState {
    s32 enabled; sbShipActorState *leaderShip; s32 axis; f32 angleScale; sbActorMotionState animation;
} sbRudderAttachmentState;
typedef struct sbFanAttachmentState {
    s32 enabled; sbShipActorState *leaderShip; s32 axis; f32 rotationStep; sbActorAngles angleOffset;
} sbFanAttachmentState;

#ifdef __MWERKS__
typedef char sbShipActorWorkSize[sizeof(sbShipActorWork)==0x270 ? 1 : -1];
typedef char sbActorMotionStateSize[sizeof(sbActorMotionState)==0x1C ? 1 : -1];
typedef char sbShipActorControlSize[sizeof(sbShipActorControl)==0x88 ? 1 : -1];
typedef char sbActorWeaponCountersSize[sizeof(sbActorWeaponCounters)==0xA8 ? 1 : -1];
typedef char sbActorWeaponEventSize[sizeof(sbActorWeaponEvent)==0x34 ? 1 : -1];
typedef char sbActorEventFrameSize[sizeof(sbActorEventFrame)==0xD0 ? 1 : -1];
typedef char sbShipActorLayoutSize[sizeof(sbShipActorLayout)==0xA00 ? 1 : -1];
typedef char sbShipActorStateSize[sizeof(sbShipActorState)==0xC14 ? 1 : -1];
typedef char sbActorWeaponEffectSize[sizeof(sbActorWeaponEffect)==0x70 ? 1 : -1];
typedef char sbLargeGunStateSize[sizeof(sbLargeGunState)==0x110 ? 1 : -1];
typedef char sbGunActorStateSize[sizeof(sbGunActorState)==0x184 ? 1 : -1];
typedef char sbStaticAttachmentStateSize[sizeof(sbStaticAttachmentState)==0xC ? 1 : -1];
typedef char sbAnimatedAttachmentStateSize[sizeof(sbAnimatedAttachmentState)==0x24 ? 1 : -1];
typedef char sbWindowAttachmentStateSize[sizeof(sbWindowAttachmentState)==0x3C ? 1 : -1];
typedef char sbRudderAttachmentStateSize[sizeof(sbRudderAttachmentState)==0x2C ? 1 : -1];
typedef char sbFanAttachmentStateSize[sizeof(sbFanAttachmentState)==0x1C ? 1 : -1];
#endif

void sb_lgun(UnkTask *),sb_gun(UnkTask *),sb_other(UnkTask *),sb_wing(UnkTask *),sb_window(UnkTask *),sb_rudder(UnkTask *),sb_fun(UnkTask *);
void sbCopyShipParentPose(sbShipActorWork *),sb_ship00(UnkTask *),sbResetShipTrajectoryState(sbShipActorWork *);
void sbUpdateShipMotionPlayback(sbActorMotionState *,f32),sbRequestActorMotion(sbActorMotionState *,s32,s32,s32,s32);

#endif
