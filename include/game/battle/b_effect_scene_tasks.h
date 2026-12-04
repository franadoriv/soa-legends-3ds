#ifndef GAME_BATTLE_B_EFFECT_SCENE_TASKS_H
#define GAME_BATTLE_B_EFFECT_SCENE_TASKS_H

#include "game/task.h"

/* [I] Partial types retain offset-based accesses until engine layouts are known. */
typedef struct bEffectControlVec3 { f32 x, y, z; } bEffectControlVec3;

/* [V] Fields used by bEffectHandModelTask, with gaps left uninterpreted. */
typedef struct bEffectHandModelTaskWork {
    u8 unk0[8];
    void *textureList;
    void *motion;
    void *resource;
    u8 unk14[2];
    s16 modelRecordIndex;
    u8 unk18[4];
    f32 positionX, positionY, positionZ;
    u32 rotationX, rotationY, rotationZ;
    f32 scaleX, scaleY, scaleZ;
    u8 unk40[4];
    u8 drawMode;
    u8 unk45[7];
    void *state;
} bEffectHandModelTaskWork;

typedef struct bEffectHandModelState {
    s16 frame;
    u8 unk2[2];
    UnkTask *owner;
    void *originMatrix;
    void *placementMatrix;
    f32 motionFrame;
    s16 outboundFrames, holdFrames, trailFrame;
    u8 unk1A[2];
    void *request;
} bEffectHandModelState;

void bEffectHandModelTask(UnkTask *);
void bEffectExpandingHitTask(UnkTask *);
void bEffectMotionCameraTask(UnkTask *);
void bEffectStageLightTask(UnkTask *);
void bLightInitVectorRamp(void *, f32 *, f32 *, const f32 *, s16, s8);
void bLightSetDefaultDirection(bEffectControlVec3 *);
void bEffectPointLightTask(UnkTask *);
void bEffectActorFadeTask(UnkTask *);
void bEffectActorArrangementTask(UnkTask *);
void bEffectStageFogTask(UnkTask *);
void bEffectDispatchTargetActionsTask(UnkTask *);
void bEffectResetActorShadowCounts(void);


/* [V] Accessed fields; unaccessed gaps are not assigned semantics. */
typedef struct bEffectExpandingHitTaskWork {
    u16 frame;
    u8 unk2[0x2];
    UnkTask * owner;
    s8 hitActorIds[14];
    s16 actionKind;
    s16 actionSubtype;
    u8 unk1A[0x2];
    f32 boundaryPositionX;
    u8 unk20[0x8];
    f32 radius;
    void * request;
} bEffectExpandingHitTaskWork;

/* [V] Accessed fields; unaccessed gaps are not assigned semantics. */
typedef struct bEffectMotionCameraTaskWork {
    u8 unk0[0x10];
    void * resource;
    u8 unk14[0x38];
    void * state;
} bEffectMotionCameraTaskWork;

/* [V] Accessed fields; unaccessed gaps are not assigned semantics. */
typedef struct bEffectMotionCameraState {
    u8 unk0[0x20];
    f32 eyeX;
    f32 eyeY;
    f32 eyeZ;
    u8 angles;
    u8 unk2D[0xB];
    f32 targetX;
    f32 targetY;
    f32 targetZ;
    u8 unk44[0x28];
    s16 frame;
    u8 unk6E[0x2];
    UnkTask * owner;
    UnkTask * relativeActor;
    s16 focusActorId;
    u8 unk7A[0x2];
    f32 offsetX;
    f32 offsetY;
    f32 offsetZ;
    u8 eyeTrack;
    u8 unk89[0x3];
    u8 targetTrack;
    u8 unk8D[0x7];
    u32 eyeCursor;
    u32 targetCursor;
    f32 trackSpeed;
    f32 trackTime;
    u8 localEye;
    u8 unkA5[0xB];
    u8 localTarget;
    u8 unkB1[0xF];
    void * request;
} bEffectMotionCameraState;

/* [V] Accessed fields; unaccessed gaps are not assigned semantics. */
typedef struct bEffectStageLightTaskWork {
    s16 frame;
    s16 activeFrame;
    u8 unk4[0x4];
    f32 diffuseRedStep;
    f32 diffuseGreenStep;
    f32 diffuseBlueStep;
    f32 ambientRedStep;
    f32 ambientGreenStep;
    f32 ambientBlueStep;
    f32 directionXStep;
    f32 directionYStep;
    f32 directionZStep;
    f32 diffuseRed;
    f32 diffuseGreen;
    f32 diffuseBlue;
    f32 ambientRed;
    f32 ambientGreen;
    f32 ambientBlue;
    f32 directionX;
    f32 directionY;
    f32 directionZ;
    u8 savedDiffuse;
    u8 unk51[0xB];
    u8 savedAmbient;
    u8 unk5D[0xB];
    u8 savedDirection;
    u8 unk69[0xB];
    f32 defaultDirectionX;
    f32 defaultDirectionY;
    f32 defaultDirectionZ;
    u8 controlType;
    u8 unk81[0x3];
    u32 controlFlags;
    s16 controlSlotId;
    u8 unk8A[0x2];
    u8 controlDirection;
    u8 unk8D[0x23];
    f32 controlDiffuseRed;
    f32 controlDiffuseGreen;
    f32 controlDiffuseBlue;
    f32 controlAmbientRed;
    f32 controlAmbientGreen;
    f32 controlAmbientBlue;
    u8 unkC8[0x1C];
    s32 restorePauseState;
    u32 savedPauseState;
    void * request;
} bEffectStageLightTaskWork;

/* [V] Accessed fields; unaccessed gaps are not assigned semantics. */
typedef struct bEffectPointLightTaskWork {
    s16 frame;
    s16 activeFrame;
    UnkTask * owner;
    void * placementMatrix;
    u8 unkC[0x4];
    f32 redStep;
    f32 greenStep;
    f32 blueStep;
    u8 position;
    u8 unk1D[0xB];
    f32 red;
    f32 green;
    f32 blue;
    f32 unk34;
    f32 unk38;
    u8 controlType;
    u8 unk3D[0x3];
    u32 controlFlags;
    s16 controlSlotId;
    u8 unk46[0x2];
    u8 controlPosition;
    u8 unk49[0x23];
    f32 controlRed;
    f32 controlGreen;
    f32 controlBlue;
    u8 unk78[0xC];
    f32 unk84;
    f32 unk88;
    u8 unk8C[0x1C];
    void * request;
} bEffectPointLightTaskWork;

/* [V] Accessed fields; unaccessed gaps are not assigned semantics. */
typedef struct bEffectActorFadeTaskWork {
    u16 frame;
    u8 unk2[0x2];
    UnkTask * owner;
    f32 fadeInStep;
    f32 fadeOutStep;
    s8 actorIdsAndCount[14];
    u8 unk1E[0x2];
    void * request;
} bEffectActorFadeTaskWork;

/* [V] Accessed fields; unaccessed gaps are not assigned semantics. */
typedef struct bEffectStageFogTaskWork {
    u16 frame;
    u8 unk2[0x6];
    f32 fogScaleStep;
    void * request;
} bEffectStageFogTaskWork;

#endif
