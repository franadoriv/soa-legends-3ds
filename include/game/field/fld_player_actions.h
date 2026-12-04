#ifndef GAME_FIELD_FLD_PLAYER_ACTIONS_H
#define GAME_FIELD_FLD_PLAYER_ACTIONS_H

#include "game/task.h"

/* [V] Accesses checked against 8010DEE8-80114138. These are partial views;
 * [I] original declarations and unused fields remain unknown. */
typedef struct fldPlayerActionVector { f32 x,y,z; } fldPlayerActionVector;
typedef struct fldPlayerActionAngles { s32 x,y,z; } fldPlayerActionAngles;
typedef struct fldPlayerActionPose { fldPlayerActionVector position; fldPlayerActionAngles angles; fldPlayerActionVector scale; } fldPlayerActionPose;
struct fldPlayerActionWork;
typedef struct fldPlayerActionCollisionView {
    union {
        struct { fldPlayerActionVector unk0,unkC; } line;
        struct { u32 unk0; struct fldPlayerActionWork *actorWork; u32 actorId,unkC; u16 mask,kind; s16 flags,unk16; } object;
    } body;
    fldPlayerActionVector *position,*unk1C;
    fldPlayerActionAngles *angles;
    u16 surfaceFlags,unk26,slotId,objectId; s16 slotIndex,objectIndex; u16 options,polygonIndex;
} fldPlayerActionCollisionView;
typedef struct fldPlayerActionParameterTable { s32 count,values[1]; } fldPlayerActionParameterTable;
typedef struct fldPlayerActionMotion { u32 tracksAddress,frameCount; } fldPlayerActionMotion;
typedef struct fldPlayerActionMotionTable { s32 count; fldPlayerActionMotion *entries[1]; } fldPlayerActionMotionTable;
typedef struct fldPlayerActionResource {
    u32 unk0,actorId; u8 unk8[8]; fldPlayerActionParameterTable *parameters; u8 unk14[8]; fldPlayerActionMotionTable *motions;
    u8 unk20[0x24]; fldPlayerActionVector initialPosition;
} fldPlayerActionResource;
struct fldPlayerActionWork;
typedef struct fldPlayerActionActorLink { u32 unk0; struct fldPlayerActionWork *actorWork; } fldPlayerActionActorLink;
typedef struct fldPlayerActionInteractionContacts { u8 unk0[0x10]; fldPlayerActionActorLink *traversalHit; fldPlayerActionCollisionView *ballTransferTarget; } fldPlayerActionInteractionContacts;
typedef struct fldPlayerActionCollisionRegistration { u8 unk0[0x1C]; fldPlayerActionVector *position; u32 unk20; fldPlayerActionAngles *angles; } fldPlayerActionCollisionRegistration;
typedef struct fldPlayerActionWork {
    u8 unk0[0x1C]; f32 visibilityOffset; u8 unk20[0x18];
    fldPlayerActionVector position; fldPlayerActionAngles angles; fldPlayerActionVector scale;
    u8 unk5C[0x58]; fldPlayerActionVector translationOffset; fldPlayerActionAngles rotationOffset; fldPlayerActionVector backward,up;
    void *model; fldPlayerActionMotion *motion; u32 unkEC; fldPlayerActionMotion *previousMotion; u8 unkF4[0xC]; void *textureList;
    fldPlayerActionVector previousPosition; fldPlayerActionAngles previousAngles; fldPlayerActionVector previousScale;
    u8 unk128[0x3C]; f32 movementSpeed; u16 unk168,unk16A; s16 attachmentMode; u16 billboardMode;
    u16 state,statePhase,unk174,modelId,unk178,actorId; u8 unk17C[0x10];
    f32 motionFrame,motionSpeed; u32 unk194; s32 motionWrapped,motionBlendComplete; f32 previousMotionFrame,motionBlend,motionBlendStep;
    void *unk1AC,*unk1B0; u32 unk1B4;
    fldPlayerActionCollisionView *groundContact,*bodyCollider,*actionCollider; fldPlayerActionInteractionContacts *interactionContacts;
    fldPlayerActionResource *resource; u8 unk1CC[0x14]; f32 rollDegrees; u8 unk1E4[8]; s8 loopSoundActive; u8 unk1ED[0x1F]; fldPlayerActionAngles actionAngles;
    u8 unk218[0x24]; u32 loopSoundHandle; u8 unk240[0xC]; f32 effectFadeInControl,effectFadeInDuration,effectFadeOutStartFrame,effectFadeOutDuration;
    UnkTask *ballTask,*ballTopTask;
} fldPlayerActionWork;

#ifdef __MWERKS__
typedef char fldPlayerActionWorkSize[sizeof(fldPlayerActionWork)==0x264 ? 1 : -1];
typedef char fldPlayerActionCollisionViewSize[sizeof(fldPlayerActionCollisionView)==0x34 ? 1 : -1];
typedef char fldPlayerActionPoseSize[sizeof(fldPlayerActionPose)==0x24 ? 1 : -1];
#endif

/* [V] Values and types checked against the original unit's .sdata2. */
extern const f32 lbl_80349D5C,lbl_80349D68,lbl_80349D74,lbl_80349DA8,lbl_80349DB4;
extern const f32 lbl_80349DD0,lbl_80349DD4,lbl_80349DD8,lbl_80349DDC;
extern const f32 fldPlayerRopeEntryAngleConstants[2];

void fldPlayerFootstepEffectTask(UnkTask *),playersub(UnkTask *);
void untei(UnkTask *),rope2(UnkTask *),rope1(UnkTask *);
void hasigo3(UnkTask *),hasigo2(UnkTask *),hasigo1(UnkTask *),plaDefaultAct(UnkTask *);
s32 fldPlayerClassifyStickDirection(fldPlayerActionWork *,s32),fldPlayerClassifyLadderApproach(fldPlayerActionVector *,fldPlayerActionAngles *,fldPlayerActionVector *);
void fldPlayerFitSurfaceFromProbes(fldPlayerActionWork *);
f32 fldPlayerMoveOnSurfaceFromStick(fldPlayerActionWork *);
void fldPlayerStateSurfaceRun(fldPlayerActionWork *),fldPlayerStateSurfaceJog(fldPlayerActionWork *),fldPlayerStateSurfaceWalk(fldPlayerActionWork *),fldPlayerStateSurfaceIdle(fldPlayerActionWork *);
void kisiue(UnkTask *),tamaue(UnkTask *),noritama(UnkTask *);
void fldPlayerStateRideBall(fldPlayerActionWork *);
s32 fldPlayerTestBallStepHeight(s32,fldPlayerActionWork *);
fldPlayerActionCollisionView *fldPlayerFindBallTransferTarget(fldPlayerActionWork *,fldPlayerActionCollisionView *,s32,s32);
void fldPlayerStateRun(fldPlayerActionWork *),fldPlayerStateJog(fldPlayerActionWork *),fldPlayerStateWalk(fldPlayerActionWork *),fldPlayerStateIdle(fldPlayerActionWork *);
void fldPlayerStateTraversalExit(fldPlayerActionWork *),fldPlayerStateTraversalIdle(fldPlayerActionWork *),fldPlayerStateTraversalBackward(fldPlayerActionWork *);
void fldPlayerStateTraversalForward(fldPlayerActionWork *),fldPlayerStateTraversalReady(fldPlayerActionWork *),fldPlayerStateTraversalEnter(fldPlayerActionWork *);
s32 fldPlayerTestMotionLanding(fldPlayerActionWork *,fldPlayerActionMotion *);
void fldPlayerStateRopeExit(fldPlayerActionWork *),fldPlayerStateRopeClimb(fldPlayerActionWork *),fldPlayerStateRopeStartDescending(fldPlayerActionWork *),fldPlayerStateRopeStartAscending(fldPlayerActionWork *);
void fldPlayerStateRopeEnter(fldPlayerActionWork *),fldPlayerStateLadderIdle(fldPlayerActionWork *),fldPlayerStateLadderExit(fldPlayerActionWork *);
void fldPlayerStateLadderClimb(fldPlayerActionWork *),fldPlayerStateLadderEntryWait(fldPlayerActionWork *),fldPlayerStateLadderEnter(fldPlayerActionWork *);

#endif
