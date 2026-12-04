#ifndef GAME_BATTLE_B_CAMERA_CONTROL_H
#define GAME_BATTLE_B_CAMERA_CONTROL_H

#include "game/task.h"

/* [V] These partial layouts follow the loads/stores in 80011160-80014784.
 * [I] Offset names do not establish original types or semantic field names. */
typedef struct bCameraVector {
    f32 x, y, z;
} bCameraVector;

typedef struct bCameraAngles {
    s32 pitch, yaw, roll;
} bCameraAngles;

typedef struct bCameraActorView {
    s8 slotId;
    u8 unk1[5];
    s16 actionKind, actionSubtype;
    u8 unkA[0x46];
    u32 flags;
    u8 unk54[0x98];
    u32 motionFlags, runtimeFlags;
    u8 unkF4[0x48];
    bCameraVector storedPosition;
    u8 unk148[0x14];
    f32 modelHeight, unk160, alphaDelta;
    u8 unk168[0x84];
    u32 unk1EC;
} bCameraActorView;

typedef struct bCameraResourceView {
    u8 unk0[0xC];
    char fileName[0x24];
    void *commandData;
} bCameraResourceView;

typedef struct bCameraActorWorkView {
    u8 unk0[0x10];
    bCameraResourceView *modelResource;
    u8 unk14[8];
    bCameraVector position;
    u8 unk28[0x24];
    bCameraActorView *actor;
} bCameraActorWorkView;

typedef struct bCameraModeState {
    s8 mode, previousMode;
    s16 primaryActorId, secondaryActorId;
    u8 unk6[2];
    f32 orbitYawDegrees, radiusOrSpeed, heightOffset;
    bCameraVector eyeStep, targetStep;
    s16 frameCounter;
    s8 resultActorId, actionCategory;
    s16 step;
    u8 unk32[2];
    u32 orbitFlags;
} bCameraModeState;

typedef struct bCameraDefaultWork {
    u8 unk0[0x20];
    bCameraVector position;
    bCameraAngles angles;
    bCameraVector target, blendPosition, blendTarget;
    u8 unk5C[0xC];
    u32 flags;
    bCameraModeState *modeState;
} bCameraDefaultWork;

typedef struct bVectorKey {
    u32 frame;
    bCameraVector value;
} bVectorKey;

typedef struct bVectorKeyStream {
    bVectorKey *keys;
    u32 unk4, keyCount;
} bVectorKeyStream;

typedef struct bVectorKeySource {
    bVectorKeyStream *stream;
    u32 duration;
} bVectorKeySource;

typedef struct bVectorKeyTrack {
    bVectorKeySource *firstSource, *secondSource;
    u32 duration, firstCursor, secondCursor;
    f32 speed, time;
    bCameraVector firstValue, secondValue;
} bVectorKeyTrack;

void bCameraClearActorFadeOutsideList(const s8 *);
void bCameraUpdateActorProximityFade(s8, s8, s8);
void bCameraApplyActorProximityFade(s8, s8);
void bCameraResetActorFades(s8);
s32 bCameraResetActorFadeById(s16, s8);
f32 bCameraCalcActorGroupBounds(bCameraVector *, f32 *, f32 *, s8);
f32 bCameraScoreActorSightlineClearance(bCameraVector *, s16, bCameraVector *, s8 *);
s32 bCameraMeasureSightlineActorDistance(bCameraVector *, bCameraVector *, f32 *, bCameraVector *);
s32 trackAdvanceVec3Keyframes(bVectorKeyTrack *);
s32 bTrackAdvanceVec3Pair(bVectorKeyTrack *);
s32 bCameraCalcBoundaryFade(bCameraVector *, f32 *, u8);
void bCameraSetNonzeroRotationOffsets(const bCameraVector *);
void bCameraSetNonzeroPositionOffsets(const bCameraVector *);
void bCameraGetAngles(bCameraAngles *);
void bCameraGetTarget(bCameraVector *);
void bCameraGetPosition(bCameraVector *);
s8 bCameraGetBattlePhaseMode(void);
void bCameraUpdateTurnEndStatusPhase(UnkTask *);
void bCameraUpdateRequestedActor(UnkTask *);
s32 bActorHasLargeFootprint(s8);
void bCameraUpdateActiveAction(UnkTask *);
void bCameraPlaceElevatedOrbit(bCameraVector *, bCameraVector *, bCameraAngles *, f32, f32);
f32 bCameraGetStoredActorGroupFraming(bCameraVector *, f32 *);
f32 bCameraGetActorGroupFraming(bCameraVector *, f32 *);
void bCameraDefaultTask(UnkTask *);
void bCameraUpdateModeHistory(s8, s8);
void bCameraUpdateAmbientOrbit(UnkTask *);
void bCameraFocusNextQueuedActor(UnkTask *);
void bCameraUpdateGroupFraming(UnkTask *);

#endif
