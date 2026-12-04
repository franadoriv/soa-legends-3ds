#ifndef GAME_BATTLE_B_EFFECT_TASK_FACTORIES_H
#define GAME_BATTLE_B_EFFECT_TASK_FACTORIES_H

#include "game/battle/b_actor.h"

/* [V] Field widths and extents checked in the complete unit reference.
 * [I] These partial views do not recover historical type declarations. */
typedef struct bEffectSceneControlCopy { u32 words[25]; } bEffectSceneControlCopy;
typedef struct bEffectActionSnapshot {
    bEffectSceneControlCopy sceneControl; bActorVector positions[12]; bActorAngles angles[12];
} bEffectActionSnapshot;
typedef struct bEffectMotionHeaderView { u32 unk0, frameCount; } bEffectMotionHeaderView;
typedef struct bEffectActorView {
    s8 slotId; u8 unk1[5]; s16 actionKind, actionSubtype; u8 unkA[0x52];
    bEffectMotionHeaderView *motion; u8 unk60[8]; f32 motionFrame; u8 unk6C[0x80];
    u32 actionFlags, motionFlags; u8 unkF4[0x48]; bActorVector gridPosition;
    bActorAngles angles; u8 unk154[0x10]; f32 unk164;
    u8 unk168[0x2C]; u32 unk194; u8 unk198[0x70]; f32 unk208;
} bEffectActorView;
typedef struct bEffectActorWorkView {
    bActorModelTemplate modelTemplate; bEffectActorView *actor;
} bEffectActorWorkView;
typedef struct bEffectActionRestoreWork {
    s16 frame, delay; u8 unk4[4]; UnkTask *owner;
} bEffectActionRestoreWork;
typedef struct bEffectBattleControlView {
    u8 unk0[0x48]; u32 flags;
} bEffectBattleControlView;
typedef struct bEffectFlagStateView {
    u8 unk0[8]; u32 flags; u8 unkC[4]; f32 fadeStep, alternateFadeStep;
} bEffectFlagStateView;
typedef struct bEffectStateRootView { bEffectFlagStateView *state; u8 unk4[8]; } bEffectStateRootView;

typedef struct bEffectRequestView {
    s16 actionKind, matchMode, actionSubtype, controlFlags; s32 resourceId; u32 unkC, flags;
    s16 startFrame, endFrame, unk18, unk1A, unk1C, unk1E, unk20, unk22;
    s16 unk24, unk26, unk28, unk2A, unk2C, unk2E, unk30, unk32;
    f32 unk34, unk38, unk3C; s16 unk40, unk42; u8 unk44, unk45;
    u8 unk46[8]; s16 unk4E; u8 unk50[0xF6]; s16 unk146;
    f32 unk148, unk14C, unk150, unk154, unk158, unk15C;
} bEffectRequestView;

typedef struct bEffectCommandEntryView {
    u8 unk0[0xC]; bEffectRequestView *request;
} bEffectCommandEntryView;

typedef struct bEffectContextView {
    u8 unk0[0x6C]; u32 flags; u8 unk70[0x154]; s32 activeTaskCount;
    s16 restoreFrame, restoreTriggerFrame; u32 restoreFlags;
} bEffectContextView;

typedef struct bEffectResourceWork {
    bActorModelTemplate modelTemplate; void *work; u8 unk50[8];
} bEffectResourceWork;

typedef struct bEffectOwnerFirstRequestWork {
    UnkTask *owner;
    u8 unk4[0x4];
    bEffectRequestView *request;
} bEffectOwnerFirstRequestWork;
typedef char bEffectOwnerFirstRequestWork_size[sizeof(bEffectOwnerFirstRequestWork) == 0xC ? 1 : -1];

typedef struct bEffectSystemCamera2Work {
    u8 unk0[0x78];
    UnkTask *owner;
    u8 unk7C[0x38];
    bEffectRequestView *request;
} bEffectSystemCamera2Work;
typedef char bEffectSystemCamera2Work_size[sizeof(bEffectSystemCamera2Work) == 0xB8 ? 1 : -1];

typedef struct bEffectOwnerRequestWork24 {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x18];
    bEffectRequestView *request;
} bEffectOwnerRequestWork24;
typedef char bEffectOwnerRequestWork24_size[sizeof(bEffectOwnerRequestWork24) == 0x24 ? 1 : -1];

typedef struct bEffectOwnerRequestWork40 {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x34];
    bEffectRequestView *request;
} bEffectOwnerRequestWork40;
typedef char bEffectOwnerRequestWork40_size[sizeof(bEffectOwnerRequestWork40) == 0x40 ? 1 : -1];

typedef struct bEffectHighShadowWork {
    u8 unk0[0x8];
    UnkTask *owner;
    u8 unkC[0x2C];
    bEffectRequestView *request;
} bEffectHighShadowWork;
typedef char bEffectHighShadowWork_size[sizeof(bEffectHighShadowWork) == 0x3C ? 1 : -1];

typedef struct bEffectStageLight2Work {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0xE8];
    bEffectRequestView *request;
} bEffectStageLight2Work;
typedef char bEffectStageLight2Work_size[sizeof(bEffectStageLight2Work) == 0xF4 ? 1 : -1];

typedef struct bEffectMagicArrangement2Work {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x9C];
    bEffectRequestView *request;
} bEffectMagicArrangement2Work;
typedef char bEffectMagicArrangement2Work_size[sizeof(bEffectMagicArrangement2Work) == 0xA8 ? 1 : -1];

typedef struct bEffectCrewActionWork {
    u8 unk0[0x30];
    UnkTask *owner;
    bEffectRequestView *request;
} bEffectCrewActionWork;
typedef char bEffectCrewActionWork_size[sizeof(bEffectCrewActionWork) == 0x38 ? 1 : -1];

typedef struct bEffectOwnerRequestWork14 {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x8];
    bEffectRequestView *request;
} bEffectOwnerRequestWork14;
typedef char bEffectOwnerRequestWork14_size[sizeof(bEffectOwnerRequestWork14) == 0x14 ? 1 : -1];

typedef struct bEffectCombinedActorArrangementWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x44];
    bEffectRequestView *request;
} bEffectCombinedActorArrangementWork;
typedef char bEffectCombinedActorArrangementWork_size[sizeof(bEffectCombinedActorArrangementWork) == 0x50 ? 1 : -1];

typedef struct bEffectOwnerRequestWork10 {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x4];
    bEffectRequestView *request;
} bEffectOwnerRequestWork10;
typedef char bEffectOwnerRequestWork10_size[sizeof(bEffectOwnerRequestWork10) == 0x10 ? 1 : -1];

typedef struct bEffectEnvironmentTextureFadeWork {
    u8 unk0[0x50];
    UnkTask *owner;
    bEffectRequestView *request;
} bEffectEnvironmentTextureFadeWork;
typedef char bEffectEnvironmentTextureFadeWork_size[sizeof(bEffectEnvironmentTextureFadeWork) == 0x58 ? 1 : -1];

typedef struct bEffectCameraEffectWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x1C];
    bEffectRequestView *request;
} bEffectCameraEffectWork;
typedef char bEffectCameraEffectWork_size[sizeof(bEffectCameraEffectWork) == 0x28 ? 1 : -1];

typedef struct bEffectRumbleWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x30];
    bEffectRequestView *request;
} bEffectRumbleWork;
typedef char bEffectRumbleWork_size[sizeof(bEffectRumbleWork) == 0x3C ? 1 : -1];

typedef struct bEffectOwnerRequestWork0C {
    u8 unk0[0x4];
    UnkTask *owner;
    bEffectRequestView *request;
} bEffectOwnerRequestWork0C;
typedef char bEffectOwnerRequestWork0C_size[sizeof(bEffectOwnerRequestWork0C) == 0xC ? 1 : -1];

typedef struct bEffectMagicArrangementWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x88];
    bEffectRequestView *request;
} bEffectMagicArrangementWork;
typedef char bEffectMagicArrangementWork_size[sizeof(bEffectMagicArrangementWork) == 0x94 ? 1 : -1];

typedef struct bEffectOffsetMoveWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0xC];
    bEffectRequestView *request;
} bEffectOffsetMoveWork;
typedef char bEffectOffsetMoveWork_size[sizeof(bEffectOffsetMoveWork) == 0x18 ? 1 : -1];

typedef struct bEffectOwnerAt8RequestWork10 {
    u8 unk0[0x8];
    UnkTask *owner;
    bEffectRequestView *request;
} bEffectOwnerAt8RequestWork10;
typedef char bEffectOwnerAt8RequestWork10_size[sizeof(bEffectOwnerAt8RequestWork10) == 0x10 ? 1 : -1];

typedef struct bEffectConeCollisionWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x3C];
    bEffectRequestView *request;
} bEffectConeCollisionWork;
typedef char bEffectConeCollisionWork_size[sizeof(bEffectConeCollisionWork) == 0x48 ? 1 : -1];

typedef struct bEffectModelBindWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x1C];
    bEffectRequestView *request;
    u8 unk28[0x4];
} bEffectModelBindWork;
typedef char bEffectModelBindWork_size[sizeof(bEffectModelBindWork) == 0x2C ? 1 : -1];

typedef struct bEffectActorPressWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x40];
    bEffectRequestView *request;
} bEffectActorPressWork;
typedef char bEffectActorPressWork_size[sizeof(bEffectActorPressWork) == 0x4C ? 1 : -1];

typedef struct bEffectRangePauseWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x8];
    bEffectRequestView *request;
    u8 unk14[0x24];
} bEffectRangePauseWork;
typedef char bEffectRangePauseWork_size[sizeof(bEffectRangePauseWork) == 0x38 ? 1 : -1];

typedef struct bEffectSystemCameraWork {
    u8 unk0[0x74];
    UnkTask *owner;
    u8 unk78[0x100];
    bEffectRequestView *request;
} bEffectSystemCameraWork;
typedef char bEffectSystemCameraWork_size[sizeof(bEffectSystemCameraWork) == 0x17C ? 1 : -1];

typedef struct bEffectRangeHitWork {
    u8 unk0[0x18];
    UnkTask *owner;
    u8 unk1C[0x4];
    bEffectRequestView *request;
} bEffectRangeHitWork;
typedef char bEffectRangeHitWork_size[sizeof(bEffectRangeHitWork) == 0x24 ? 1 : -1];

typedef struct bEffectOwnerRequestWork30 {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x24];
    bEffectRequestView *request;
} bEffectOwnerRequestWork30;
typedef char bEffectOwnerRequestWork30_size[sizeof(bEffectOwnerRequestWork30) == 0x30 ? 1 : -1];

typedef struct bEffectActorArrangementWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x24];
    bEffectRequestView *request;
    u8 unk30[0x4];
} bEffectActorArrangementWork;
typedef char bEffectActorArrangementWork_size[sizeof(bEffectActorArrangementWork) == 0x34 ? 1 : -1];

typedef struct bEffectStageLightWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0xE4];
    bEffectRequestView *request;
} bEffectStageLightWork;
typedef char bEffectStageLightWork_size[sizeof(bEffectStageLightWork) == 0xF0 ? 1 : -1];

typedef struct bEffectPointLightWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0xA0];
    bEffectRequestView *request;
} bEffectPointLightWork;
typedef char bEffectPointLightWork_size[sizeof(bEffectPointLightWork) == 0xAC ? 1 : -1];

typedef struct bEffectPutModelMinusWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x60];
    bEffectRequestView *request;
    u8 unk6C[0x4];
} bEffectPutModelMinusWork;
typedef char bEffectPutModelMinusWork_size[sizeof(bEffectPutModelMinusWork) == 0x70 ? 1 : -1];

typedef struct bEffectDuplicateMotionWork {
    u8 unk0[0x10];
    UnkTask *owner;
    bEffectRequestView *request;
} bEffectDuplicateMotionWork;
typedef char bEffectDuplicateMotionWork_size[sizeof(bEffectDuplicateMotionWork) == 0x18 ? 1 : -1];

typedef struct bEffectUpSmokeDxWork {
    u8 unk0[0x8];
    UnkTask *owner;
    u8 unkC[0x4];
    bEffectRequestView *request;
} bEffectUpSmokeDxWork;
typedef char bEffectUpSmokeDxWork_size[sizeof(bEffectUpSmokeDxWork) == 0x14 ? 1 : -1];

typedef struct bEffectOwnerRequestWork6C {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x60];
    bEffectRequestView *request;
} bEffectOwnerRequestWork6C;
typedef char bEffectOwnerRequestWork6C_size[sizeof(bEffectOwnerRequestWork6C) == 0x6C ? 1 : -1];

typedef struct bEffectBoundMotionWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x2C];
    bEffectRequestView *request;
    u8 unk38[0x4];
} bEffectBoundMotionWork;
typedef char bEffectBoundMotionWork_size[sizeof(bEffectBoundMotionWork) == 0x3C ? 1 : -1];

typedef struct bEffectUpSmokeExWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x84];
    bEffectRequestView *request;
} bEffectUpSmokeExWork;
typedef char bEffectUpSmokeExWork_size[sizeof(bEffectUpSmokeExWork) == 0x90 ? 1 : -1];

typedef struct bEffectTextureChangeWork {
    UnkTask *owner;
    bEffectRequestView *request;
} bEffectTextureChangeWork;
typedef char bEffectTextureChangeWork_size[sizeof(bEffectTextureChangeWork) == 0x8 ? 1 : -1];

typedef struct bEffectPolygonWallWork {
    u8 unk0[0x8];
    UnkTask *owner;
    u8 unkC[0x44];
    bEffectRequestView *request;
} bEffectPolygonWallWork;
typedef char bEffectPolygonWallWork_size[sizeof(bEffectPolygonWallWork) == 0x54 ? 1 : -1];

typedef struct bEffectTargetSpriteWork {
    u8 unk0[0x8];
    UnkTask *owner;
    u8 unkC[0x28];
    bEffectRequestView *request;
} bEffectTargetSpriteWork;
typedef char bEffectTargetSpriteWork_size[sizeof(bEffectTargetSpriteWork) == 0x38 ? 1 : -1];

typedef struct bEffectMotionCameraWork {
    u8 unk0[0x70];
    UnkTask *owner;
    u8 unk74[0x4C];
    bEffectRequestView *request;
} bEffectMotionCameraWork;
typedef char bEffectMotionCameraWork_size[sizeof(bEffectMotionCameraWork) == 0xC4 ? 1 : -1];

s32 bEffectStartReviveStop(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartAllFadeOut(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartSystemCamera2(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartExternalActor(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartScreenEffect(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartHighShadow(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartPutModelMinus(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartDuplicateMotion(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartStageLight2(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartMagicArrangement2(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartCrewAction(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartPartsSwitch(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartCombinedActorArrangement(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartUpSmokeDx(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartCallActor(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartPutModelSpecial(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartActorUv(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartMotionBindPlus(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartEnvironmentTextureFade(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartMotionBind(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartCameraEffect(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartRumble(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartSpecialIdle(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartDragonMove(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartStream(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartMagicArrangement(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartOffsetMove(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartRangeFade(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartSoundEffect(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartDebugFrame(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartParticleSprite(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartConeCollision(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartIconControl(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartModelBind(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartActorPress(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartRangePause(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartThunder(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartPutModel(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartUpSmokeEx(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartTextureChange(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartPolygonWall(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartActorColor(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartTargetSprite(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartSystemCamera(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartRangeHit(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartCallEffect(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartAllHit(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartActorArrangement(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartActorFade(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartStageColor(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartMotionCamera(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartStageLight(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartPauseEx(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartPause(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartPointLight(bEffectCommandEntryView *, UnkTask *);
UnkTask *bEffectCreateTask(UnkTaskCallback);
UnkTask *bEffectCreateCountedTask(UnkTaskCallback);

void bEffectBeginActionSnapshot(UnkTask *);
void bEffectActionRestoreTask(UnkTask *);
void bEffectRestoreActionSnapshot(void);
s32 bEffectCheckRestoreAbort(bEffectRequestView *, u8 *);
void bEffectResetStageFade(void);
s32 mldBuildFileNameFromId(s32, char *);

typedef struct bEffectRequestCopy18 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
} bEffectRequestCopy18;
typedef struct bEffectRequestCopy1C {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
} bEffectRequestCopy1C;
typedef struct bEffectRequestCopy28 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
} bEffectRequestCopy28;
typedef struct bEffectRequestCopy38 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
} bEffectRequestCopy38;
typedef struct bEffectRequestCopy50 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
} bEffectRequestCopy50;
typedef struct bEffectRequestCopy7C {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
    u32 unk50[0xB];
} bEffectRequestCopy7C;
typedef struct bEffectRequestCopy90 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
    u32 unk50[0x10];
} bEffectRequestCopy90;
typedef struct bEffectRequestCopy11C {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
    u32 unk50[0x33];
} bEffectRequestCopy11C;
typedef struct bEffectRequestCopy164 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
    u32 unk50[0x45];
} bEffectRequestCopy164;
typedef struct bEffectRequestCopy174 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
    u32 unk50[0x49];
} bEffectRequestCopy174;
typedef struct bEffectRequestCopy1A0 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
    u32 unk50[0x54];
} bEffectRequestCopy1A0;
typedef struct bEffectRequestCopy1A8 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
    u32 unk50[0x56];
} bEffectRequestCopy1A8;

typedef struct bEffectTextureCopyModelWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0xC];
    bActorModelTemplate modelTemplate;
    bEffectRequestView *request;
} bEffectTextureCopyModelWork;
typedef char bEffectTextureCopyModelWork_size[sizeof(bEffectTextureCopyModelWork) == 0x64 ? 1 : -1];
s32 bEffectStartTextureCopyModel(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectScreenBlurWork {
    bActorModelTemplate modelTemplate;
    u8 unk4C[0x8];
    UnkTask *owner;
    u8 unk58[0x5C];
    bEffectRequestView *request;
} bEffectScreenBlurWork;
typedef char bEffectScreenBlurWork_size[sizeof(bEffectScreenBlurWork) == 0xB8 ? 1 : -1];
s32 bEffectStartScreenBlur(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectMotionPause2Work {
    u8 unk0[0x4];
    UnkTask *owner;
    bActorModelTemplate modelTemplate;
    bEffectRequestCopy18 requestCopy;
} bEffectMotionPause2Work;
typedef char bEffectMotionPause2Work_size[sizeof(bEffectMotionPause2Work) == 0x6C ? 1 : -1];
s32 bEffectStartMotionPause2(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectTextureScreenExWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0xC];
    bEffectRequestView *request;
} bEffectTextureScreenExWork;
typedef char bEffectTextureScreenExWork_size[sizeof(bEffectTextureScreenExWork) == 0x18 ? 1 : -1];
s32 bEffectStartTextureScreenEx(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectScreenZoomWork {
    u8 unk0[0x8];
    UnkTask *owner;
    bEffectRequestView *request;
} bEffectScreenZoomWork;
typedef char bEffectScreenZoomWork_size[sizeof(bEffectScreenZoomWork) == 0x10 ? 1 : -1];
s32 bEffectStartScreenZoom(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectScreenCaptureWork {
    bActorModelTemplate modelTemplate;
    u8 unk4C[0x8];
    UnkTask *owner;
    u8 unk58[0x34];
    bEffectRequestView *request;
} bEffectScreenCaptureWork;
typedef char bEffectScreenCaptureWork_size[sizeof(bEffectScreenCaptureWork) == 0x90 ? 1 : -1];
s32 bEffectStartScreenCapture(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectTargetModelWork {
    u8 unk0[0x8];
    UnkTask *owner;
    u8 unkC[0x4];
    bEffectRequestCopy7C requestCopy;
} bEffectTargetModelWork;
typedef char bEffectTargetModelWork_size[sizeof(bEffectTargetModelWork) == 0x8C ? 1 : -1];
s32 bEffectStartTargetModel(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectFadeModelWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x14];
    bEffectRequestCopy90 requestCopy;
} bEffectFadeModelWork;
typedef char bEffectFadeModelWork_size[sizeof(bEffectFadeModelWork) == 0xAC ? 1 : -1];
s32 bEffectStartFadeModel(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectActorShadowWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x10];
    bEffectRequestView *request;
} bEffectActorShadowWork;
typedef char bEffectActorShadowWork_size[sizeof(bEffectActorShadowWork) == 0x1C ? 1 : -1];
s32 bEffectStartActorShadow(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectTextureScreenWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0xC];
    bEffectRequestView *request;
    u8 unk18[0x4];
} bEffectTextureScreenWork;
typedef char bEffectTextureScreenWork_size[sizeof(bEffectTextureScreenWork) == 0x1C ? 1 : -1];
s32 bEffectStartTextureScreen(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectSetCommandWork {
    u8 unk0[0x8];
    UnkTask *owner;
    u8 unkC[0x4];
    bEffectRequestCopy1C requestCopy;
} bEffectSetCommandWork;
typedef char bEffectSetCommandWork_size[sizeof(bEffectSetCommandWork) == 0x2C ? 1 : -1];
s32 bEffectStartSetCommand(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectSparkWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x20];
    bEffectRequestCopy164 requestCopy;
} bEffectSparkWork;
typedef char bEffectSparkWork_size[sizeof(bEffectSparkWork) == 0x18C ? 1 : -1];
s32 bEffectStartSpark(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectFaceChangeWork {
    u8 unk0[0x4];
    UnkTask *owner;
    bEffectRequestCopy11C requestCopy;
} bEffectFaceChangeWork;
typedef char bEffectFaceChangeWork_size[sizeof(bEffectFaceChangeWork) == 0x124 ? 1 : -1];
s32 bEffectStartFaceChange(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectActorBreakWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0xC];
    bEffectRequestView *request;
} bEffectActorBreakWork;
typedef char bEffectActorBreakWork_size[sizeof(bEffectActorBreakWork) == 0x18 ? 1 : -1];
s32 bEffectStartActorBreak(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectHandModelWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x14];
    bEffectRequestView *request;
} bEffectHandModelWork;
typedef char bEffectHandModelWork_size[sizeof(bEffectHandModelWork) == 0x20 ? 1 : -1];
s32 bEffectStartHandModel(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectHitWeaponWork {
    u8 unk0[0x8];
    UnkTask *owner;
    u8 unkC[0x20];
    bEffectRequestCopy174 requestCopy;
} bEffectHitWeaponWork;
typedef char bEffectHitWeaponWork_size[sizeof(bEffectHitWeaponWork) == 0x1A0 ? 1 : -1];
s32 bEffectStartHitWeapon(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectMoveModelWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x14];
    bEffectRequestCopy1A0 requestCopy;
    u8 unk1BC[0x4];
} bEffectMoveModelWork;
typedef char bEffectMoveModelWork_size[sizeof(bEffectMoveModelWork) == 0x1C0 ? 1 : -1];
s32 bEffectStartMoveModel(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectCollisionBoxWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x1C];
    bEffectRequestCopy38 requestCopy;
} bEffectCollisionBoxWork;
typedef char bEffectCollisionBoxWork_size[sizeof(bEffectCollisionBoxWork) == 0x5C ? 1 : -1];
s32 bEffectStartCollisionBox(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectStageFadeWork {
    u8 unk0[0x4];
    bEffectRequestCopy28 requestCopy;
} bEffectStageFadeWork;
typedef char bEffectStageFadeWork_size[sizeof(bEffectStageFadeWork) == 0x2C ? 1 : -1];
s32 bEffectStartStageFade(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectWeaponControlWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0xC];
    bEffectRequestCopy28 requestCopy;
} bEffectWeaponControlWork;
typedef char bEffectWeaponControlWork_size[sizeof(bEffectWeaponControlWork) == 0x3C ? 1 : -1];
s32 bEffectStartWeaponControl(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectMotionPauseWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x4C];
    bEffectRequestCopy18 requestCopy;
} bEffectMotionPauseWork;
typedef char bEffectMotionPauseWork_size[sizeof(bEffectMotionPauseWork) == 0x6C ? 1 : -1];
s32 bEffectStartMotionPause(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectTrailRibbonWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x18];
    bEffectRequestCopy50 requestCopy;
} bEffectTrailRibbonWork;
typedef char bEffectTrailRibbonWork_size[sizeof(bEffectTrailRibbonWork) == 0x70 ? 1 : -1];
s32 bEffectStartTrailRibbon(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectPutModelExWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x14];
    bEffectRequestCopy1A8 requestCopy;
} bEffectPutModelExWork;
typedef char bEffectPutModelExWork_size[sizeof(bEffectPutModelExWork) == 0x1C4 ? 1 : -1];
s32 bEffectStartPutModelEx(bEffectCommandEntryView *, UnkTask *);

typedef struct bEffectRequestCopy44 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
} bEffectRequestCopy44;
typedef struct bEffectRequestCopy4C {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
} bEffectRequestCopy4C;
typedef struct bEffectRequestCopy58 {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
    u32 unk50[0x2];
} bEffectRequestCopy58;
typedef struct bEffectRequestCopy15C {
    s16 actionKind;
    s16 matchMode;
    s16 actionSubtype;
    s16 controlFlags;
    s16 unk8;
    s16 unkA;
    s16 unkC;
    s16 unkE;
    s16 unk10;
    s16 unk12;
    s16 startFrame;
    s16 endFrame;
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    s16 unk24;
    s16 unk26;
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    s16 unk2E;
    s16 unk30;
    s16 unk32;
    s16 unk34;
    s16 unk36;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    s16 unk3E;
    s16 unk40;
    s16 unk42;
    s16 unk44;
    s16 unk46;
    s16 unk48;
    s16 unk4A;
    s16 unk4C;
    s16 unk4E;
    u32 unk50[0x43];
} bEffectRequestCopy15C;

typedef struct bEffectUpSmokeWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x18];
    bEffectRequestCopy4C requestCopy;
} bEffectUpSmokeWork;
typedef char bEffectUpSmokeWork_size[sizeof(bEffectUpSmokeWork) == 0x6C ? 1 : -1];

typedef struct bEffectUpCircleWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x8];
    bEffectRequestCopy44 requestCopy;
} bEffectUpCircleWork;
typedef char bEffectUpCircleWork_size[sizeof(bEffectUpCircleWork) == 0x54 ? 1 : -1];

typedef struct bEffectUpCircleExWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x1C];
    bEffectRequestCopy58 requestCopy;
} bEffectUpCircleExWork;
typedef char bEffectUpCircleExWork_size[sizeof(bEffectUpCircleExWork) == 0x7C ? 1 : -1];

typedef struct bEffectSmokeWork {
    s16 startFrame;
    s16 endFrame;
    u8 unk4[0x4];
    UnkTask *owner;
    u8 unkC[0x1C];
    bEffectRequestCopy15C requestCopy;
} bEffectSmokeWork;
typedef char bEffectSmokeWork_size[sizeof(bEffectSmokeWork) == 0x184 ? 1 : -1];

typedef struct bEffectCopyModelWork {
    u8 unk0[0x4];
    UnkTask *owner;
    u8 unk8[0x8];
    s16 startFrame;
    s16 endFrame;
    u8 unk14[0x4C];
    bEffectRequestView *request;
} bEffectCopyModelWork;
typedef char bEffectCopyModelWork_size[sizeof(bEffectCopyModelWork) == 0x64 ? 1 : -1];

typedef struct bEffectRequestCopy30 { u32 words[12]; } bEffectRequestCopy30;

typedef struct bEffectItemModelWork {
    u8 unk0[0x8];
    UnkTask *owner;
    u8 unkC[0xC];
    bEffectRequestCopy30 requestCopy;
    u8 unk48[0x8];
} bEffectItemModelWork;
typedef char bEffectItemModelWork_size[sizeof(bEffectItemModelWork) == 0x50 ? 1 : -1];
typedef struct bEffectRandomizedUpSmokeWork {
    s16 unk0, startFrame, endFrame; u8 unk6[2]; f32 unk8, unkC;
    s16 selector, unk12; bActorVector scale; u8 unk20[4]; UnkTask *owner;
    u8 unk28[8]; f32 unk30, angle; u8 unk38[8]; bEffectRequestView *request;
} bEffectRandomizedUpSmokeWork;
typedef char bEffectRandomizedUpSmokeWork_size[sizeof(bEffectRandomizedUpSmokeWork) == 0x44 ? 1 : -1];
s32 bEffectStartUpSmoke(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartUpCircle(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartUpCircleEx(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartSmoke(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartCopyModel(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartItemModel(bEffectCommandEntryView *, UnkTask *);
s32 bEffectStartRandomizedUpSmoke(bEffectCommandEntryView *, UnkTask *);
s32 bEffectIgnoreFlareWingCommand(void);

#endif
