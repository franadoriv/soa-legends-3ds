#include "game/field/fld_player.h"
#include "game/memory.h"
#include "game/system/mem_string.h"
#ifdef PORT_GUEST
#include "port_first_person.h"
#define FIRST_PERSON_WALKS portFirstPersonWalks()
#else
#define FIRST_PERSON_WALKS 0
#endif

#pragma dont_inline on

/* [V] Complete bodies and owned data were checked against the reference.
 * Numeric table selectors use integer fields; no original bytes are embedded.
 * The faithful link retains assembly until every residual below matches. */
typedef fldPlayerVector Vec;
typedef fldPlayerAngles Angles;
typedef fldPlayerPose Pose;
typedef fldPlayerGroundContact Ground;
typedef fldPlayerCollider Sensor;
typedef fldPlayerWork Work;
typedef fldPlayerTask Task;
typedef fldPlayerFootstepDefinition Step;
typedef struct fldPlayerInput { u32 unk0,unk4,pressedButtons; u8 unkC[8]; s16 stickX,stickY; } fldPlayerInput;
typedef struct fldPlayerPlacementRequest { s32 mode; u32 groundObjectId; Vec position,anglesDegrees; } fldPlayerPlacementRequest;
typedef struct fldPlayerCharacterParameters { Vec groundProbeOffsets[3]; u8 unk24[8]; f32 eyeHeight; u32 unk30;
    u8 actionBoxDefinition[0x60]; f32 walkSpeed,jogSpeed,runSpeed,motionSpeedScale; } fldPlayerCharacterParameters;

extern Work *lbl_80347450;
extern UnkTask *lbl_80347454;
extern void *lbl_803473FC;
extern u32 lbl_80347400;
extern s32 lbl_803473EC,lbl_80347404,lbl_80347408,lbl_8034743C,lbl_80347440,lbl_80347444,lbl_80347448;
extern s32 lbl_80347464,lbl_80347504,lbl_80347508,lbl_80347530,lbl_8034753C,lbl_803475B0;
extern u16 lbl_8034740E,lbl_80347478;
extern f32 lbl_80347410,lbl_80347420,lbl_80347424,lbl_80347428,lbl_8034742C,lbl_80347430,lbl_80347434,lbl_80347438;
extern f32 lbl_80347480,lbl_80347484,lbl_80347488;
extern s32 lbl_8034747C,lbl_80346E80;
extern Sensor *lbl_80347414,*lbl_80347418,*lbl_8034741C,*lbl_8034744C;
extern fldPlayerCharacterParameters lbl_802E54B0[];
extern Vec lbl_8030A338[3],lbl_8030A35C[3];
extern fldPlayerPlacementRequest lbl_8030A380;
extern struct { u8 unk0[0x38]; Vec position; Angles angles; u8 unk50[0xC70]; } lbl_8030A794;
extern struct { u8 unk0[0x10]; void *firstShape; u8 unk14[8]; void *secondShape; u32 unk20; } lbl_8030E7F0;
extern struct { u8 unk0[0x80]; Vec directionPosition; u8 unk8C[0x154]; } lbl_8030E830;
extern struct { u8 unk0[0x10]; s8 playerCharacterIndex; u8 unk11[0x10F]; } lbl_80310A1C;
extern struct { u8 unk0[0x84]; u32 flags,interactionFlags; u8 unk8C[0xCCC]; } lbl_80310B3C;
extern fldActorCameraParameters lbl_8031191C;
extern struct { u8 unk0[0x20]; s32 yaw; u8 unk24[0x34]; } lbl_80311970;
extern fldPlayerInput *lbl_80311A60[6];
extern struct { s32 number,mapNumber; s8 part; u8 unk9[0xB]; } lbl_80311AC0;

extern void colliderListRemove(void *),colliderUpdateWorldShapes(void *);
extern Sensor *colliderCreateBox(void *);
extern Sensor *collisionFindFirstHit(Sensor *),*colliderFindNextHit(Sensor *,Sensor *);
extern s32 collisionSnapPointToSurface(Vec *,Ground *);
extern void collisionCarryContactPoint(Vec *,Vec *,Ground *);
extern f32 njScalor(Vec *),njUnitVector(Vec *),fn_80290008(Vec *,Vec *);
extern f64 atan2(f64,f64),__fabs(f64);
extern void njUnitMatrix(void *),njRotateXYZ(void *,s32,s32,s32),njRotateY(void *,s32);
extern void njCalcPoint(void *,Vec *,Vec *),njCalcVector(void *,Vec *,Pose *),njScale(void *,f32,f32,f32);
extern s32 vecAngleBetweenPointsXZ(Vec *,Vec *),vecAngleBetweenPointsYZ(Vec *,Vec *);
extern void shapeComputeSeparation(Vec *,void *,void *);
extern Task *mldFindTaskById(u32);
extern void scptTskReleaseActor(Work *),actorChangeMotionByIndex(s32,Work *),scptTskInit(UnkTask *);
extern void scptTskSetActorCallback(Work *,s32,void (*)(Task *,Work *));
extern void debugPrintf(const char *,...);
extern void taskMarkForRemoval(UnkTask *);
extern s32 fldPlayerClassifyLadderApproach(Vec *,Angles *,Vec *),scptTestActorEventCondition(u32);
extern void scptStartActorEvent(u32);
extern s8 cameraGetActiveMode(void);
extern void collisionContactInit(u32,u32,Ground *);
extern Ground *collisionContactCreate(u32,u32,s32);
extern void sndPlaySequence(s32,s32,s32);
extern UnkTask *fldCreateObjectTask(UnkTask *,UnkTaskCallback);
extern void actorDrawMotionBlend(Work *),actorDrawMotion(Work *),actorRecordModelWithCurrentState(Work *);
extern void motionInitTrackReader(fldPlayerMotion *,f32),motionSampleTranslation(Vec *,s32),motionSampleRotation(Angles *,s32);
extern f32 cameraDistanceSquaredToActorEye(Work *,f32);
extern s32 cameraTryEnterFirstPerson(void),scptTskUpdateActor(Work *);
extern void cameraTryExitFirstPerson(void),fadeResetIdleTimer(void),cameraCreateTask(void),cameraRequestTaskStop(void),fn_80090EE8(s32),mapReleaseTaskRecordAndCollider(UnkTask *);
extern void texLoadTexList(void *),texListRelease(void *,s32);

extern void fldPlayerFootstepEffectTask(UnkTask *);
#define DECL_CALLBACK(name) extern void name(Work *)
DECL_CALLBACK(fldPlayerStateIdle); DECL_CALLBACK(fldPlayerStateWalk); DECL_CALLBACK(fldPlayerStateJog); DECL_CALLBACK(fldPlayerStateRun);
DECL_CALLBACK(fldPlayerStateLadderEnter); DECL_CALLBACK(fldPlayerStateLadderExit); DECL_CALLBACK(fldPlayerStateLadderClimb); DECL_CALLBACK(fldPlayerStateLadderIdle);
DECL_CALLBACK(fldPlayerStateLadderEntryWait); DECL_CALLBACK(fldPlayerStateRopeEnter); DECL_CALLBACK(fldPlayerStateRopeStartAscending); DECL_CALLBACK(fldPlayerStateRopeStartDescending);
DECL_CALLBACK(fldPlayerStateRopeClimb); DECL_CALLBACK(fldPlayerStateRopeExit); DECL_CALLBACK(fldPlayerStateTraversalEnter); DECL_CALLBACK(fldPlayerStateTraversalReady);
DECL_CALLBACK(fldPlayerStateTraversalForward); DECL_CALLBACK(fldPlayerStateTraversalBackward); DECL_CALLBACK(fldPlayerStateTraversalIdle); DECL_CALLBACK(fldPlayerStateTraversalExit);
DECL_CALLBACK(fldPlayerStateRideBall); DECL_CALLBACK(fldPlayerStateSurfaceIdle); DECL_CALLBACK(fldPlayerStateSurfaceWalk); DECL_CALLBACK(fldPlayerStateSurfaceJog); DECL_CALLBACK(fldPlayerStateSurfaceRun);

const char fldPlayerDuplicateModelSwapMessage[0x1F]="Player Change Error 2 Times !!";
__declspec(section ".rodata") const u8 gap_04_802B3177_rodata[1]={0};
const char fldPlayerMissingSwapActorMessage[0x2D]="Error !! Can't Search Player Sub Task(plchg)";
__declspec(section ".rodata") const u8 gap_04_802B31A5_rodata[3]={0};
s32 fldPlayerInteractionColliderTypes[8]={0x28,0x14,0x30,0x22,0x23,0xE,0xF,0x10};
void (*fldPlayerStateHandlers[26])(Work *)={fldPlayerInit,fldPlayerStateIdle,fldPlayerStateWalk,fldPlayerStateJog,fldPlayerStateRun,
    fldPlayerStateLadderEnter,fldPlayerStateLadderExit,fldPlayerStateLadderClimb,fldPlayerStateLadderIdle,fldPlayerStateLadderEntryWait,fldPlayerStateRopeEnter,fldPlayerStateRopeStartAscending,fldPlayerStateRopeStartDescending,
    fldPlayerStateRopeClimb,fldPlayerStateRopeExit,fldPlayerStateTraversalEnter,fldPlayerStateTraversalReady,fldPlayerStateTraversalForward,fldPlayerStateTraversalBackward,fldPlayerStateTraversalIdle,fldPlayerStateTraversalExit,
    fldPlayerStateRideBall,fldPlayerStateSurfaceIdle,fldPlayerStateSurfaceWalk,fldPlayerStateSurfaceJog,fldPlayerStateSurfaceRun};
fldPlayerSceneKey fldPlayerSpecialShadowScenes[24]={
    {0x11,'b'},{0x11,'f'},{0x12,'a'},{0x1C,'a'},{0x1C,'b'},{0x1C,'c'},{0x1C,'d'},{0x67,'a'},
    {0x67,'c'},{0x79,'c'},{0x83,'a'},{0x83,'a'},{0x83,'c'},{0x83,'g'},{0x7B,'a'},{0x83,'d'},
    {0x83,'h'},{0x7B,'d'},{0x83,'e'},{0x83,'i'},{0x7B,'b'},{0x7B,'c'},{0x83,'f'},{0x6D,'d'}
};
/* [V] 0x6C-stride numeric records: frames, offsets, integer model/motion
 * selectors, and four scalar triplets. They are not homogeneous float data. */
Step fldPlayerFootstepDefinitions[10]={
    {{19,3},{{0.86f,2.2f,2},{-0.86f,2.2f,2}},2,{3,4,0},{90,91,0},{0,0,0},{2,5,0},{20,27,0},{10,5,0}},
    {{19,3},{{0.86f,2.21f,1.66f},{-0.86f,2.21f,1.66f}},3,{5,6,6},{92,93,94},{0,0,-1},{2,5,0},{20,27,22},{10,5,10}},
    {{18,2},{{-0.86f,2.2f,2},{0.86f,2.2f,2}}},
    {{18,2},{{-0.7f,2.21f,1.66f},{-0.7f,2.21f,1.66f}}},
    {{30,16},{{-0.86f,2.2f,2},{0.86f,2.2f,2}}},
    {{30,16},{{-0.7f,2.21f,1.66f},{-0.7f,2.21f,1.66f}}},
    {{19,3},{{-0.86f,2.2f,2},{0.86f,2.2f,2}}},
    {{19,3},{{-0.7f,2.21f,1.66f},{-0.7f,2.21f,1.66f}}},
    {{19,3},{{-0.86f,2.2f,2},{0.86f,2.2f,2}}},
    {{19,3},{{-0.7f,2.21f,1.66f},{-0.7f,2.21f,1.66f}}}
};
struct { f32 x,z; } fldPlayerStickHistory[4];
u8 fldPlayerActionBoxDefinition[0x60];
fldPlayerSceneKey fldPlayerNoShadowScene={0x1C,'h'};
u8 fldPlayerFootstepSoundsBySurface[8]={30,36,31,32,33,34,35,0};
s32 fldPlayerInteractionScanResult;
u32 fldPlayerSwappedActorId;
void *fldPlayerSavedTextureList;
Sensor *fldPlayerSavedBodyCollider;
fldPlayerParameters *fldPlayerSavedParameters;
fldPlayerMotionTable *fldPlayerSavedMotions;
s32 fldPlayerSkipMotionInheritance,fldPlayerStickHistoryIndex;
Sensor *fldPlayerLastSpecialInteractionHit;
s32 fldPlayerShadowSceneState[2];

#define V(w) ((w)->pose.position)
#define A(w) ((w)->pose.angles)
#define S(w) ((w)->pose.scale)
#define P lbl_80347450
#define COPY_VEC(d,s) do { (d).x=(s).x; (d).y=(s).y; (d).z=(s).z; } while (0)
#define COPY_ANGLES(d,s) do { (d).x=(s).x; (d).y=(s).y; (d).z=(s).z; } while (0)

void fldPlayerRebuildActionCollider(s32 index)
{
    fldPlayerCharacterParameters *characterParameters=&lbl_802E54B0[index];
    memCopy(lbl_8030A35C,characterParameters,0x24);
    if (P->actionCollider!=0) { colliderListRemove(P->actionCollider); memFreeField(P->actionCollider); P->actionCollider=0; }
    memCopy(fldPlayerActionBoxDefinition,characterParameters->actionBoxDefinition,0x60);
    P->actionCollider=colliderCreateBox(fldPlayerActionBoxDefinition);
    P->actionCollider->mask=0x8000; P->actionCollider->kind=0x2F;
    P->actionCollider->actorId=P->resource->actorId;
    COPY_VEC(*P->actionCollider->position,V(P));
    COPY_ANGLES(*P->actionCollider->angles,A(P));
    colliderUpdateWorldShapes(P->actionCollider);
}

s32 fldPlayerGetCharacterIndex(void)
{
    s32 index;
    if (fldPlayerSwappedActorId==0 || fldPlayerSwappedActorId==0xC3B4) index=0;
    else if (fldPlayerSwappedActorId==0xC418) index=1;
    else if (fldPlayerSwappedActorId==0xC47C) index=2;
    else if (fldPlayerSwappedActorId==0xC4E0) index=3;
    else if (fldPlayerSwappedActorId==0xC544) index=4;
    else index=0;
    if (index!=-1) lbl_80310A1C.playerCharacterIndex=index;
    return index;
}

#define RESET_CHANGE() do { \
    P->state=1; P->statePhase=0; P->attachmentMode=0; P->rotationOffset.z=0; \
    actorChangeMotionByIndex(1,P); P->previousMotion=P->motion; P->previousMotionFrame=P->motionFrame; \
    P->motionFrame=0.0f; P->motionBlend=0.0f; P->motionBlendComplete=1; lbl_8034743C=0; \
} while (0)
void fldPlayerApplyModelSwap(u32 actorId)
{
    u16 swapActorId; Work *work; Task *other;
    if (lbl_80347400!=0) {
        scptTskReleaseActor(P);
        if (actorId!=0x7FFFFFFF && (swapActorId=(u16)actorId, swapActorId!=P->actorId)) {
            if (lbl_803473FC!=0) debugPrintf(fldPlayerDuplicateModelSwapMessage);
            other=mldFindTaskById(swapActorId);
            if (other==0) debugPrintf(fldPlayerMissingSwapActorMessage);
            work=other->work;
            lbl_803473FC=P->model; fldPlayerSavedMotions=P->resource->motions; fldPlayerSavedParameters=P->resource->parameters;
            fldPlayerSavedBodyCollider=P->bodyCollider; fldPlayerSavedTextureList=P->textureList; fldPlayerSwappedActorId=swapActorId;
            P->model=work->model; P->resource->motions=work->resource->motions; P->resource->parameters=work->resource->parameters;
            P->textureList=work->textureList; P->bodyCollider=work->bodyCollider;
            P->bodyCollider->position=&V(P); P->bodyCollider->scale=&S(P); P->bodyCollider->angles=&A(P);
            RESET_CHANGE();
        } else if (lbl_803473FC!=0) {
            other=mldFindTaskById(fldPlayerSwappedActorId);
            if (other!=0) {
                work=other->work; work->bodyCollider=P->bodyCollider;
                work->bodyCollider->position=&V(work); work->bodyCollider->scale=&S(work); work->bodyCollider->angles=&A(work);
            }
            P->model=lbl_803473FC; P->resource->motions=fldPlayerSavedMotions; P->resource->parameters=fldPlayerSavedParameters;
            P->bodyCollider=fldPlayerSavedBodyCollider; P->textureList=fldPlayerSavedTextureList;
            RESET_CHANGE(); lbl_803473FC=0; fldPlayerSwappedActorId=0;
        }
        fldPlayerSkipMotionInheritance=1; lbl_80347400=0;
        fldPlayerRebuildActionCollider(fldPlayerGetCharacterIndex());
        lbl_80347438=lbl_802E54B0[fldPlayerGetCharacterIndex()].motionSpeedScale;
        lbl_80347434=lbl_802E54B0[fldPlayerGetCharacterIndex()].walkSpeed;
        lbl_80347428=lbl_802E54B0[fldPlayerGetCharacterIndex()].walkSpeed;
        lbl_8034742C=lbl_802E54B0[fldPlayerGetCharacterIndex()].jogSpeed;
        lbl_80347430=lbl_802E54B0[fldPlayerGetCharacterIndex()].runSpeed;
        scptTskInit(lbl_80347454); scptTskSetActorCallback(P,13,fldPlayerInheritScriptMotion);
    }
}

void fldPlayerRequestModelSwap(u32 actorId) { lbl_80347400=actorId; }
void fldPlayerApplyMovingGroundAndSavePose(Work *work)
{
    collisionCarryContactPoint(&V(work),&V(work),work->groundContact);
    memCopy(&work->previousPose,&work->pose,0x24);
}

/* NON_MATCHING: fldPlayerMoveFromStickTowardTarget - A bounded permuter search and three manual probes leave six input-conversion FP-register and multiply-operand rows different; rounded input scaling, atan2 arguments and every pose write follow the reference. */
f32 fldPlayerMoveFromStickTowardTarget(Work *work,Vec *target)
{
    f32 matrix[4][4]; Vec step,input; f32 length,vertical,angle,stick; s32 horizontal;
    if (work->unk188==1) return 0.0f;
    stick=lbl_80311A60[0]->stickY; input.z=0.0078125f*stick;
    horizontal=lbl_80311A60[0]->stickX;
    if (lbl_80310B3C.flags&0x10000000) horizontal=-horizontal;
    stick=horizontal; input.x=0.0078125f*stick; input.y=0.0f;
    fldPlayerSmoothStickInput(&input,&step);
    step.x*=lbl_80347434; step.y*=lbl_80347434; step.z*=lbl_80347434;
    length=njScalor(&step);
    vertical=target->y-V(work).y;
    if (vertical<0.0f) vertical*=2.0f; else vertical*=1.2f;
    input.x=target->x-V(work).x; input.y=0.0f; input.z=target->z-V(work).z;
    angle=njScalor(&input); angle=atan2(vertical,angle);
    njUnitMatrix(matrix); njRotateXYZ(matrix,-(s32)(10430.381f*angle),lbl_80311970.yaw,0);
    njCalcPoint(matrix,&step,&input);
    V(work).x+=input.x; V(work).y+=input.y; V(work).z+=input.z;
    COPY_VEC(work->movement,input);
    if (memEqual(&work->pose,&work->previousPose,0x24)!=1) {
        V(work).x=-V(work).x; work->previousPose.position.x=-work->previousPose.position.x;
        A(work).y=vecAngleBetweenPointsXZ(&work->previousPose.position,&V(work))+0x4000;
        V(work).x=-V(work).x; work->previousPose.position.x=-work->previousPose.position.x;
    }
    return length;
}

void fldPlayerSmoothStickInput(Vec *input,Vec *out)
{
    s32 i;
    out->x=input->x; out->y=0.0f; out->z=input->z;
    for (i=0;i<4;i++) { out->x+=fldPlayerStickHistory[i].x; out->z+=fldPlayerStickHistory[i].z; }
    out->x/=5.0f; out->z/=5.0f;
    fldPlayerStickHistory[fldPlayerStickHistoryIndex].x=input->x; fldPlayerStickHistory[fldPlayerStickHistoryIndex].z=input->z;
    if (++fldPlayerStickHistoryIndex>=4) fldPlayerStickHistoryIndex=0;
}

/* [V] Explicit scalar ownership retains the observed pool order. */
__declspec(section ".sdata2") f32 lbl_80349E3C=10.0f;
#pragma dont_inline off
s32 fldPlayerFindWalkableGround(Vec *point,Ground *ground)
{
    s32 result=collisionSnapPointToSurface(point,ground);
    if (result==1 && (ground->surfaceFlags&0x4800)==0x4800) result=0;
    return result;
}

#pragma dont_inline on
s32 fldPlayerTryGroundShift(s32 direction,Pose *pose,Ground *ground,f32 limit,f32 increment)
{
    f32 matrix[4][4]; Pose candidate; Vec offset,rotated; f32 x=0.0f,y=x,z=x,step;
    if (direction==0) x=1.7f; else if (direction==1) x=-1.7f; else z=-0.85f;
    memCopy(&candidate,pose,0x24);
    for (step=increment;step<=limit;step+=increment) {
        njUnitMatrix(matrix); njRotateY(matrix,pose->angles.y);
        offset.x=x*step; offset.y=y*step; offset.z=z*step;
        njCalcPoint(matrix,&offset,&rotated);
        candidate.position.x=pose->position.x+rotated.x; candidate.position.y=pose->position.y+rotated.y;
        candidate.position.z=pose->position.z+rotated.z;
        if (fldPlayerTestGroundPlacement(3,&candidate,lbl_8030A35C,ground)==0) { COPY_VEC(pose->position,candidate.position); return 1; }
    }
    return 0;
}

#pragma dont_inline off
s32 fldPlayerTestGroundPlacement(s32 count,Pose *pose,Vec *offsets,Ground *ground)
{
    f32 matrix[4][4]; Vec points[3],offset,delta; Ground saved,accepted;
    s32 result=0,i; u32 region; f32 distance,step,increment=1.7f;
    memCopy(&saved,ground,0x34);
    COPY_VEC(points[count-1],pose->position);
    if (fldPlayerFindWalkableGround(&points[count-1],ground)!=1) result|=4;
    else if (lbl_80347464==0 && (f32)__fabs(points[count-1].y-pose->position.y)>3.0f) result|=4;
    else memCopy(&accepted,ground,0x34);
    region=(u8)ground->surfaceFlags;
    for (i=0;i<count-1;i++) {
        COPY_VEC(offset,*offsets); offsets++;
        njUnitMatrix(matrix); njRotateY(matrix,pose->angles.y);
        njCalcPoint(matrix,&offset,&points[i]);
        points[i].x=pose->position.x+points[i].x; points[i].y=pose->position.y+points[i].y; points[i].z=pose->position.z+points[i].z;
        if (fldPlayerFindWalkableGround(&points[i],ground)!=1) { result|=1<<i; continue; }
        delta.x=points[i].x-pose->position.x; delta.y=0.0f; delta.z=points[i].z-pose->position.z;
        distance=njUnitVector(&delta);
        COPY_VEC(points[i],points[count-1]);
        step=1.7f;
        for (;;) {
            if (step>distance) step=distance;
            offset.x=pose->position.x+delta.x*step; offset.y=0.0f; offset.z=pose->position.z+delta.z*step;
            if (fldPlayerFindWalkableGround(&offset,ground)!=1) { result|=1<<i; break; }
            if (lbl_80347464==0 && (f32)__fabs(offset.y-points[i].y)>3.0f) { result|=1<<i; break; }
            COPY_VEC(points[i],offset);
            if (step>=distance) break;
            step+=increment;
        }
    }
    if (result==0) {
        lbl_8034740E=region&15;
        COPY_VEC(pose->position,points[count-1]);
        memCopy(lbl_8030A338,points,0x24);
        memCopy(ground,&accepted,0x34);
    } else memCopy(ground,&saved,0x34);
    return result;
}

#pragma dont_inline on
/* NON_MATCHING: fldPlayerResolveGroundEdges - Direct-argument and staged angular-bound probes leave the collider load scheduled before the angular-limit load in both turning calls; all retries, success returns and failure restoration are preserved. */
s32 fldPlayerResolveGroundEdges(Work *work)
{
    Pose saved; s32 result; f32 first,last;
    memCopy(&saved,&work->pose,0x24);
    result=fldPlayerTestGroundPlacement(3,&work->pose,lbl_8030A35C,work->groundContact);
    if (result==0) return 1;
    if (result>=3) { if (fldPlayerTryGroundShift(2,&work->pose,work->groundContact,lbl_80347434,0.1f)==1) return 1; }
    else if (result==1) {
        first=-10.0f; last=-170.0f;
        if (fldPlayerTryGroundSlideArc(&work->previousPose,&work->pose,work->groundContact,first,last,first)==1) return 1;
        if (fldPlayerTryGroundShift(1,&work->pose,work->groundContact,2.0f,0.1f)==1) return 1;
    } else if (result==2) {
        first=lbl_80349E3C; last=170.0f;
        if (fldPlayerTryGroundSlideArc(&work->previousPose,&work->pose,work->groundContact,first,last,first)==1) return 1;
        if (fldPlayerTryGroundShift(0,&work->pose,work->groundContact,2.0f,0.1f)==1) return 1;
    }
    memCopy(&work->pose,&work->previousPose,0x24);
    return 0;
}

/* NON_MATCHING: fldPlayerTryGroundSlideArc - A bounded permuter search and three manual probes leave the live-angle and absolute-step FP registers exchanged; the positive NaN-sensitive loop guard and every candidate query follow the reference behavior. */
s32 fldPlayerTryGroundSlideArc(Pose *previous,Pose *pose,Ground *ground,f32 angle,f32 end,f32 increment)
{
    f32 matrix[4][4]; Pose candidate; Vec delta; f32 stepSize,size,base; f64 absolute;
    delta.x=pose->position.x-previous->position.x; delta.y=pose->position.y-previous->position.y; delta.z=pose->position.z-previous->position.z;
    size=0.8f*njScalor(&delta); delta.x=0.0f; delta.z=size; delta.y=0.0f;
    memCopy(&candidate,pose,0x24);
    absolute=__fabs(increment); stepSize=absolute; base=0.005493164f*pose->angles.y; angle+=base; end+=base;
    while ((f32)__fabs(end-angle)>=stepSize) {
        njUnitMatrix(matrix); njRotateY(matrix,182.04445f*angle);
        njCalcPoint(matrix,&delta,&candidate.position);
        candidate.position.x+=previous->position.x; candidate.position.y+=previous->position.y; candidate.position.z+=previous->position.z;
        if (fldPlayerTestGroundPlacement(3,&candidate,lbl_8030A35C,ground)==0) { COPY_VEC(pose->position,candidate.position); return 1; }
        angle+=increment;
    }
    return 0;
}

#define COLLISION_MOVE(work) do { \
    Sensor *hit,*sensor; Vec move; \
    if ((work)->bodyCollider!=0) { \
        COPY_VEC(*(work)->bodyCollider->position,V(work)); colliderUpdateWorldShapes((work)->bodyCollider); sensor=(work)->bodyCollider; \
        if (sensor!=0 && (hit=collisionFindFirstHit(sensor))!=0) { \
            do { if ((hit->mask&0x4800)==0x4800) { \
                shapeComputeSeparation(&move,lbl_8030E7F0.firstShape,lbl_8030E7F0.secondShape); \
                sensor->position->x+=move.x; sensor->position->y+=move.y; sensor->position->z+=move.z; colliderUpdateWorldShapes(sensor); \
            } hit=colliderFindNextHit(sensor,hit); } while (hit!=0); \
        } COPY_VEC(V(work),*(work)->bodyCollider->position); \
    } \
} while (0)
void fldActorResolveSolidCollisions(Work *work) { COLLISION_MOVE(work); }

__declspec(section ".sdata2") f32 fldPlayerDefaultShadowSize=8.0f;
void fldActorSetCameraPreset(s32 kind,Work *work)
{
    work->cameraParameters=lbl_8031191C; work->cameraParameters.priority=4;
    if (kind==0) {
        work->cameraParameters.mode=4; work->cameraParameters.positionStep=1.9666667f; work->cameraParameters.positionStep=35.333332f;
        work->cameraParameters.distance=600.0f; work->cameraParameters.pitch=0xE71C; work->cameraParameters.targetOffsetY=4.0f; work->cameraParameters.fov=5.5f;
        work->cameraParameters.unk30=0x8000; work->cameraParameters.unk34=0x8000;
    } else if (kind==1) {
        work->cameraParameters.mode=7; work->cameraParameters.positionStep=1.9666667f; work->cameraParameters.positionStep=0.8f;
        work->cameraParameters.distance=20.0f; work->cameraParameters.pitch=-0x71C; work->cameraParameters.targetOffsetY=5.0f; work->cameraParameters.fov=60.0f;
    } else if (kind==2) {
        work->cameraParameters.mode=8; work->cameraParameters.positionStep=0.1f; work->cameraParameters.distance=15.0f; work->cameraParameters.pitch=0;
        work->cameraParameters.targetOffsetY=5.0f; work->cameraParameters.fov=60.0f;
    }
}
void fldPlayerResolveMovementCollisions(Work *work) { fldPlayerResolveGroundEdges(work); COLLISION_MOVE(work); }

s32 fldPlayerGetStateCategory(void)
{
    u16 state; s32 result; Work *work;
    if (lbl_80347464==1 || lbl_80311AC0.mapNumber>=500) return 0;
    work=P; result=-1;
    if (work!=0) {
        state=work->state;
        if ((state>=1 && state<=4) || (state>=22 && state<=25)) return 0;
        if (state>=5 && state<=9) return 1;
        if (state>=10 && state<=14) return 2;
        if (state>=15 && state<=20) return 3;
        if (state==21) result=4;
    }
    return result;
}
void fldActorReleaseBodyCollider(Task *task)
{
    if (task->work->bodyCollider!=0) {
        colliderListRemove(task->work->bodyCollider); memFreeField(task->work->bodyCollider); task->work->bodyCollider=0;
    }
    taskMarkForRemoval((UnkTask *)task);
}

#define CLEAR_MOTION(work) do { \
    (work)->attachmentMode=0; \
    (work)->translationOffset.x=(work)->translationOffset.y=(work)->translationOffset.z=(work)->rotationOffset.x=(work)->rotationOffset.y=(work)->rotationOffset.z=0; \
} while (0)
s32 fldPlayerHandleActionHit(Work *work,Sensor *hit)
{
    s32 player;
    switch (hit->kind) {
    case 0x30:
        if (fldPlayerGetStateCategory()==3) break;
        work->movementSpeed=0.0f; work->state=15; work->statePhase=0; CLEAR_MOTION(work);
        work->interactionContacts->traversalHit=hit; lbl_8034741C=hit; return 1;
    case 0x22: case 0x23:
        player=fldPlayerGetCharacterIndex(); if (player!=0 && player!=1) break;
        if (fldPlayerGetStateCategory()==2) break;
        work->movementSpeed=0.0f; work->state=10; work->statePhase=0; CLEAR_MOTION(work);
        work->interactionContacts->traversalHit=hit; lbl_8034741C=hit; return 1;
    case 14: case 15: case 16:
        player=fldPlayerGetCharacterIndex(); if (player!=0 && player!=1) break;
        if (fldPlayerGetStateCategory()==1) break;
        if (fldPlayerClassifyLadderApproach(hit->position,hit->angles,&V(work))!=2) break;
        lbl_80310B3C.interactionFlags|=1;
        work->movementSpeed=0.0f; work->state=5; work->statePhase=0; CLEAR_MOTION(work);
        work->interactionContacts->traversalHit=hit; lbl_8034741C=hit; return 1;
    }
    return 0;
}

s32 fldPlayerHandleContactHit(Work *work,Sensor *hit)
{
    u16 state;
    switch (hit->kind) {
    case 0x28:
        if (fldPlayerGetStateCategory()!=0) break;
        lbl_80347414=hit; CLEAR_MOTION(work); work->state=21; work->statePhase=0; return 1;
    case 0x30:
        state=work->state;
        if (fldPlayerGetStateCategory()!=3) break;
        if (state==15) break; if (state==16) break; if (state==20) break;
        work->state=20; work->statePhase=0; work->interactionContacts->traversalHit=hit; lbl_80347418=hit; return 1;
    case 0x22: case 0x23:
        state=work->state;
        if (fldPlayerGetStateCategory()!=2) break;
        if (state==10) break; if (state==11) break; if (state==12) break; if (state==14) break;
        work->state=14; work->statePhase=0; work->interactionContacts->traversalHit=hit; lbl_80347418=hit; return 1;
    case 14: case 15: case 16:
        state=work->state;
        if (fldPlayerGetStateCategory()!=1) break;
        if (state==5) break; if (state==9) break; if (state==6) break;
        lbl_80310B3C.interactionFlags&=~1; work->state=6; work->attachmentMode=0;
        work->interactionContacts->traversalHit=hit; lbl_80347418=hit; return 1;
    }
    return 0;
}

void fldPlayerClearAttachmentOffsets(Work *work) { CLEAR_MOTION(work); }

#define CLASSIFY_RANGE(hit,low,high,result) do { \
    s32 typeIndex,found=0; \
    for (typeIndex=0;typeIndex<8;typeIndex++) { if ((hit)->kind==fldPlayerInteractionColliderTypes[typeIndex]) { fldPlayerLastSpecialInteractionHit=(hit); found=1; break; } } \
    if (found==1 || ((hit)->actorId>=low && (hit)->actorId<=high && scptTestActorEventCondition((hit)->actorId)==1)) result=1; else result=0; \
} while (0)
s32 fldPlayerScanInteractionCollider(s32 kind,Work *work,Sensor *sensor)
{
    Sensor *hit,*best=0; f32 nearest,distance; s32 eligible;
    hit=collisionFindFirstHit(sensor);
    if (hit!=0) {
        do {
            if (kind==0) { CLASSIFY_RANGE(hit,6000,6999,eligible); } else { CLASSIFY_RANGE(hit,3000,4999,eligible); }
            if (eligible && hit->actorId!=work->resource->actorId) {
                distance=fn_80290008(&V(work),hit->position);
                if (best==0 || nearest>distance) { best=hit; nearest=distance; }
            }
            hit=colliderFindNextHit(sensor,hit);
        } while (hit!=0);
        if (best!=0) {
            if (scptTestActorEventCondition(best->actorId)==1) { scptStartActorEvent(best->actorId); lbl_80347408=1; if (kind==1) lbl_8034744C=best; }
            if (kind==0) {
                CLASSIFY_RANGE(best,6000,6999,eligible);
                if (eligible==1 && fldPlayerHandleContactHit(work,best)!=1) return 0;
            } else {
                CLASSIFY_RANGE(best,3000,4999,eligible);
                if (eligible==1 && fldPlayerHandleActionHit(work,best)!=1) return 0;
            }
            if (kind==0) work->interactionContacts->lastContactHit=best; else work->interactionContacts->lastActionHit=best;
        }
        if (kind==0) work->interactionContacts->contactHit=best; else work->interactionContacts->actionHit=best;
        return 1;
    }
    if (kind==0) work->interactionContacts->contactHit=0; else work->interactionContacts->actionHit=0;
    return 0;
}

#define PREPARE_SENSOR(work,sensor) do { \
    if (lbl_80347404==0) { \
        (sensor)->position=&V(work); (sensor)->angles=&A(work); (sensor)->translationOffset=0; (sensor)->rotationOffset=0; \
    } else { \
        (sensor)->position=&V(work); (sensor)->angles=&A(work); (sensor)->translationOffset=&(work)->translationOffset; (sensor)->rotationOffset=&(work)->rotationOffset; \
    } \
} while (0)
s32 fldPlayerScanContactCollider(Work *work,Sensor *sensor)
{
    PREPARE_SENSOR(work,sensor); colliderUpdateWorldShapes(sensor); return fldPlayerScanInteractionCollider(0,work,sensor);
}
#define SCAN_INTERACTIONS(work,result) do { \
    Sensor *sensor; \
    if (!(lbl_80310B3C.flags&0x80000000) && (cameraGetActiveMode()!=12 || FIRST_PERSON_WALKS) && lbl_80347508!=1) { \
        sensor=work->bodyCollider; PREPARE_SENSOR(work,sensor); colliderUpdateWorldShapes(sensor); \
        result=fldPlayerScanInteractionCollider(0,work,sensor); \
        if ((lbl_80311A60[0]->pressedButtons&0x100) && fldPlayerGetStateCategory()==0) { \
            sensor=work->actionCollider; COPY_VEC(*sensor->position,V(work)); COPY_ANGLES(*sensor->angles,A(work)); \
            colliderUpdateWorldShapes(sensor); result|=fldPlayerScanInteractionCollider(1,work,sensor); \
        } \
    } \
} while (0)
/* NON_MATCHING: fldPlayerScanInteractions - Verified caller-work return on early guards changes register scheduling. */
s32 fldPlayerScanInteractions(Work *work)
{
    Sensor *sensor,*secondary; s32 result=(s32)work;
    /* [V] The sole mapped call at 800D185C copies r31 into the work argument.
     * Early guards return that same caller-held address (80118348-8011834C). */
    if (!(lbl_80310B3C.flags&0x80000000) && cameraGetActiveMode()!=12 && lbl_80347508!=1) {
        sensor=work->bodyCollider; PREPARE_SENSOR(work,sensor); colliderUpdateWorldShapes(sensor);
        result=fldPlayerScanInteractionCollider(0,work,sensor);
        if ((lbl_80311A60[0]->pressedButtons&0x100) && fldPlayerGetStateCategory()==0) {
            secondary=work->actionCollider; COPY_VEC(*secondary->position,V(work)); COPY_ANGLES(*secondary->angles,A(work));
            colliderUpdateWorldShapes(secondary); result|=fldPlayerScanInteractionCollider(1,work,secondary);
        }
    }
    return result;
}

/* NON_MATCHING: fldPlayerApplyPlacementRequest - Region-width, temporary and declaration-order probes retain different sentinel/argument registers and instruction scheduling; all component resets, optional region update and saved flags are preserved. */
void fldPlayerApplyPlacementRequest(Work *work)
{
    u16 saved; u32 region; s32 angle;
    if (lbl_8030A380.mode!=0) {
        if (lbl_8030A380.position.x!=3.4028235e38f) { V(work).x=work->previousPose.position.x=lbl_8030A380.position.x; lbl_8030A380.position.x=3.4028235e38f; }
        if (lbl_8030A380.position.y!=3.4028235e38f) { V(work).y=work->previousPose.position.y=lbl_8030A380.position.y; lbl_8030A380.position.y=3.4028235e38f; }
        if (lbl_8030A380.position.z!=3.4028235e38f) { V(work).z=work->previousPose.position.z=lbl_8030A380.position.z; lbl_8030A380.position.z=3.4028235e38f; }
        if (lbl_8030A380.anglesDegrees.x!=3.4028235e38f) { angle=182.04445f*lbl_8030A380.anglesDegrees.x; A(work).x=work->previousPose.angles.x=angle; lbl_8030A380.anglesDegrees.x=3.4028235e38f; }
        if (lbl_8030A380.anglesDegrees.y!=3.4028235e38f) { angle=182.04445f*lbl_8030A380.anglesDegrees.y; A(work).y=work->previousPose.angles.y=angle; lbl_8030A380.anglesDegrees.y=3.4028235e38f; }
        if (lbl_8030A380.anglesDegrees.z!=3.4028235e38f) { angle=182.04445f*lbl_8030A380.anglesDegrees.z; A(work).z=work->previousPose.angles.z=angle; lbl_8030A380.anglesDegrees.z=3.4028235e38f; }
        if (lbl_8030A380.mode!=1) { work->state=22; work->statePhase=0; }
        if ((region=lbl_8030A380.groundObjectId)!=0x7FFFFFFF) {
            saved=work->groundContact->options; collisionContactInit(0xFFFF,(u16)region,work->groundContact);
            work->groundContact->options=saved; lbl_8030A380.groundObjectId=0x7FFFFFFF;
        }
        if (work->bodyCollider!=0) colliderUpdateWorldShapes(work->bodyCollider);
        lbl_8030A380.mode=0;
    }
}
void fldPlayerResetPlacementRequest(void)
{
    lbl_8030A380.mode=0; lbl_8030A380.groundObjectId=0x7FFFFFFF;
    lbl_8030A380.position.x=3.4028235e38f; lbl_8030A380.position.y=3.4028235e38f; lbl_8030A380.position.z=3.4028235e38f;
    lbl_8030A380.anglesDegrees.x=3.4028235e38f; lbl_8030A380.anglesDegrees.y=3.4028235e38f; lbl_8030A380.anglesDegrees.z=3.4028235e38f;
}
void fldPlayerRequestPlacement(u32 groundObjectId,f32 x,f32 y,f32 z,f32 yaw)
{
    lbl_8030A380.mode=1; lbl_8030A380.groundObjectId=groundObjectId; lbl_8030A380.position.x=x; lbl_8030A380.position.y=y; lbl_8030A380.position.z=z;
    lbl_8030A380.anglesDegrees.x=3.4028235e38f; lbl_8030A380.anglesDegrees.y=yaw; lbl_8030A380.anglesDegrees.z=3.4028235e38f;
}
void fldPlayerRequestPosePlacement(u32 groundObjectId,f32 x,f32 y,f32 z,f32 pitch,f32 yaw,f32 roll)
{
    lbl_8030A380.mode=2; lbl_8030A380.groundObjectId=groundObjectId; lbl_8030A380.position.x=x; lbl_8030A380.position.y=y; lbl_8030A380.position.z=z;
    lbl_8030A380.anglesDegrees.x=pitch; lbl_8030A380.anglesDegrees.y=yaw; lbl_8030A380.anglesDegrees.z=roll;
}

void playFootstepSound(Work *work)
{
    Step *step; s32 i; u16 surface;
    if (work->state==2 || work->state==23) step=&fldPlayerFootstepDefinitions[0];
    else if ((u16)(work->state-3)<=1 || work->state==24 || work->state==25) step=&fldPlayerFootstepDefinitions[1];
    else return;
    for (i=0;i<2;i++) {
        if (step->frames[i]<=work->motionFrame && step->frames[i]+work->motionSpeed>work->motionFrame && work->motionBlendComplete==1) {
            surface=(work->groundContact->surfaceFlags>>4)&15; if (surface>=7) surface=6;
            sndPlaySequence(15,5,fldPlayerFootstepSoundsBySurface[surface]);
        }
    }
}
u32 fldPlayerSpawnFootstepEffects(Work *work)
{
    u8 surface=(work->groundContact->surfaceFlags>>4)&15; Task *task; Step *step; s32 i,j;
    if (surface!=1) return surface;
    if (fldPlayerGetCharacterIndex()!=0) return surface;
    if (work->state==2) step=&fldPlayerFootstepDefinitions[0];
    else if (work->state==4 || work->state==3) step=&fldPlayerFootstepDefinitions[1]; else return surface;
    for (i=0;i<2;i++) {
        if (step->frames[i]<=work->motionFrame && step->frames[i]+work->motionSpeed>work->motionFrame && work->motionBlendComplete==1) {
            for (j=0;j<step->effectCount;j++) {
                task=(Task *)fldCreateObjectTask(lbl_80347454,fldPlayerFootstepEffectTask);
                task->work->model=work->resource->models->entries[step->modelIndices[j]]->model;
                task->work->textureList=work->resource->models->entries[step->modelIndices[j]]->textureList;
                task->work->motion=work->resource->motions->entries[step->motionIndices[j]];
                if (j==1) task->work->motionSpeed=2.0f;
                task->work->motionSpeed=1.0f;
                COPY_VEC(V(task->work),V(work)); COPY_ANGLES(A(task->work),A(work));
                COPY_VEC(task->work->translationOffset,step->offsets[i]); task->work->attachmentMode=1;
                task->work->effectFadeInControl=step->fadeInControls[j]; task->work->effectFadeInDuration=step->fadeInDurations[j];
                task->work->effectFadeOutStartFrame=step->fadeOutStartFrames[j]; task->work->effectFadeOutDuration=step->fadeOutDurations[j];
            }
        }
    }
    return surface;
}

void fldActorDrawWithPlayerPause(Work *work)
{
    s32 saved=lbl_80347530; f32 speed,blend;
    lbl_80347530=1; speed=work->motionSpeed; blend=work->motionBlendStep;
    if (lbl_80347444!=0) { work->motionSpeed=0.0f; work->motionBlendStep=0.0f; }
    if (work->motionBlendComplete==0) actorDrawMotionBlend(work); else actorDrawMotion(work);
    work->motionSpeed=speed; work->motionBlendStep=blend; lbl_80347530=saved;
}
void fldPlayerDraw(Work *work)
{
    s32 saved; f32 blend,speed;
    fldActorDrawShadow(work); saved=lbl_80347530; lbl_80347530=1; speed=work->motionSpeed; blend=work->motionBlendStep;
    if (lbl_80347444!=0) { work->motionSpeed=0.0f; work->motionBlendStep=0.0f; }
    if (work->motionBlendComplete==0) actorDrawMotionBlend(work); else actorDrawMotion(work);
    work->motionSpeed=speed; work->motionBlendStep=blend; lbl_80347530=saved; lbl_80347404=0;
}

/* NON_MATCHING: fldActorDrawShadow - Cached/direct field, aggregate/scalar save and lifetime probes retain different stack slots, registers and parent-state Boolean lowering; all height cases, complete pose restoration and the replacement-null early exit were reviewed. */
void fldActorDrawShadow(Work *work)
{
    Pose original,temporary,animation; Vec rotated,zero; f32 matrix[4][4];
    f32 savedX,savedY,savedZ; s32 savedRX,savedRY,savedRZ; void *savedModel; f32 size,angle;
    s32 model,skip,mode; s16 savedAttachmentMode,savedBillboardMode;
    if (fldPlayerShadowSceneState[0]==2 || P==0 || lbl_80347464==1 || (lbl_80310B3C.interactionFlags&0x2000)) return;
    if (P->actorId<0xC3B4 || P->actorId>0xC47C) return;
    size=work->resource->parameters->count>2 ? work->resource->parameters->values[2] : 0U;
    if (size==0.0f) size=fldPlayerDefaultShadowSize;
    if (size<20.0f) { size/=lbl_80349E3C; model=1; } else { size/=40.0f; model=2; }
    savedModel=work->model; work->model=P->resource->models->entries[model]->model;
    /* [V] This early return deliberately leaves the replacement model null. */
    if (work->model==0) return;
    memCopy(&original,&work->pose,0x24);
    savedX=work->translationOffset.x; savedY=work->translationOffset.y; savedZ=work->translationOffset.z;
    savedRX=work->rotationOffset.x; savedRY=work->rotationOffset.y; savedRZ=work->rotationOffset.z;
    if (work->scriptContext!=0 && (work->scriptContext->attachmentState==1 || work->scriptContext->attachmentState==3)) {
        V(work).x+=work->translationOffset.x; V(work).y+=work->translationOffset.y; V(work).z+=work->translationOffset.z;
        A(work).x+=work->rotationOffset.x; A(work).y+=work->rotationOffset.y; A(work).z+=work->rotationOffset.z;
    } else if (work->attachmentMode==1) {
        njUnitMatrix(matrix); njRotateXYZ(matrix,work->rotationOffset.x,work->rotationOffset.y,work->rotationOffset.z);
        njRotateXYZ(matrix,A(work).x,A(work).y,A(work).z);
        njCalcPoint(matrix,&work->translationOffset,&rotated);
        V(work).x+=rotated.x; V(work).y+=rotated.y; V(work).z+=rotated.z;
    }
    motionSamplePoseOffset(&animation,work,work->motion,work->motionFrame);
    V(work).x+=animation.position.x; V(work).y+=animation.position.y; V(work).z+=animation.position.z;
    zero.z=zero.y=zero.x=0.0f;
    A(work).y=-vecAngleBetweenPointsXZ(&lbl_8030E830.directionPosition,&zero)-0x4000;
    angle=(f32)__fabs(0.005493164f*vecAngleBetweenPointsYZ(&lbl_8030E830.directionPosition,&zero));
    zero.y=angle;
    if (angle>90.0f) zero.y=180.0f-angle;
    S(work).x=size; S(work).z=2.0f*size; S(work).y=2.0f;
    work->translationOffset.x=work->translationOffset.y=work->rotationOffset.x=work->rotationOffset.y=work->rotationOffset.z=0;
    if (model==1) work->translationOffset.z=-1.0f*(6.0f*size); else work->translationOffset.z=-1.0f*(24.0f*size);
    savedAttachmentMode=work->attachmentMode; savedBillboardMode=work->billboardMode; work->attachmentMode=1; work->billboardMode=0;
    if (fldPlayerShadowSceneState[0]==1) lbl_8034753C=1;
    memCopy(&temporary,&work->pose,0x24);
    skip=0; mode=lbl_80311AC0.number;
    if (mode==8 && lbl_80311AC0.part=='a') {
        if (work->actorId==0xC3B4 && fldPlayerSwappedActorId==0xC47C) V(work).y+=4.0f;
        else if (work->actorId==0xBC0 || work->actorId==0xBC2) V(work).y+=4.0f;
        else if (work->actorId==0xBC6) V(work).y+=3.0f;
        else V(work).y+=1.0f;
    } else if (mode==0x22) {
        if (lbl_80311AC0.part=='a') {
            if (work->actorId==0xBD0) V(work).y-=1.5f;
            else if (work->actorId==0xBD4) V(work).y-=3.1f;
            else V(work).y-=1.5f;
        } else if (lbl_80311AC0.part=='b') {
            if (work->actorId==0xBC2 || work->actorId==0xBD6) V(work).y+=1.5f;
            else if (work->actorId==0xBC3) V(work).y+=1.5f;
            else if (work->actorId==0xBC4) V(work).y+=0.5f;
            else V(work).y-=1.5f;
        } else if (lbl_80311AC0.part=='c') {
            if (work->actorId==0xBD2) V(work).y-=3000.0f;
            else if (work->actorId==0xBC7) V(work).y-=2.4f;
            else V(work).y-=1.5f;
        } else if (lbl_80311AC0.part=='g') {
            if (work->actorId==0xBD4) V(work).y-=3.1f; else V(work).y-=1.5f;
        } else if (lbl_80311AC0.part=='h') {
            if (work->actorId==0xBD0) V(work).y-=1.4f; else V(work).y-=1.5f;
        } else if (lbl_80311AC0.part=='i') {
            if (work->actorId==0xBC7) V(work).y-=2.4f; else V(work).y-=1.5f;
        } else if (lbl_80311AC0.part=='f') {
            if (work->actorId==0xBD4) V(work).y-=3.1f;
            else if (work->actorId==0xBD2) V(work).y-=3000.0f;
            else if (work->actorId==0xBD0) V(work).y-=1.4f;
            else if (work->actorId==0xBC7) V(work).y-=2.4f;
            else V(work).y-=1.5f;
        } else V(work).y-=1.5f;
    } else if (mode==0x23) {
        if (lbl_80311AC0.part=='d') {
            if (work->actorId==0xBD0) V(work).y-=1.4f;
            else if (work->actorId==0xBD4) V(work).y-=3.1f;
            else V(work).y-=1.5f;
        } else if (lbl_80311AC0.part=='g') {
            if (work->actorId==0xBD0) V(work).y-=1.4f; else V(work).y-=1.5f;
        } else if (lbl_80311AC0.part=='f') {
            if (work->actorId==0xBD2) V(work).y-=3000.0f;
            else if (work->actorId==0xBC7) V(work).y-=2.4f;
            else V(work).y-=1.5f;
        } else if (lbl_80311AC0.part=='i') {
            if (work->actorId==0xBD2) V(work).y-=3000.0f;
            else if (work->actorId==0xBC7) V(work).y-=2.4f;
            else V(work).y-=1.5f;
        } else V(work).y-=1.5f;
    } else if (mode==0xF7 && lbl_80311AC0.part=='a') {
        if (work->actorId==0x7858 || work->actorId==0x986E) V(work).y+=3.0f; else V(work).y-=0.5f;
    } else if (mode==0xFA && lbl_80311AC0.part=='a') {
        if (work->actorId==0x7533) V(work).y-=1.5f;
    } else if (mode==0x70 && lbl_80311AC0.part=='b') {
        if (work->actorId==0xBB8) V(work).y-=3000.0f; else V(work).y-=2.7f;
    } else if (mode==0x70 && lbl_80311AC0.part=='c') {
        if (work->actorId==0x7562) V(work).y-=3000.0f; else V(work).y-=0.5f;
    } else if (mode==0x11) {
        if (work->actorId==0xBC2) V(work).y-=1.7f;
        else if (work->actorId==0xBC5) V(work).y+=1.5f;
        else if (work->actorId==0xBB8) V(work).y-=2.4f;
        else if (work->actorId==0xBBC) V(work).y-=3.1f;
        else if (work->actorId==0xBB9) V(work).y-=1.0f;
        else if (work->actorId==0xBC6) skip=1;
        else V(work).y-=2.3f;
    } else if (mode==13 && lbl_80311AC0.part=='c') {
        if (work->actorId==0xBBD) skip=1;
    } else V(work).y-=0.5f;
    if (skip==0) actorRecordModelWithCurrentState(work);
    memCopy(&work->pose,&temporary,0x24);
    work->attachmentMode=savedAttachmentMode; work->billboardMode=savedBillboardMode;
    work->translationOffset.x=savedX; work->translationOffset.y=savedY; work->translationOffset.z=savedZ;
    work->rotationOffset.x=savedRX; work->rotationOffset.y=savedRY; work->rotationOffset.z=savedRZ;
    memCopy(&work->pose,&original,0x24); work->model=savedModel;
}

void fldPlayerSelectShadowSceneMode(void)
{
    fldPlayerSceneKey *special=&fldPlayerNoShadowScene;
    s32 signedPart;
    s32 mode=lbl_80311AC0.mapNumber; s8 part=lbl_80311AC0.part; s32 i;
    signedPart=part;
    if (mode==special->number && signedPart==special->part) { fldPlayerShadowSceneState[0]=2; return; }
    for (i=0;i<24;i++) {
        if (mode==fldPlayerSpecialShadowScenes[i].number && part==fldPlayerSpecialShadowScenes[i].part) { fldPlayerShadowSceneState[0]=1; return; }
    }
    fldPlayerShadowSceneState[0]=0;
}

void motionSamplePoseOffset(Pose *out,Work *work,fldPlayerMotion *motion,f32 frame)
{
    f32 matrix[4][4]; Vec delta; fldPlayerMotionTracks *body;
    if (motion==0) {
        out->position.x=0.0f; out->position.y=0.0f; out->position.z=0.0f;
        out->angles.x=0; out->angles.y=0; out->angles.z=0;
    } else {
        motionInitTrackReader(motion,frame); body=motion->tracks;
        if (body->translationKeys!=0) {
            motionSampleTranslation(&delta,1); njUnitMatrix(matrix);
            njRotateXYZ(matrix,A(work).x,A(work).y,A(work).z);
            njScale(matrix,S(work).x,S(work).y,S(work).z);
            njCalcVector(matrix,&delta,out);
        } else { out->position.x=0.0f; out->position.y=0.0f; out->position.z=0.0f; }
        if (body->rotationKeys!=0) motionSampleRotation(&out->angles,1);
        else { out->angles.x=0; out->angles.y=0; out->angles.z=0; }
    }
}

void fldPlayerInit(Work *work)
{
    work->interactionContacts=fn_801E1C7C(0x18);
    lbl_80347438=lbl_802E54B0[fldPlayerGetCharacterIndex()].motionSpeedScale;
    lbl_80347434=lbl_802E54B0[fldPlayerGetCharacterIndex()].walkSpeed;
    lbl_80347428=lbl_802E54B0[fldPlayerGetCharacterIndex()].walkSpeed;
    lbl_8034742C=lbl_802E54B0[fldPlayerGetCharacterIndex()].jogSpeed;
    lbl_80347430=lbl_802E54B0[fldPlayerGetCharacterIndex()].runSpeed;
    lbl_80347420=4.0f; lbl_80347424=1.0f;
    work->state=1; work->statePhase=0; lbl_80347444=0; actorChangeMotionByIndex(1,work);
    work->motionBlendStep=0.2f; fldActorSetCameraPreset(1,work);
    work->unk4=0; lbl_8034743C=0; A(work).z=0; A(work).x=0;
    if (lbl_80347488!=3.4028235e38f) {
        V(work).x=lbl_80347488; V(work).y=lbl_80347484; V(work).z=lbl_80347480;
        A(work).y=(s32)(0.005493164f*lbl_8034747C);
    }
    fldPlayerRebuildActionCollider(fldPlayerGetCharacterIndex());
    work->groundContact=collisionContactCreate(0xFFFF,0xFFFF,0);
    /* [V] The reference compares this zero-extended u16 against 0x7FFFFFFF. */
    if ((u32)lbl_80347478!=0x7FFFFFFF && lbl_80347488!=3.4028235e38f) collisionContactInit(0xFFFF,lbl_80347478,work->groundContact);
    lbl_80347400=0; lbl_80347448=0; lbl_80347410=0.0f; lbl_80347440=0;
#ifdef PORT_GUEST
    portFirstPersonSceneBegins();
#endif
}

void fldPlayerUpdateFirstPersonVisibility(Work *work)
{
    f32 distance;
    if (lbl_80347440!=0) {
        distance=cameraDistanceSquaredToActorEye(work,lbl_802E54B0[fldPlayerGetCharacterIndex()].eyeHeight);
        if (lbl_80347440==1) {
            if (distance<36.0f) work->visibilityOffset=-1.0f; else work->visibilityOffset=0.0f;
        } else if (lbl_80347440>=2) {
            if (distance>=36.0f || ++lbl_80347440>=10) {
                work->visibilityOffset=0.0f; lbl_80347440=0;
#ifdef PORT_GUEST
                if (!portFirstPersonWalked()) /* it holds nobody: what is held now is another's */
#endif
                lbl_80347444=0;
            } else work->visibilityOffset=-1.0f;
        }
    }
}

#define CHECK_BLOCKED(result) do { \
    s32 first,second; first=second=result=1; \
    if (lbl_80347444!=1 && !(lbl_80310B3C.flags&0x80000000)) first=0; \
    if (first==0 && lbl_80347440!=-1) second=0; \
    if (second==0 && lbl_80347504!=1) result=0; \
} while (0)
/* NON_MATCHING: fldPlayerUpdate - Inline scan, local-scope and blocked-state initialization probes retain different work/sensor/result registers and Boolean-copy scheduling; all repeated gates, callbacks, scans and state transitions are preserved. */
void fldPlayerUpdate(Task *task)
{
    s32 result,blocked; Work *work;
    if (lbl_80347448==1) return;
    work=task->work; fldPlayerApplyPlacementRequest(work);
    if (fldPlayerGetStateCategory()!=0) lbl_80347444=0;
#ifdef PORT_GUEST
    portFirstPersonBefore(&A(work).y);
#endif
    lbl_8034740E=0; fldPlayerStateHandlers[work->state](work);
#ifdef PORT_GUEST
    portFirstPersonAfter(&A(work).y);
#endif
    if (fldPlayerGetStateCategory()==0) {
        CHECK_BLOCKED(blocked);
        if (blocked!=1 && (lbl_80347440==0 || FIRST_PERSON_WALKS)) { fldPlayerSpawnFootstepEffects(work); playFootstepSound(work); }
    }
    if (lbl_8034740E<1 || lbl_8034740E>8) lbl_80347410=0.0f;
    else lbl_80347410+=fn_80290008(&V(work),&work->previousPose.position);
    CHECK_BLOCKED(blocked);
    if (blocked==0) { SCAN_INTERACTIONS(work,result); fldPlayerInteractionScanResult=result; }
    if (lbl_80347440!=-1) {
#ifdef PORT_GUEST
        if (!portFirstPersonButton((lbl_80311A60[0]->pressedButtons&0x800)!=0,work->state,A(work).y))
#endif
        if ((lbl_80311A60[0]->pressedButtons&0x800) && lbl_80346E80==0 && fldPlayerGetStateCategory()==0) {
            if (lbl_80347440==0) {
                if (cameraTryEnterFirstPerson()==1) { lbl_80347440=1; lbl_80347444=1; }
            } else { cameraTryExitFirstPerson(); lbl_80347440=2; }
        }
        fldPlayerUpdateFirstPersonVisibility(work);
    }
}

void fldPlayerInheritScriptMotion(Task *task,Work *source)
{
    Work *work; s32 i;
    for (i=0;i<4;i++) { fldPlayerStickHistory[i].x=0.0f; fldPlayerStickHistory[i].z=0.0f; }
    work=task->work;
    if (work->state<22 || work->state>25) A(work).x=0;
    if (fldPlayerSkipMotionInheritance==1) { fldPlayerSkipMotionInheritance=0; return; }
    if ((task->work->state>=1 && task->work->state<=4) || (task->work->state>=22 && task->work->state<=25)) {
        task->work->motion=source->motion; task->work->motionFrame=source->motionFrame;
        if (task->work->state>=1 && task->work->state<=4) task->work->state=1; else task->work->state=22;
        task->work->statePhase=0; actorChangeMotionByIndex(1,task->work);
    } else if (task->work->state>=7 && task->work->state<=8) {
        task->work->motion=source->motion; task->work->motionFrame=source->motionFrame; actorChangeMotionByIndex(29,task->work);
    } else if (fldPlayerGetStateCategory()==4) {
        task->work->previousMotion=source->motion; task->work->previousMotionFrame=source->motionFrame; task->work->motionBlendComplete=0;
    } else { task->work->motion=source->motion; task->work->motionFrame=source->motionFrame; task->work->motionBlendComplete=0; }
}

void objPlayerAct(UnkTask *base)
{
    Task *task=(Task *)base; s32 i; fldPlayerModelEntry *model; void *part; Work *work;
    lbl_80347454=base; P=task->work;
    switch (base->unk19[0]) {
    case 0: case 0xFE:
        cameraCreateTask(); texLoadTexList(task->work->textureList);
        for (i=1;i<8;i++) {
            model=task->work->resource->models->entries[i];
            if (model!=0) { model=(fldPlayerModelEntry *)model->textureList; if (model!=0) texLoadTexList(model); }
        }
        fldPlayerInit(task->work); scptTskInit(base); scptTskSetActorCallback(task->work,13,fldPlayerInheritScriptMotion);
        base->unk19[0]=2; break;
    case 1: case 2:
        if (lbl_80311AC0.number==0x83 && lbl_80311AC0.part=='e' && lbl_803475B0!=0) break;
        if (lbl_80311AC0.number==0) fn_80090EE8(0);
        lbl_80347408=1; lbl_803473EC=1;
        if (scptTskUpdateActor(task->work)!=0) { fadeResetIdleTimer(); cameraTryExitFirstPerson(); lbl_80347440=-1; break; }
        if (lbl_80347440!=-1) { lbl_80347408=0; lbl_803473EC=0; }
        fldPlayerApplyModelSwap(lbl_80347400); fldPlayerUpdate(task);
        work=task->work; COPY_VEC(lbl_8030A794.position,V(work)); COPY_ANGLES(lbl_8030A794.angles,A(work));
        if (lbl_80347440==-1) lbl_80347440=0;
        break;
    case 0xFF:
        if (lbl_803473FC!=0) { lbl_80347400=0x7FFFFFFF; fldPlayerApplyModelSwap(0x7FFFFFFF); }
        scptTskReleaseActor(task->work); texListRelease(task->work->textureList,0);
        for (i=1;i<9;i++) {
            model=task->work->resource->models->entries[i]; part=model->textureList;
            if (part!=0) texListRelease(part,0);
        }
        colliderListRemove(task->work->actionCollider); memFreeField(task->work->actionCollider); task->work->actionCollider=0;
        memFreeField(task->work->groundContact); memFree(task->work->interactionContacts);
        if (task->work->textureList!=0) texListRelease(task->work->textureList,0);
        cameraRequestTaskStop(); mapReleaseTaskRecordAndCollider(base); P=0;
        break;
    }
}
