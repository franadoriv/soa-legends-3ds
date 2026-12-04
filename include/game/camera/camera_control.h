#ifndef GAME_CAMERA_CAMERA_CONTROL_H
#define GAME_CAMERA_CAMERA_CONTROL_H

#include "types.h"
#include "game/task.h"
#include "game/math/math3d.h"

/* [V] Layouts follow load/store widths and array strides in 80090DBC-80097B0C.
 * [I] Field names describe views of the binary, not recovered declarations. */
typedef vec3f CameraVec;
typedef vecAngles3 CameraAngles;
typedef struct CameraSegment { CameraVec start, end; } CameraSegment;
typedef struct CameraSample {
    CameraVec position;
    f32 ceiling, floor;
    s16 ceilingValid, floorValid;
    u16 ceilingFlags, floorFlags, unk1C, unk1E;
    u32 object;
} CameraSample;
typedef struct CameraProbe {
    CameraVec position;
    f32 height;
    s16 valid;
    u16 flags, unk14, unk16;
} CameraProbe;
typedef struct CameraContact {
    CameraVec vertices[3];
    u16 flags, unk26;
    u32 object;
    s16 index, polygon, count, pad32;
} CameraContact;
typedef struct CameraSmooth {
    CameraVec position;
    f32 inner, outer;
    CameraVec previous;
} CameraSmooth;
typedef struct CameraSphereDescriptor { CameraVec center; f32 radius; } CameraSphereDescriptor;
typedef struct CameraCapsuleDescriptor { CameraVec start, end; f32 radius; } CameraCapsuleDescriptor;
typedef struct CameraColliderDefinitions {
    CameraSphereDescriptor sphere;
    CameraCapsuleDescriptor capsule;
} CameraColliderDefinitions;
typedef struct CameraCollider CameraCollider;
struct CameraCollider {
    s32 (*callback)(CameraCollider *, CameraCollider *);
    u8 pad4[0xC];
    u16 mask, kind;
    s16 flags, pad16;
    CameraVec *position;
};
typedef struct CameraActor CameraActor;
typedef struct CameraActorParent { u8 pad0[8]; CameraActor *actor; } CameraActorParent;
typedef struct CameraActorCollision { u8 pad0[0x24]; u16 flags, pad26, group, id; } CameraActorCollision;
struct CameraActor {
    u8 pad0[0x38];
    CameraVec position;
    CameraAngles angles;
    u8 pad50[0x64];
    CameraVec offset;
    CameraAngles offsetAngles;
    u8 padCC[0xA0];
    s16 transformed;
    u8 pad16E[0xC];
    u16 id;
    u8 pad17C[0x3C];
    CameraActorCollision *collision;
    u8 pad1BC[0x1C];
    CameraActorParent *parent;
};
typedef struct CameraRender {
    s16 mode, next;
    CameraVec position;
    CameraAngles angles;
    CameraVec scale;
    s32 roll;
    f32 unk2C, unk30, unk34, unk38, unk3C;
} CameraRender;
typedef struct CameraSaved {
    s8 mode;
    u8 flags;
    s16 unk2;
    CameraVec target, offset;
    s32 yaw;
    CameraVec displacement, position;
    CameraAngles angles, basis;
    f32 distance;
    u16 yawOffset, pitch;
    f32 limit;
} CameraSaved;
typedef struct CameraState {
    s16 mode, flags, transition, nextTransition, movement, unkA;
    CameraVec target, previousTarget, lookAt, offset;
    s32 yaw;
    CameraAngles angles;
    CameraVec position, displacement, desired;
    CameraAngles desiredAngles;
    CameraVec moving;
    CameraAngles movingAngles;
    CameraVec forward, up;
    CameraSmooth smooth;
    f32 unkCC, limit, distance;
    s32 yawOffset;
    f32 speed;
    s32 angleStep;
    s16 timer, unkE6;
    u32 actorId;
    UnkTask *actorTask;
    CameraVec center;
    f32 lift;
    s32 pitch, adjustedPitch;
    CameraCollider *collider;
    s32 turn;
    void *positionMotion;
    f32 positionMotionFrame, positionMotionSpeed;
    void *targetMotion;
    f32 targetMotionFrame, targetMotionSpeed;
    CameraCollider *testCollider;
    CameraRender render;
    CameraSaved saved;
    CameraSample samples[10];
} CameraState;
typedef struct CameraParameters {
    s8 mode;
    u8 flags;
    s16 fields;
    CameraVec target, offset, position, displacement;
    CameraAngles angles, basis;
    f32 innerFollowRadius, outerFollowRadius, unk54;
    u16 yawOffset, pitch;
    f32 limit;
    s16 unk60, unk62;
    f32 unk64;
    s16 targetMotionObjectId, targetMotionIndex;
    f32 targetMotionSpeed;
} CameraParameters;
typedef struct SoundDvdFile { u8 command[0x34]; u32 length; u8 pad38[4]; } SoundDvdFile;
typedef void (*SoundDvdCallback)(s32, SoundDvdFile *);
typedef struct BattleSoundLoadState { SoundDvdFile stvFile, battleFile; char stvPath[0x40], battlePath[0x40]; } BattleSoundLoadState;
typedef struct CameraView { u8 pad0[0x10]; CameraVec position; CameraAngles angles; } CameraView;
typedef struct CameraScene { s32 id; u8 pad4[4]; u8 kind; } CameraScene;
typedef struct CameraSettings { u8 pad0[0x84]; u32 flags, options; } CameraSettings;
typedef struct CameraInput {
    u32 buttons, unk4, unk8, unkC;
    u16 left, right;
    s16 axisX, axisY, secondaryX, secondaryY;
} CameraInput;
typedef struct CameraCollisionInfo { u8 pad0[0x10]; void *unk10; u8 pad14[8]; void *unk1C; } CameraCollisionInfo;
typedef struct CameraOrientation { u8 pad0[0x24]; CameraAngles *first; u8 pad28[4]; CameraAngles *second; } CameraOrientation;

extern CameraSettings lbl_80310B3C;
extern CameraView lbl_80311970;
extern CameraRender lbl_8031191C;
extern CameraScene lbl_80311AC0;
extern CameraCollisionInfo lbl_8030E7F0;
extern CameraActor *lbl_80347450;
extern CameraParameters lbl_802E0084;
extern void (*lbl_802E0004[16])(CameraState *);
extern void (*cameraModeInitializers[16])(CameraState *, CameraParameters *);
extern CameraColliderDefinitions lbl_802DFFD8;
extern CameraVec lbl_802B0D60, lbl_802B0D6C;
extern char lbl_802B0D78[], lbl_802B0D8C[], lbl_802B0DB0[];
extern s16 lbl_80346750;
extern s32 lbl_80346C38;
extern s16 lbl_80346C3C;
extern s32 lbl_80346C40;
#pragma section sdata_type ".sdata" ".sbss"
__declspec(section ".sdata") extern CameraVec cameraLookAngleDelta;
extern CameraState lbl_80302F18;
extern BattleSoundLoadState soundBattleEntryLoad;

/* [V] cameraStartTransition loads this 0.5f pool entry; checked at DOL 0x80348BA4. */
__declspec(section ".sdata2") extern const f32 lbl_80348BA4;
/* [V] cameraSetFramingActor loads 0.0f and 1.0f from these DOL pool entries. */
__declspec(section ".sdata2") extern const f32 lbl_80348B58;
__declspec(section ".sdata2") extern const f32 lbl_80348B80;

s32 cameraGetTurnInput(s32);
/* [V] 8011A104 supplies r3=0 and ignores the result of the bare blr. */
void fn_80090EE8(s32);
f32 cameraDistanceSquaredToActorEye(CameraActor *, f32);
void vecAnglesFromPointDelta(CameraAngles *, CameraVec *, CameraVec *);
f32 cameraDistanceBetweenPoints(CameraVec *, CameraVec *);
void cameraSmoothFollow(CameraVec *, CameraSmooth *);
s32 angleEaseToward(s32, s32, f32);
s32 angleApproachEased(s32, s32, s32, s32);
s32 cameraTryLowerToClearFloor(CameraVec *, CameraCollider *);
s32 vecMoveTowardTarget(CameraVec *, CameraVec *, f32, f32);
s32 cameraFindFloorBoundaryEdge(CameraVec *, CameraSegment *, CameraSample *);
s32 cameraIntersectOffsetEdgePlane(CameraVec *, CameraSegment *, CameraVec *, CameraSegment *);
void cameraSampleFloorFollowingRay(s32, CameraVec *, CameraVec *, CameraSample *);
f32 cameraSolveOrbitDistance(CameraAngles *, s32, CameraVec *, CameraState *);
f32 cameraSolveOrbitWithSideAvoidance(CameraAngles *, s32, CameraVec *, CameraState *);
s32 cameraAdjustTurnForColliderSeparation(s32, s32, CameraVec *, CameraState *);
s32 cameraAdjustTurnForFloorAndColliders(u16, s32, CameraVec *, CameraState *);
s32 cameraAdjustTurnTowardClearSide(u16, s32, CameraVec *, CameraState *);
s32 cameraAdjustTurnForFloorAndClearSide(u16, s32, CameraVec *, CameraState *);
void cameraResolveStationaryOrbit(CameraState *);
void cameraResolveOrbitWithColliderTurn(CameraState *);
void cameraUpdateAdjustedPitch(CameraState *);
s16 cameraIsFloorSampleUsable(CameraSample *);
void cameraResolveOrbitWithFloorTurn(CameraState *);
void cameraUpdateMovingFollowCenter(CameraState *);
void camGetGazeTargetPosition(CameraVec *, CameraState *);
s32 cameraGetActorCollisionYaw(void);
void cameraGetPlayerBackwardUp(CameraVec *, CameraVec *);
/* [V] 80095220 requires an actor; each non-null output is fully written.
 * 80095360 leaves both outputs untouched when lbl_80347450 is null. */
void cameraGetActorPose(CameraActor *, CameraVec *, CameraAngles *);
void cameraGetPlayerPose(CameraVec *, CameraAngles *);
void cameraGetCurrentViewPose(CameraVec *, CameraAngles *);
void cameraUpdateFirstPersonLook(CameraState *);
void cameraSetLookInputOverride(CameraVec *, s32);
void cameraInitFirstPersonMode(CameraState *, CameraParameters *);
s32 cameraTryExitFirstPerson(void);
s32 cameraTryEnterFirstPerson(void);
void cameraUpdateFollowMode(CameraState *);
void cameraInitFollowMode(CameraState *, CameraParameters *);
void cameraSetRenderMode7(CameraState *);
/* [V] Initializer registry supplies r3=state, r4=parameters; r4 is ignored. */
void cameraInitRenderMode7(CameraState *, CameraParameters *);
void cameraApplyParameters(CameraState *, CameraParameters *);
void cameraInit(UnkTask *, CameraState *);
void cameraStartTransition(CameraState *, s16, s16);
void cameraUpdateTransition(CameraState *);
void cameraTaskUpdate(UnkTask *);
void cameraSetGridView(s32);
void cameraSetFramingActor(s16, f32, f32);
void cameraSetTrackedActor(s16, f32);
void cameraSetTargetMotion(s16, s16, f32);
void cameraSetPositionMotion(s16, s16, f32);
void cameraSetOuterFollowRadius(f32);
void cameraSetInnerFollowRadius(f32);
void cameraSetPitch(s16);
void cameraSetYawOffset(s16);
void cameraSetCollisionSearchSteps(s16);
void cameraSetCollisionSearchDistances(f32, f32);
void cameraSetDistanceLimit(f32);
void cameraSetOrbitDistance(f32);
void cameraSetAngles(s32, s32, s32);
void cameraSetDisplacement(f32, f32, f32);
void cameraSetPosition(f32, f32, f32);
void cameraSetTargetOffset(f32, f32, f32);
void cameraSetTargetPosition(f32, f32, f32);
void cameraBeginModeRequest(s8);
void cameraRequestSavedState(void);
void cameraCancelModeRequest(void);
void cameraSetPitchAdjustmentDisabled(s8);
void cameraSetInstantTransition(s8);
void cameraSetFirstPersonAllowed(s32);
void cameraRestoreSavedState(CameraState *);
void cameraSaveState(CameraState *);
s32 cameraColliderAcceptKind1(CameraCollider *, CameraCollider *);
s32 angleDiffWrapped16(s32, s32);
s8 cameraGetActiveMode(void);
void cameraRequestTaskStop(void);
s32 cameraCreateTask(void);
void cameraPreserveStateOnInit(void);
void cameraResetTaskState(void);
s32 soundUpdateBattleEntryLoad(void);
void soundStartBattleEntrySampleLoad(void);
void battleResetEntryTransition(void);

/* [V] Return registers checked at calls in this unit (older declarations in
 * other units omit several observed return values). */
s32 scptTskHasControlledActor(CameraActor *);
UnkTask *mldFindTaskById(s32);
s32 collisionFindSegmentTriangleEdgeHitWithFallbackXZ(CameraVec *, CameraVec *, CameraVec *, CameraContact *);
void triangleGetEdgeVertices(CameraSegment *, s32, CameraContact *);
s32 collisionSnapPointToSurface(CameraVec *, CameraContact *);
s32 collisionQueryFloorCeilingSamples(u16, CameraSample *, s32);
s32 collisionProbeSurfaceHeights(u16, CameraProbe *, s32);
CameraCollider *colliderFindOverlapByMask(u16, CameraCollider *);
void colliderUpdateWorldShapes(CameraCollider *);
void colliderListInsert(CameraCollider *);
void colliderDestroy(CameraCollider *);
CameraCollider *colliderCreateSphere(CameraSphereDescriptor *);
CameraCollider *colliderCreateCapsule(CameraCapsuleDescriptor *);
void shapeComputeSeparation(CameraVec *, void *, void *);
s32 cameraCalcRollFromAngles(CameraAngles *, CameraVec *);
s32 cameraCalcLookAtAnglesAndRoll(CameraAngles *, CameraVec *, CameraVec *, CameraVec *);
s32 cameraSubmitRequest(CameraVec *, CameraAngles *, CameraRender *);
CameraOrientation *collisionFindObjectById(u16, u16);
/* [V] Both inputs have an origin followed by a direction (8028FD98). */
f32 fn_8028FD98(CameraSegment *, CameraSegment *, CameraVec *);
f32 fn_80291A5C(f32);
f32 njCos(s32);
f32 njSin(s32);
f32 njTan(s32);
f32 fn_802918DC(f32);
f32 njUnitVector(CameraVec *);
f64 atan2(f64, f64);
f64 fabs(f64);
void njUnitMatrix(matrix4f *);
void njTranslate(matrix4f *, f32, f32, f32);
void njRotateZXY(matrix4f *, s32, s32, s32);
void njCalcPoint(matrix4f *, CameraVec *, CameraVec *);
void njCalcVector(matrix4f *, CameraVec *, CameraVec *);
void njOuterProduct(CameraVec *, CameraVec *, CameraVec *);
void njRotate(matrix4f *, CameraVec *, s32);
void sndLoadBankWithSamples(char *, void *, u32);
s32 DVDOpen(char *, SoundDvdFile *);
s32 DVDClose(SoundDvdFile *);
s32 DVDGetCommandBlockStatus(SoundDvdFile *);
s32 DVDReadAsyncPrio(SoundDvdFile *, void *, s32, s32, SoundDvdCallback, s32);
s32 sprintf(char *, const char *, ...);
void sndQueueMusicSequences(s32, s32, ...);

#ifdef __MWERKS__
typedef char CameraStateSize[sizeof(CameraState) == 0x330 ? 1 : -1];
typedef char BattleSoundLoadStateSize[sizeof(BattleSoundLoadState) == 0xF8 ? 1 : -1];
typedef char CameraSampleSize[sizeof(CameraSample) == 0x24 ? 1 : -1];
typedef char CameraParametersSize[sizeof(CameraParameters) == 0x70 ? 1 : -1];
typedef char CameraRenderSize[sizeof(CameraRender) == 0x40 ? 1 : -1];
#endif

#endif
