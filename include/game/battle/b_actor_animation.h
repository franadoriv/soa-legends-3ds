#ifndef GAME_BATTLE_B_ACTOR_ANIMATION_H
#define GAME_BATTLE_B_ACTOR_ANIMATION_H

#include "game/task.h"

/* [V] GEAE8P loads/stores establish these offsets and the 0x18 table stride.
 * [I] Partial layouts and types describe accesses, not historical declarations. */
typedef struct bActorAnimVector { f32 x, y, z; } bActorAnimVector;
typedef struct bActorAnimDescriptor {
    u8 unk0[8]; u32 flags; u8 unkC[4]; f32 blendDurationOrMoveSpeed, frameStepOrTurnRate;
} bActorAnimDescriptor;
typedef struct bActorMotionHeaderView { u32 unk0, frameCount; } bActorMotionHeaderView;
typedef struct bActorRenderParameters {
    f32 alphaDelta, materialRed, materialGreen, materialBlue;
    u8 unk10[8]; u32 sourceBlend, destinationBlend;
    u8 unk20[8]; s32 unk28; u32 unk2C; s32 fogEnabled;
} bActorRenderParameters;
typedef struct bActorAnimationState {
    s8 slotId; u8 unk1; s16 modelId, unk4, actionKind, actionSubtype;
    u8 unkA[8]; s16 actionPhase; u8 unk14[4]; s16 forcedActionKind, forcedActionSubtype;
    u8 unk1C[0xC]; s8 actionHistory[10]; u8 unk32[0x1E];
    u32 flags; u8 unk54[8]; bActorMotionHeaderView *motion; void *shapeMotion;
    u8 unk64[4]; f32 motionFrame, motionBlendStep; s32 motionComplete;
    u8 motionLink[0x10], shapeMotionLink[0x58]; bActorAnimDescriptor *descriptors;
    u8 unkE0[4]; s16 descriptorIndex, secondaryDescriptorIndex, previousDescriptorIndex, drawDescriptorIndex;
    u32 actionFlags, motionFlags; u8 unkF4[4]; bActorAnimVector homePosition;
    u8 unk104[0x18]; f32 turnCurrentDegrees, turnTargetDegrees, turnStepDegrees, turnRate, moveSpeed, returnSpeed;
    s32 actionComplete; s16 actionDelay; u8 unk13A[2]; bActorAnimVector gridPosition;
    s32 gridAngles[3]; void *modelNodes; u8 unk158[4]; u32 groundHeightBits; f32 extraPassAlpha;
    bActorRenderParameters renderParameters; u8 unk198[0x44]; UnkTask *actionTask;
    u8 unk1E0[0x10]; u8 unk1F0, unk1F1; u8 unk1F2[2]; void *alternateTextures;
    s16 sharedMotionTimer; u8 unk1FA[2]; void *drawMatrix; u8 unk200[0xC];
    s16 effectActionKind, effectActionSubtype, effectOriginalKind, effectOriginalSubtype; u32 audioWaitFrames; u8 unk218[0x4C];
    f32 secondaryAlpha; bActorAnimVector secondaryScale, secondaryPosition; s32 secondaryPitch, secondaryYaw, secondaryRoll;
    u8 secondaryRotationMode; u8 unk28D[9]; s8 drawMotionKind; u8 unk297; void *commandNodes;
} bActorAnimationState;
typedef struct bActorAnimationResource {
    u8 unk0[0xC]; u8 fileName[0x24]; void *commands;
} bActorAnimationResource;
typedef struct bActorAnimationWork {
    u32 modelAddress; u8 unk4[4]; void *textures; u8 unkC[4]; bActorAnimationResource *resource;
    s16 nodeCount; u8 unk16[6]; bActorAnimVector position; s32 angles[3];
    bActorAnimVector scale; u8 unk40[4]; u8 drawFlags; u8 unk45[3];
    void *textureVariants; bActorAnimationState *actor;
} bActorAnimationWork;
typedef struct bActorActionSequence {
    s8 nextIndex; u8 unk1[3]; UnkTask *actorTask, *unk8; s16 actionKinds[3], actionSubtypes[3];
} bActorActionSequence;
typedef struct bActorDrawContext {
    u32 flags, attributeAndMask, attributeOrMask; f32 materialAlpha, materialRed, materialGreen, materialBlue; u32 sourceBlend, destinationBlend, fogEnabled;
} bActorDrawContext;

void bActorLoopMotionAtOriginTask(UnkTask *);
void bActorStationaryActionTask(UnkTask *);
void bActorDrawAndStepUnblendedMotion(UnkTask *, s16);
void bActorCommandTripletTask(UnkTask *);
s32 bActorGridCollectTriangleIds(void *, void *, void *, s8 *);
s8 bActorGridGetIdAtPosition(bActorAnimVector *, s8);
s32 bActorGridContainsPosition(bActorAnimVector *);
void bActorUpdateGridOccupancy(UnkTask *);
void bActorGridRemoveId(s8);
void bActorGetSlotPositionXZ(UnkTask *, f32 *, f32 *);
void bActorLoadMovementParameters(UnkTask *);
void bActorDrawSecondaryModel(UnkTask *, s8, f32);
void bActorDrawAlphaOverlay(UnkTask *, bActorAnimationState *, bActorAnimationWork *);
s32 bActorPushRenderParameters(bActorRenderParameters *);
void bActorPopRenderParameters(void);
void bActorDrawAndStepMotion(UnkTask *, s16, s16, bActorAnimationWork *, s16);
void bActorRetireTask(UnkTask *);
void bActorTurnAndCycleMotionsTask(UnkTask *);
void bActorActionSequenceTask(UnkTask *);
void fn_80019D7C(UnkTask *);
void fn_80019E44(UnkTask *);
void bActorRemovalActionTask(UnkTask *);
void bActorHitReactionTask(UnkTask *);
void bActorAppearTask(UnkTask *);
void bActorExecuteActionTask(UnkTask *);

#endif
