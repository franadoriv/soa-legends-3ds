#include "game/field/fld_player_actions.h"

#pragma dont_inline on

typedef fldPlayerActionWork Work;
typedef fldPlayerActionVector Vec;
typedef fldPlayerActionAngles Angles;
typedef fldPlayerActionCollisionView Collision;
typedef struct fldPlayerActionInput { u32 unk0,unk4,pressedButtons; u8 unkC[8]; s16 stickX,stickY; } fldPlayerActionInput;
typedef struct fldPlayerActionWaypoint {
    Vec position; u8 unkC[12]; f32 speedOrDuration; s32 motionId,secondaryMotionOrEasing; f32 motionRateDivisor; u32 groundSelector,motionFlags;
} fldPlayerActionWaypoint;
extern fldPlayerActionInput *lbl_80311A60[];
extern Work *lbl_80347450;
typedef union fldPlayerActionGameFlags { u32 words[0x356]; struct { u8 unk0[0x84]; u32 controlFlags,interactionFlags; } fields; } fldPlayerActionGameFlags;
extern fldPlayerActionGameFlags lbl_80310B3C;
extern void *lbl_803473FC;
extern s32 lbl_80347400,lbl_80347444,lbl_80347440,lbl_80347504,lbl_8034743C;
extern f32 lbl_80347434,lbl_8034742C,lbl_80347430;
extern void actorDrawMotion(Work *),fldActorReleaseBodyCollider(UnkTask *),fldPlayerApplyModelSwap(u32),mapReleaseTaskRecordAndCollider(UnkTask *),scptTskInit(UnkTask *);
extern void texLoadTexList(void *),texListRelease(void *,s32),colliderUpdateWorldShapes(Collision *),scptTskReleaseActor(Work *);
extern s32 scptTskUpdateActor(Work *);
extern f64 atan2(f64,f64);
extern f32 fn_80291A5C(f32),fn_80290008(Vec *,Vec *),controllerGetStickMagnitude(s32,s32),padGetStickAngleDegrees(s32,s32);
extern void njUnitMatrix(void *),njRotateXYZ(void *,s32,s32,s32),njCalcPoint(void *,Vec *,Vec *);
extern s32 vecGetYawAngle(f32,f32),collisionCastSegment(Vec *,Vec *,Vec *,Collision *),fldMoveAlongSurface(Work *,s32,f32);
extern void vecAnglesFromDirection(Angles *,Vec *),vecRotatedUpOffset(Vec *,Angles *,s32,f32),fn_80290668(Vec *,Vec *,Vec *,Vec *);
extern f32 njUnitVector(Vec *);
extern s32 angleDiffWrapped16(s32,s32),memEqual(void *,void *,u32);
extern void vecAnglesFromBackwardUp(Angles *,Vec *,Vec *),vecBackwardUpFromAngles(Vec *,Vec *,Angles *),fldPlayerApplyMovingGroundAndSavePose(Work *),fldPlayerDraw(Work *),actorChangeMotionByIndex(s32,Work *),actorDrawStaticModel(Work *);
extern UnkTask *mldFindTaskById(s32);
extern void debugPrintf(const char *,...);
extern fldPlayerActionCollisionRegistration *collisionFindObjectById(u16,u16);
extern Collision *collisionContactCreate(u16,u16,s32);
extern void memFree(void *);

__declspec(section ".rodata") const Vec fldPlayerActionZeroVector={0,0,0};
typedef struct fldPlayerActionBallDiagnostics { char missingBallTask[36],missingBallTopTask[36],missingFloor[20]; } fldPlayerActionBallDiagnostics;
const fldPlayerActionBallDiagnostics fldPlayerBallDiagnostics={"Error !! Can't Search noritama Task","Error !! Can't Search tamaue Task","Floor Is Nothing !!"};
Vec fldPlayerActionProbePoints[11]={
    {-0.5f,3.0f,-0.5f},{-0.5f,3.0f,0.5f},{0.5f,3.0f,0.5f},{0.5f,3.0f,-0.5f},
    {-0.5f,0.0f,-0.5f},{-0.5f,0.0f,0.5f},{0.5f,0.0f,0.5f},{0.5f,0.0f,-0.5f},
    {-4.0f,0.0f,-4.0f},{4.0f,0.0f,-4.0f},{0.0f,0.0f,4.0f}
};
Vec fldPlayerLadderApproachOrigin,fldPlayerLadderApproachEndpoint;
s32 fldPlayerSurfaceProbeBlocked[3],fldPlayerSurfaceProbeHits[3];
fldPlayerActionWaypoint fldPlayerRopeEntryWaypoint;
s32 fldPlayerSkipLadderIdleInput;
f32 fldPlayerLadderApproachYawDegrees;
u8 fldPlayerLoopSoundId,fldPlayerLoopSoundBank;
u16 gap_80346E72;
f32 fldPlayerRopeEntryDescent;
f32 fldPlayerRopeEntryAscent[2];

/* [V] The staged booleans mirror the repeated control gate in the binary. */
#define CONTROL_GATE(result) do { s32 blocked,scriptBlocked; scriptBlocked=blocked=(result)=1; if (lbl_80347444!=1 && !(lbl_80310B3C.fields.controlFlags&0x80000000)) scriptBlocked=0; if (!scriptBlocked && lbl_80347440!=-1) blocked=0; if (!blocked && lbl_80347504!=1) (result)=0; } while (0)
#define SAVE_POSITION(w) do { (w)->previousPosition.x=(w)->position.x; (w)->previousPosition.y=(w)->position.y; (w)->previousPosition.z=(w)->position.z; } while (0)
#define RESTORE_POSITION(w) do { (w)->position.x=(w)->previousPosition.x; (w)->position.y=(w)->previousPosition.y; (w)->position.z=(w)->previousPosition.z; } while (0)
#define SET_POSITION(w,v) do { (w)->position.x=(w)->previousPosition.x=(v).x; (w)->position.y=(w)->previousPosition.y=(v).y; (w)->position.z=(w)->previousPosition.z=(v).z; } while (0)
#define WRAP_FRAME(w) do { f32 frame=(w)->previousMotionFrame+(w)->motionSpeed; u32 length; (w)->motionFrame=frame; length=(w)->motion->frameCount; if (frame>=(f32)length) (w)->motionFrame=(w)->motionFrame-(f32)length; } while (0)

void fldPlayerFootstepEffectTask(UnkTask *task)
{
    Work *work=task->unk24;
    switch ((s32)task->unk19[0]) {
    case 0: case 254:
        work->visibilityOffset=-1.0f; task->unk19[0]=1; task->unk20=-200.0f;
        /* fall through */
    case 1:
        if (work->effectFadeInControl!=-1.0f) {
            actorDrawMotion(work); work->visibilityOffset+=1.0f/work->effectFadeInDuration;
            if (work->visibilityOffset>=0.0f) { work->visibilityOffset=0.0f; task->unk19[0]=2; }
            break;
        }
        work->visibilityOffset=0.0f; task->unk19[0]=2;
        /* fall through */
    case 2:
        actorDrawMotion(work); if (work->motionWrapped==1) task->unk19[0]=255;
        if (work->effectFadeOutStartFrame<=work->motionFrame && work->effectFadeOutStartFrame+work->motionSpeed>work->motionFrame) task->unk19[0]=3;
        break;
    case 3:
        actorDrawMotion(work); work->visibilityOffset-=1.0f/work->effectFadeOutDuration;
        if (work->visibilityOffset<=-1.0f || work->motionWrapped==1) task->unk19[0]=255;
        break;
    case 255: fldActorReleaseBodyCollider(task); break;
    }
}

void playersub(UnkTask *task)
{
    Work *work=task->unk24;
    switch ((s32)task->unk19[0]) {
    case 0: case 254:
        if (work->textureList) texLoadTexList(work->textureList);
        task->unk19[0]=1; work->position.x=100000.0f; work->position.y=100000.0f; work->position.z=100000.0f;
        colliderUpdateWorldShapes(work->bodyCollider); scptTskInit(task); break;
    case 1: scptTskUpdateActor(work); break;
    case 255:
        if (lbl_803473FC) { s32 sentinel=0x7FFFFFFF; lbl_80347400=sentinel; fldPlayerApplyModelSwap(sentinel); }
        scptTskReleaseActor(task->unk24);
        if (work->textureList) texListRelease(work->textureList,0);
        mapReleaseTaskRecordAndCollider(task); break;
    }
}

void untei(UnkTask *task) { if (task->unk19[0]==255) fldActorReleaseBodyCollider(task); }
void rope2(UnkTask *task) { if (task->unk19[0]==255) fldActorReleaseBodyCollider(task); }
void rope1(UnkTask *task) { if (task->unk19[0]==255) fldActorReleaseBodyCollider(task); }
void hasigo3(UnkTask *task) { if (task->unk19[0]==255) fldActorReleaseBodyCollider(task); }
void hasigo2(UnkTask *task) { if (task->unk19[0]==255) fldActorReleaseBodyCollider(task); }
void hasigo1(UnkTask *task) { if (task->unk19[0]==255) fldActorReleaseBodyCollider(task); }
/* [V] The reference body is a single blr. */
void plaDefaultAct(UnkTask *task) {}

/* NON_MATCHING: fldPlayerClassifyStickDirection - input-angle instructions agree but scalar-pool relocation comparisons differ */
s32 fldPlayerClassifyStickDirection(Work *work,s32 angle)
{
    f32 vertical=-lbl_80311A60[0]->stickY,horizontal=lbl_80311A60[0]->stickX;
    s32 direction=(u16)(work->angles.y-angle-0x4000-(s32)(10430.381f*(f32)atan2(vertical,horizontal)));
    if (fn_80291A5C((f32)lbl_80311A60[0]->stickX*(f32)lbl_80311A60[0]->stickX+(f32)-lbl_80311A60[0]->stickY*(f32)-lbl_80311A60[0]->stickY)>10.0f) {
        if (direction<0x2000 || direction>=0xE000) return 0;
        if (direction>=0x2000 && direction<0x6000) return 1;
        if (direction>=0x6000 && direction<0xA000) return 2;
        if (direction>=0xA000 && direction<0xE000) return 3;
    }
    return -1;
}

/* NON_MATCHING: fldPlayerClassifyLadderApproach - Y-component scratch registers and signed-conversion pool relocation remain after a bounded permuter run and three local probes */
s32 fldPlayerClassifyLadderApproach(Vec *position,Angles *angles,Vec *target)
{
    f32 matrix[4][4]; Vec result,local; s32 angle; f32 verticalOffset; s32 direction;
    njUnitMatrix(matrix); njRotateXYZ(matrix,angles->x,angles->y,angles->z);
    local.x=0.0f; local.y=0.0f; local.z=lbl_80349D74; njCalcPoint(matrix,&local,&result);
    { f32 endpoint=result.x+position->x,source=position->x,aim=target->x; fldPlayerLadderApproachOrigin.x=source; local.x=aim-endpoint; fldPlayerLadderApproachEndpoint.x=endpoint; }
    { f32 source=position->y,aim=target->y,endpoint=result.y+source; verticalOffset=aim-endpoint; fldPlayerLadderApproachOrigin.y=source; local.y=verticalOffset; fldPlayerLadderApproachEndpoint.y=endpoint; }
    { f32 source=position->z,aim=target->z,endpoint=result.z+source; fldPlayerLadderApproachOrigin.z=source; local.z=aim-endpoint; fldPlayerLadderApproachEndpoint.z=endpoint; }
    angle=vecGetYawAngle(local.x,local.z); direction=(u16)(angle-angles->y+0x8000);
    fldPlayerLadderApproachYawDegrees=lbl_80349D5C*(f32)direction;
    if (direction<0x2AAA || direction>=0xD555) return 0;
    if (direction>=0x2AAA && direction<0x4000) return 1;
    if (direction>=0x471C && direction<0xB8E3) return 2;
    if (direction>=0xB8E3 && direction<0xD555) return 3;
    return angle;
}

#define PROBE_POINT(index) do { if (index!=0) collision=*work->groundContact; start.x=8.0f*work->up.x+(work->position.x+probes[index].x); start.y=8.0f*work->up.y+(work->position.y+probes[index].y); start.z=8.0f*work->up.z+(work->position.z+probes[index].z); end.x=start.x-16.0f*work->up.x; end.y=start.y-16.0f*work->up.y; end.z=start.z-16.0f*work->up.z; fldPlayerSurfaceProbeBlocked[index]=0; fldPlayerSurfaceProbeHits[index]=collisionCastSegment(&points[index],&start,&end,&collision); if (fldPlayerSurfaceProbeHits[index] && (collision.surfaceFlags&0x4800)==0x4800) { fldPlayerSurfaceProbeHits[index]=0; fldPlayerSurfaceProbeBlocked[index]=1; } } while (0)
#define FALLBACK_POINT(index) do { if (!fldPlayerSurfaceProbeHits[index]) { points[index].x=work->position.x+probes[index].x; points[index].y=work->position.y+probes[index].y; points[index].z=work->position.z+probes[index].z; } } while (0)
/* NON_MATCHING: fldPlayerFitSurfaceFromProbes - probe-table bases, collision-copy scheduling and saved registers differ */
void fldPlayerFitSurfaceFromProbes(Work *work)
{
    Vec *probes=&fldPlayerActionProbePoints[8];
    Vec points[3]; Collision collision; Vec start,end; Angles normal;
    collision=*work->groundContact;
    vecAnglesFromDirection(&normal,&work->up);
    vecRotatedUpOffset(&probes[0],&normal,work->angles.y+0x1800,4.0f);
    vecRotatedUpOffset(&probes[1],&normal,work->angles.y-0x1800,4.0f);
    vecRotatedUpOffset(&probes[2],&normal,work->angles.y+0x8000,4.0f);
    PROBE_POINT(0); PROBE_POINT(1); PROBE_POINT(2);
    if (fldPlayerSurfaceProbeHits[0] && fldPlayerSurfaceProbeHits[1] && fldPlayerSurfaceProbeHits[2]) {
        fn_80290668(&points[0],&points[1],&points[2],&work->up); njUnitVector(&work->up);
        start.x=8.0f*work->up.x+work->position.x; start.y=8.0f*work->up.y+work->position.y; start.z=8.0f*work->up.z+work->position.z;
        end.x=start.x-16.0f*work->up.x; end.y=start.y-16.0f*work->up.y; end.z=start.z-16.0f*work->up.z;
        collisionCastSegment(&work->position,&start,&end,work->groundContact);
    }
    FALLBACK_POINT(0); FALLBACK_POINT(1); FALLBACK_POINT(2);
    probes[0].x=points[0].x; probes[0].y=points[0].y; probes[0].z=points[0].z;
    probes[1].x=points[1].x; probes[1].y=points[1].y; probes[1].z=points[1].z;
    probes[2].x=points[2].x; probes[2].y=points[2].y; probes[2].z=points[2].z;
}

/* NON_MATCHING: fldPlayerMoveOnSurfaceFromStick - speed multiply operand order and coefficient temporaries differ */
f32 fldPlayerMoveOnSurfaceFromStick(Work *work)
{
    f32 speed,factor; s32 angle,magnitude;
    SAVE_POSITION(work); speed=lbl_80347434*(0.0078125f*controllerGetStickMagnitude(0,10));
    if (speed!=0.0f) {
        angle=angleDiffWrapped16(0,(s32)(182.04445f*padGetStickAngleDegrees(0,10))); factor=0.8f; magnitude=angle; if (magnitude<0) magnitude=-magnitude;
        speed*=factor*((f32)(0x8000-magnitude)/32768.0f)+0.2f;
        if (!fldMoveAlongSurface(work,angle/32,speed)) { RESTORE_POSITION(work); }
        SAVE_POSITION(work); vecAnglesFromBackwardUp(&work->angles,&work->backward,&work->up);
    }
    return speed;
}

/* NON_MATCHING: fldPlayerStateSurfaceRun - the staged control gate uses immediate loads instead of register copies */
void fldPlayerStateSurfaceRun(Work *work)
{
    s32 gate;
    fldPlayerApplyMovingGroundAndSavePose(work); work->motionSpeed=work->movementSpeed/1.1f; work->motionBlendStep=0.33333334f; fldPlayerDraw(work);
    CONTROL_GATE(gate); if (!gate) work->movementSpeed=fldPlayerMoveOnSurfaceFromStick(work);
    CONTROL_GATE(gate); if (!gate) {
        if (memEqual(&work->position,&work->previousPosition,0x24)==1 && work->movementSpeed==0.0f) {
            if (++lbl_8034743C>=5) {
                work->state=22; work->statePhase=16; work->attachmentMode=0; work->rotationOffset.z=0; actorChangeMotionByIndex(1,work); lbl_8034743C=0;
            }
        } else if (work->movementSpeed<=lbl_8034742C) {
            work->state=24; work->statePhase=0; work->attachmentMode=0; work->rotationOffset.z=0; actorChangeMotionByIndex(10,work); WRAP_FRAME(work);
        }
    }
}

/* NON_MATCHING: fldPlayerStateSurfaceJog - the staged control gate uses immediate loads instead of register copies */
void fldPlayerStateSurfaceJog(Work *work)
{
    s32 gate;
    fldPlayerApplyMovingGroundAndSavePose(work); work->motionSpeed=work->movementSpeed/0.7f; work->motionBlendStep=0.33333334f; fldPlayerDraw(work);
    CONTROL_GATE(gate); if (!gate) work->movementSpeed=fldPlayerMoveOnSurfaceFromStick(work);
    CONTROL_GATE(gate); if (!gate) {
        if (memEqual(&work->position,&work->previousPosition,0x24)==1 && work->movementSpeed==0.0f) {
            if (++lbl_8034743C>=5) { work->state=22; work->statePhase=16; actorChangeMotionByIndex(1,work); lbl_8034743C=0; }
        } else if (work->movementSpeed<=lbl_80347430) {
            work->state=23; work->statePhase=0; actorChangeMotionByIndex(2,work); WRAP_FRAME(work);
        } else if (work->movementSpeed>lbl_8034742C) {
            work->state=25; work->statePhase=0; actorChangeMotionByIndex(3,work); WRAP_FRAME(work);
        }
    }
}

/* NON_MATCHING: fldPlayerStateSurfaceWalk - the staged control gate uses immediate loads instead of register copies */
void fldPlayerStateSurfaceWalk(Work *work)
{
    s32 gate;
    fldPlayerApplyMovingGroundAndSavePose(work); work->motionSpeed=work->movementSpeed/0.4f; work->motionBlendStep=0.33333334f; fldPlayerDraw(work);
    CONTROL_GATE(gate); if (!gate) work->movementSpeed=fldPlayerMoveOnSurfaceFromStick(work);
    CONTROL_GATE(gate); if (!gate) {
        if (memEqual(&work->position,&work->previousPosition,0x24)==1 && work->movementSpeed==0.0f) {
            if (++lbl_8034743C>=5) { work->state=22; work->statePhase=16; actorChangeMotionByIndex(1,work); lbl_8034743C=0; }
        } else if (work->movementSpeed>lbl_80347430) {
            work->state=24; work->statePhase=0; actorChangeMotionByIndex(10,work); WRAP_FRAME(work);
        }
    }
}

/* NON_MATCHING: fldPlayerStateSurfaceIdle - the staged control gate uses immediate loads instead of register copies */
void fldPlayerStateSurfaceIdle(Work *work)
{
    s32 gate;
    switch (work->statePhase) {
    case 0:
        work->rotationOffset.x=work->angles.x; work->rotationOffset.y=work->angles.y; work->rotationOffset.z=work->angles.z; vecBackwardUpFromAngles(&work->backward,&work->up,&work->rotationOffset); fldPlayerFitSurfaceFromProbes(work); work->statePhase=16;
        /* fall through */
    case 16:
        fldMoveAlongSurface(work,0,0.0f); vecAnglesFromBackwardUp(&work->angles,&work->backward,&work->up); fldPlayerDraw(work);
        CONTROL_GATE(gate);
        if (!gate && controllerGetStickMagnitude(0,0)>=10.0f) { work->state=23; work->statePhase=0; actorChangeMotionByIndex(2,work); work->motionFrame=16.0f; }
        break;
    }
}

/* NON_MATCHING: kisiue - instructions agree but the distance literal has a different pool relocation */
void kisiue(UnkTask *task)
{
    Work *work=task->unk24; f32 ownY,playerY;
    switch ((s32)task->unk19[0]) {
    case 0: case 254: colliderUpdateWorldShapes(work->bodyCollider); scptTskInit(task); task->unk19[0]=1; break;
    case 1:
        if (!scptTskUpdateActor(work) && work->bodyCollider) {
            ownY=work->position.y; playerY=lbl_80347450->position.y;
            lbl_80347450->position.y=0.0f; work->position.y=0.0f; work->bodyCollider->body.object.actorWork=0;
            if (30.0f>fn_80290008(&work->position,&lbl_80347450->position)) work->bodyCollider->body.object.flags&=~0x8000;
            work->position.y=ownY; lbl_80347450->position.y=playerY; colliderUpdateWorldShapes(work->bodyCollider);
        }
        break;
    case 255:
        scptTskReleaseActor(work); fldActorReleaseBodyCollider(task); if (work->textureList) texListRelease(work->textureList,0); mapReleaseTaskRecordAndCollider(task); break;
    }
}

#define PARAM(resource,index) ((resource)->parameters->count>(index) ? (resource)->parameters->values[index] : 0)
/* NON_MATCHING: tamaue - counted-parameter conversions, flag normalization and setup register allocation differ */
void tamaue(UnkTask *task)
{
    Work *work=task->unk24,*other; UnkTask *found;
    s32 bit;
    found=mldFindTaskById(PARAM(work->resource,8));
    if (!found) debugPrintf(fldPlayerBallDiagnostics.missingBallTask);
    other=found->unk24;
    switch (task->unk19[0]) {
    case 0: case 254: {
        fldPlayerActionCollisionRegistration *collision;
        if (work->textureList) texLoadTexList(work->textureList);
        collision=collisionFindObjectById(0xFFFF,work->actorId); collision->position=&work->position; collision->angles=&work->angles;
        bit=PARAM(other->resource,12);
        if (bit!=-1) {
            if (lbl_80310B3C.words[(u32)bit/32]&(1U<<(bit&31))) {
                other->position.x=other->previousPosition.x=(f32)PARAM(other->resource,8);
                other->position.y=other->previousPosition.y=(f32)PARAM(other->resource,9);
                other->position.z=other->previousPosition.z=(f32)PARAM(other->resource,10);
                work->position.x=work->previousPosition.x=other->position.x;
                work->position.y=work->previousPosition.y=12.0f+other->position.y;
                work->position.z=work->previousPosition.z=other->position.z;
            } else { SET_POSITION(work,work->resource->initialPosition); SET_POSITION(other,other->resource->initialPosition); }
        }
        scptTskInit(task); task->unk19[0]=1; break;
    }
    case 1: if (!scptTskUpdateActor(task->unk24)) colliderUpdateWorldShapes(work->bodyCollider); break;
    case 255:
        scptTskReleaseActor(task->unk24); if (work->textureList) texListRelease(work->textureList,0); fldActorReleaseBodyCollider(task); break;
    }
}

/* NON_MATCHING: noritama - work-pointer register lifetime differs at the update and cleanup entries */
void noritama(UnkTask *task)
{
    s32 state=task->unk19[0]; Work *work=task->unk24;
    switch (state) {
    case 0: case 254:
        if (work->textureList) texLoadTexList(work->textureList);
        work->groundContact=collisionContactCreate(0xFFFF,0xFFFF,1); SAVE_POSITION(work);
        work->actionAngles.x=0; work->actionAngles.y=work->angles.y; work->actionAngles.z=work->angles.z;
        work->bodyCollider->angles=&work->actionAngles; scptTskInit(task); task->unk19[0]=1; break;
    case 1:
        if (!scptTskUpdateActor(work)) {
            colliderUpdateWorldShapes(work->bodyCollider); work->actionAngles.x=0; work->actionAngles.y=work->angles.y; work->actionAngles.z=work->angles.z; actorDrawStaticModel(work);
        }
        break;
    case 255:
        if (!scptTskUpdateActor(work)) { if (work->textureList) texListRelease(work->textureList,0); memFree(work->groundContact); fldActorReleaseBodyCollider(task); }
        break;
    }
}

extern Collision *lbl_80347414,*lbl_8034741C;
extern struct { u8 unk0[0x10]; Vec position; s32 unk1C,yaw; } lbl_80311970;
extern void cameraSetFirstPersonAllowed(s32),scptMoveAlongPath(u16,s32,fldPlayerActionWaypoint *,...);
extern void scptStartActorRotateTo(u16,Vec *,s32,s32,s32,s32),scptStartActorRelease(u16);
extern u32 sndPlaySequence(s32,s32,s32);
extern void sndStopHandle(u32),fldStartDecayingVerticalShake(s32,s32,f32,f32);
extern s32 fldPlayerFindWalkableGround(Vec *,Collision *);
extern f64 __fabs(f64);

#define EVENT_COMMAND(command,collision,id) do { (command).position.x=(collision)->position->x; (command).position.y=(collision)->position->y; (command).position.z=(collision)->position->z; (command).speedOrDuration=0.7f; (command).motionId=2; (command).secondaryMotionOrEasing=0x7FFFFFFF; (command).motionRateDivisor=1.0f; (command).groundSelector=id; (command).motionFlags=1; scptMoveAlongPath(0xFFFF,1,&(command)); } while (0)
#define EVENT_ANGLE(vector,value,timer) do { (vector).x=0.0f; (vector).y=0.005493164f*(f32)(u16)(value); (vector).z=0.0f; scptStartActorRotateTo(0xFFFF,&(vector),timer,2,0x7FFFFFFF,200); } while (0)
#define EVENT_ANGLE_SIGNED(vector,value,timer) do { s32 eventYaw=(u16)(value); (vector).x=0.0f; (vector).y=0.005493164f*(f32)eventYaw; (vector).z=0.0f; scptStartActorRotateTo(0xFFFF,&(vector),timer,2,0x7FFFFFFF,200); } while (0)
#define STOP_PLAYER_AUDIO() do { Work *player=lbl_80347450; if (player->loopSoundActive==1) { sndStopHandle(player->loopSoundHandle); player->loopSoundActive=0; } } while (0)
#define POSITION_FLAG(bitIndex,xIndex,yIndex,zIndex) do { s32 bit=PARAM(other->resource,bitIndex); if (bit!=-1) { u32 word=(u32)bit/32,mask=1U<<(bit&31); lbl_80310B3C.words[word]&=~mask; parameter.x=(f32)PARAM(other->resource,xIndex); parameter.y=(f32)PARAM(other->resource,yIndex); parameter.z=(f32)PARAM(other->resource,zIndex); if (fn_80290008(&parameter,&other->position)<=2.0f || (lbl_80310B3C.words[word]&mask)) lbl_80310B3C.words[word]|=mask; } } while (0)

/* NON_MATCHING: fldPlayerStateRideBall - command, diagnostic-base, signed-angle and state-temporary scheduling differs */
void fldPlayerStateRideBall(Work *work)
{
    f32 matrix[4][4];
    fldPlayerActionWaypoint initial,forward,side,finish;
    Vec input,delta,parameter,angle0,angle1,angle2,angle3;
    Work *other,*player;
    Collision *collision; UnkTask *found;
    s32 direction;
    work->motionSpeed=1.0f; work->motionBlendStep=0.2f; fldPlayerDraw(work);
    switch (work->statePhase) {
    case 0: {
        s32 yaw;
        work->loopSoundActive=0; cameraSetFirstPersonAllowed(0);
        EVENT_COMMAND(initial,lbl_80347414,lbl_80347414->body.object.actorId);
        yaw=lbl_80347414->angles->y;
        if ((f32)__fabs((f32)((s32)(u16)yaw-(s32)(u16)work->angles.y))>24576.0f) {
            EVENT_ANGLE_SIGNED(angle0,yaw+0x8000,5);
        } else { EVENT_ANGLE_SIGNED(angle1,yaw,5); }
        scptStartActorRelease(0xFFFF);
        found=mldFindTaskById((s32)lbl_80347414->body.object.actorId); work->ballTopTask=found;
        if (!found) debugPrintf(fldPlayerBallDiagnostics.missingBallTopTask);
        other=work->ballTopTask->unk24;
        found=mldFindTaskById(PARAM(other->resource,8)); work->ballTask=found;
        if (!found) debugPrintf(fldPlayerBallDiagnostics.missingBallTask);
        actorChangeMotionByIndex(37,work); work->statePhase=1; break;
    }
    case 1:
        direction=fldPlayerClassifyStickDirection(work,lbl_80311970.yaw);
        if (direction==0) {
            collision=fldPlayerFindBallTransferTarget(work,work->bodyCollider,work->angles.y,0); work->interactionContacts->ballTransferTarget=collision;
            if (collision) {
                collision=work->interactionContacts->ballTransferTarget; lbl_80347414=collision;
                if (collision->body.object.kind==40) { work->state=21; work->statePhase=0; }
                else if (collision->body.object.kind==20 && collision->body.object.actorWork==0) {
                    EVENT_COMMAND(forward,collision,collision->body.object.actorId); scptStartActorRelease(0xFFFF); work->statePhase=5;
                }
            } else if (fldPlayerTestBallStepHeight(work->angles.y,work->ballTask->unk24)==1) { actorChangeMotionByIndex(38,work); work->statePhase=3; }
        } else if (direction==1 || direction==3) {
            collision=fldPlayerFindBallTransferTarget(work,work->bodyCollider,work->angles.y+(direction==1 ? -0x4000:0x4000),0); work->interactionContacts->ballTransferTarget=collision;
            if (collision) {
                collision=work->interactionContacts->ballTransferTarget; lbl_80347414=collision;
                if (collision->body.object.kind==40) { work->state=21; work->statePhase=0; }
                else if (collision->body.object.kind==20 && collision->body.object.actorWork==0) {
                    EVENT_COMMAND(side,collision,collision->body.object.actorId); scptStartActorRelease(0xFFFF); work->statePhase=5;
                }
            }
        } else if (direction==2) { EVENT_ANGLE_SIGNED(angle2,work->angles.y+0x8000,5); scptStartActorRelease(0xFFFF); }
        break;
    case 3: {
        fldPlayerActionMotion *motion=work->resource->motions->count>38 ? work->resource->motions->entries[38] : 0;
        u32 extra=work->motionBlendComplete==1 ? 0:5;
        work->effectFadeInControl=114.59158f/(f32)(motion->frameCount+extra);
        work->effectFadeInDuration=24.0f/(f32)(motion->frameCount+extra);
        work->effectFadeOutStartFrame=1.5f; work->effectFadeOutDuration=1.5f;
        other=work->ballTopTask->unk24;
        if ((f32)__fabs((f32)((s32)(u16)work->angles.y-(s32)(u16)other->angles.y))>16384.0f) work->effectFadeInControl=-work->effectFadeInControl;
        if (fldPlayerTestBallStepHeight(work->angles.y,work->ballTask->unk24)!=1) { work->statePhase=1; actorChangeMotionByIndex(37,work); break; }
        player=lbl_80347450;
        { s32 changed=1;
          if (fldPlayerLoopSoundBank==5 && fldPlayerLoopSoundId==2) changed=0;
          if (player->loopSoundActive!=1 || changed) {
              if (player->loopSoundActive==1 && changed && player->loopSoundActive==1) { sndStopHandle(player->loopSoundHandle); player->loopSoundActive=0; }
              player->loopSoundHandle=sndPlaySequence(15,5,2); fldPlayerLoopSoundBank=5; fldPlayerLoopSoundId=2; player->loopSoundActive=1;
          }
        }
        work->statePhase=4;
        /* fall through */
    }
    case 4:
        njUnitMatrix(matrix); njRotateXYZ(matrix,0,work->angles.y,0);
        input.x=0.0f; input.y=0.0f; input.z=work->effectFadeInDuration; njCalcPoint(matrix,&input,&delta);
        other=work->ballTask->unk24;
        other->angles.x-=(s32)(182.04445f*work->effectFadeInControl);
        other->previousPosition.x+=delta.x; other->previousPosition.y=other->position.y+delta.y; other->previousPosition.z+=delta.z;
        input=other->previousPosition;
        other->groundContact->slotId=0xFFFF; other->groundContact->objectId=0xFFFF;
        if (fldPlayerFindWalkableGround(&other->previousPosition,other->groundContact)!=1) debugPrintf(fldPlayerBallDiagnostics.missingFloor);
        other->position.x=other->previousPosition.x;
        if (other->position.y-work->effectFadeOutStartFrame>12.0f+other->previousPosition.y) { other->position.y-=work->effectFadeOutStartFrame; work->effectFadeOutStartFrame+=1.5f; }
        else {
            if (work->effectFadeOutStartFrame!=1.5f) {
                f32 strength=50.0f;
                work->effectFadeOutStartFrame=1.5f; sndPlaySequence(15,5,4);
                if (work) { f32 distance=fn_80290008(&work->position,&lbl_80311970.position); if (distance>1.0f) strength/=fn_80291A5C(distance); }
                strength=(f32)__fabs(strength); if (strength>3.0f) strength=3.0f;
                fldStartDecayingVerticalShake(0,2,strength,0.9f);
            }
            other->position.y=12.0f+other->previousPosition.y;
        }
        other->position.z=other->previousPosition.z; colliderUpdateWorldShapes(other->bodyCollider);
        player=work->ballTopTask->unk24;
        player->position.x=other->position.x; player->position.y=12.0f+other->position.y; player->position.z=other->position.z; colliderUpdateWorldShapes(player->bodyCollider);
        work->position.x=other->position.x;
        if (work->position.y-work->effectFadeOutDuration>12.0f+other->position.y) { work->position.y-=1.5f+work->effectFadeOutDuration; work->effectFadeOutDuration+=1.5f; }
        else work->position.y=12.0f+other->position.y;
        work->position.z=other->position.z;
        if (work->motionWrapped!=1) break;
        if (work->position.y!=12.0f+other->position.y) work->position.y=12.0f+other->position.y;
        if (fldPlayerClassifyStickDirection(work,lbl_80311970.yaw)!=0) { work->statePhase=1; actorChangeMotionByIndex(37,work); STOP_PLAYER_AUDIO(); }
        else {
            collision=fldPlayerFindBallTransferTarget(work,work->bodyCollider,work->angles.y,0); work->interactionContacts->ballTransferTarget=collision;
            if (collision) {
                collision=work->interactionContacts->ballTransferTarget; lbl_80347414=collision;
                if (collision->body.object.kind==40) { work->state=21; work->statePhase=0; sndPlaySequence(15,5,3); }
                else if (collision->body.object.kind==20) {
                    if (collision->body.object.actorWork==0) { EVENT_COMMAND(finish,collision,work->groundContact->objectId); scptStartActorRelease(0xFFFF); work->statePhase=5; }
                    else { work->statePhase=1; actorChangeMotionByIndex(37,work); }
                    sndPlaySequence(15,5,3);
                } else { work->statePhase=1; actorChangeMotionByIndex(37,work); }
                STOP_PLAYER_AUDIO();
            } else { actorChangeMotionByIndex(38,work); work->statePhase=3; }
        }
        POSITION_FLAG(11,8,9,10); POSITION_FLAG(16,13,14,15); POSITION_FLAG(20,17,18,19);
        break;
    case 5:
        cameraSetFirstPersonAllowed(1); actorChangeMotionByIndex(1,work); work->angles.x=0; work->angles.z=0; work->state=1; work->statePhase=0; break;
    }
}

extern void njTranslate(void *,f32,f32,f32),colliderListRemove(Collision *),memFreeField(void *);
extern Collision *colliderCreateBox(Vec *),*collisionFindFirstHit(Collision *),*colliderFindNextHit(Collision *,Collision *);
extern f32 njInnerProduct(Vec *,Vec *);
extern f64 acos(f64);
extern f32 lbl_80347438,lbl_80347420;
extern f32 fldPlayerMoveFromStickTowardTarget(Work *,Vec *);
extern void fldPlayerResolveMovementCollisions(Work *),fldActorDrawShadow(Work *),fldActorDrawWithPlayerPause(Work *);
extern s32 lbl_803474F4,lbl_80347578,lbl_80347404;
extern s32 fldPlayerGetCharacterIndex(void),collisionSnapPointToObjectSurface(Vec *,Collision *,u16,u16);
extern void *memCopy(void *,void *,u32);
extern void motionSamplePoseOffset(fldPlayerActionPose *,Work *,fldPlayerActionMotion *,f32);

s32 fldPlayerTestBallStepHeight(s32 yaw,Work *work)
{
    f32 matrix[4][4]; Vec input,delta; s32 result;
    njUnitMatrix(matrix); njRotateXYZ(matrix,0,yaw,0);
    input.x=0.0f; input.y=0.0f; input.z=lbl_80349DB4; njCalcPoint(matrix,&input,&delta);
    input.x=work->position.x+delta.x; input.y=lbl_80349DB4+(work->position.y+delta.y); input.z=work->position.z+delta.z;
    result=1; work->groundContact->slotId=0xFFFF; work->groundContact->objectId=0xFFFF; fldPlayerFindWalkableGround(&input,work->groundContact);
    if (1.0f+work->position.y<input.y) result=0;
    return result;
}

/* NON_MATCHING: fldPlayerFindBallTransferTarget - zero-vector copy scheduling and collision-iterator/result registers differ */
Collision *fldPlayerFindBallTransferTarget(Work *work,Collision *source,s32 yaw,s32 mode)
{
    f32 matrix[4][4]; Vec output,zero=fldPlayerActionZeroVector;
    Collision *created,*candidate,*result;
    created=colliderCreateBox(fldPlayerActionProbePoints); created->body.object.mask=0x8000; created->body.object.kind=47;
    created->body.object.actorId=work->resource->actorId;
    njUnitMatrix(matrix); njTranslate(matrix,source->position->x,source->position->y,source->position->z);
    njRotateXYZ(matrix,source->angles->x,yaw,source->angles->z);
    njTranslate(matrix,0.0f,0.0f,24.0f); njCalcPoint(matrix,&zero,&output);
    created->position->x=output.x; created->position->y=output.y; created->position->z=output.z;
    created->angles->x=source->angles->x; created->angles->y=source->angles->y; created->angles->z=source->angles->z;
    colliderUpdateWorldShapes(created); result=0; candidate=collisionFindFirstHit(created);
    if (candidate) do {
        if (candidate->body.object.kind==40 || candidate->body.object.kind==20 || candidate->body.object.kind==29) { result=candidate; break; }
        candidate=colliderFindNextHit(created,candidate);
    } while (candidate);
    if (result && mode==1 && lbl_80347414->body.object.kind!=29) {
        njUnitMatrix(matrix); njRotateXYZ(matrix,work->angles.x,work->angles.y,work->angles.z);
        zero.z=1.0f; njCalcPoint(matrix,&zero,&output);
        zero.x=result->position->x-work->position.x; zero.y=result->position->y-work->position.y; zero.z=result->position->z-work->position.z;
        njUnitVector(&zero);
        { s32 angle=(u16)(s32)(10430.381f*(f32)acos(njInnerProduct(&output,&zero))); if (angle>0x2000) result=0; }
    }
    colliderListRemove(created); memFreeField(created); return result;
}

#define DAMP_ROLL(w) do { if ((w)->rollDegrees!=0.0f && (w)->rotationOffset.z!=0) { if ((w)->rollDegrees<0.0f) { (w)->rollDegrees+=2.0; if ((w)->rollDegrees>0.0f) (w)->rollDegrees=0.0f; } else { (w)->rollDegrees-=2.0; if ((w)->rollDegrees<0.0f) (w)->rollDegrees=0.0f; } (w)->rotationOffset.z=(s32)(182.04445f*(w)->rollDegrees); (w)->attachmentMode=1; } else (w)->attachmentMode=0; } while (0)
#define SAVE_ANGLES(w) do { (w)->previousAngles.x=(w)->angles.x; (w)->previousAngles.y=(w)->angles.y; (w)->previousAngles.z=(w)->angles.z; } while (0)
#define PREPARE_POSE(w,saved,delta) do { memCopy(&(saved),&(w)->position,0x24); memCopy(&(w)->position,&(w)->previousPosition,0x24); fldActorDrawShadow(w); motionSamplePoseOffset(&(delta),w,(w)->motion,(w)->motionFrame); fldActorDrawWithPlayerPause(w); lbl_80347404=1; memCopy(&(w)->position,&(saved),0x24); } while (0)
#define APPLY_POSE(w,d) do { (w)->position.x=(w)->previousPosition.x+(d).position.x; (w)->position.y=(w)->previousPosition.y+(d).position.y; (w)->position.z=(w)->previousPosition.z+(d).position.z; (w)->angles.x=(w)->previousAngles.x+(d).angles.x; (w)->angles.y=(w)->previousAngles.y+(d).angles.y; (w)->angles.z=(w)->previousAngles.z+(d).angles.z; } while (0)
#define ANIMATION_POSE(w,saved,delta) do { PREPARE_POSE(w,saved,delta); APPLY_POSE(w,delta); } while (0)

/* NON_MATCHING: fldPlayerStateRun - the control gate, speed scaling and roll-conversion temporaries differ */
void fldPlayerStateRun(Work *work)
{
    Vec previous; s32 gate; f32 roll;
    previous.x=work->previousPosition.x; previous.y=work->previousPosition.y; previous.z=work->previousPosition.z;
    fldPlayerApplyMovingGroundAndSavePose(work); work->motionSpeed=(work->movementSpeed/1.1f)*lbl_80347438; work->motionBlendStep=0.33333334f/lbl_80347438;
    roll=lbl_80347420*((f32)lbl_80311A60[0]->stickX*0.0078125f);
    if (roll!=0.0f) { work->attachmentMode=1; work->rotationOffset.z=(s32)(182.04445f*roll); work->rollDegrees=roll; }
    fldPlayerDraw(work); CONTROL_GATE(gate); if (!gate) work->movementSpeed=fldPlayerMoveFromStickTowardTarget(work,&previous);
    fldPlayerResolveMovementCollisions(work); CONTROL_GATE(gate); if (!gate) {
        if (memEqual(&work->position,&work->previousPosition,0x24)==1 && work->movementSpeed==0.0f) {
            if (++lbl_8034743C>=5) { work->state=1; work->statePhase=0; work->attachmentMode=0; actorChangeMotionByIndex(1,work); lbl_8034743C=0; }
        } else if (work->movementSpeed<=lbl_8034742C) { work->state=3; work->statePhase=0; work->attachmentMode=0; actorChangeMotionByIndex(10,work); WRAP_FRAME(work); }
    }
}

/* NON_MATCHING: fldPlayerStateJog - the control gate and double-precision roll-decay temporaries differ */
void fldPlayerStateJog(Work *work)
{
    Vec previous; s32 gate;
    previous.x=work->previousPosition.x; previous.y=work->previousPosition.y; previous.z=work->previousPosition.z;
    fldPlayerApplyMovingGroundAndSavePose(work); work->motionSpeed=(work->movementSpeed/0.7f)*lbl_80347438; work->motionBlendStep=0.33333334f/lbl_80347438;
    DAMP_ROLL(work); fldPlayerDraw(work); CONTROL_GATE(gate); if (!gate) work->movementSpeed=fldPlayerMoveFromStickTowardTarget(work,&previous);
    fldPlayerResolveMovementCollisions(work); CONTROL_GATE(gate); if (!gate) {
        if (memEqual(&work->position,&work->previousPosition,0x24)==1 && work->movementSpeed==0.0f) {
            if (++lbl_8034743C>=5) { work->state=1; work->statePhase=0; actorChangeMotionByIndex(1,work); lbl_8034743C=0; }
        } else if (work->movementSpeed<=lbl_80347430) { work->state=2; work->statePhase=0; actorChangeMotionByIndex(2,work); WRAP_FRAME(work); }
        else if (work->movementSpeed>lbl_8034742C) { work->state=4; work->statePhase=0; actorChangeMotionByIndex(3,work); WRAP_FRAME(work); }
    }
}

/* NON_MATCHING: fldPlayerStateWalk - the control gate and double-precision roll-decay temporaries differ */
void fldPlayerStateWalk(Work *work)
{
    Vec previous; s32 gate;
    previous.x=work->previousPosition.x; previous.y=work->previousPosition.y; previous.z=work->previousPosition.z;
    fldPlayerApplyMovingGroundAndSavePose(work); work->motionSpeed=(work->movementSpeed/0.4f)*lbl_80347438; work->motionBlendStep=0.33333334f/lbl_80347438;
    DAMP_ROLL(work); fldPlayerDraw(work); CONTROL_GATE(gate); if (!gate) work->movementSpeed=fldPlayerMoveFromStickTowardTarget(work,&previous);
    fldPlayerResolveMovementCollisions(work); CONTROL_GATE(gate); if (!gate) {
        if (memEqual(&work->position,&work->previousPosition,0x24)==1 && work->movementSpeed==0.0f) {
            if (++lbl_8034743C>=5) { work->state=1; work->statePhase=0; actorChangeMotionByIndex(1,work); lbl_8034743C=0; }
        } else if (work->movementSpeed>lbl_80347430) { work->state=3; work->statePhase=0; actorChangeMotionByIndex(10,work); WRAP_FRAME(work); }
    }
}

/* NON_MATCHING: fldPlayerStateIdle - the control gate and double-precision roll-decay temporaries differ */
void fldPlayerStateIdle(Work *work)
{
    s32 gate;
    fldPlayerApplyMovingGroundAndSavePose(work); work->movementSpeed=0.0f; work->motionSpeed=1.0f;
    if (lbl_803474F4>=900) { if (!fldPlayerGetCharacterIndex()) { actorChangeMotionByIndex(11,work); work->motionSpeed=0.8f; } else actorChangeMotionByIndex(1,work); }
    else actorChangeMotionByIndex(1,work);
    DAMP_ROLL(work); fldPlayerDraw(work); fldPlayerResolveMovementCollisions(work); CONTROL_GATE(gate);
    if (!gate && controllerGetStickMagnitude(0,10)!=0.0f && lbl_80347578==0) { work->state=2; work->statePhase=0; actorChangeMotionByIndex(2,work); work->motionFrame=16.0f; }
}

void fldPlayerStateTraversalExit(Work *work)
{
    fldPlayerActionPose delta,saved;
    work->motionSpeed=1.0f; ANIMATION_POSE(work,saved,delta);
    switch (work->statePhase) {
    case 0: if (work->motionWrapped==1) { SAVE_POSITION(work); SAVE_ANGLES(work); actorChangeMotionByIndex(41,work); work->motionBlendComplete=1; work->statePhase=16; } break;
    case 16:
        if (work->motionWrapped==1) {
            SAVE_POSITION(work); SAVE_ANGLES(work); actorChangeMotionByIndex(1,work); work->motionBlendComplete=1;
            if (collisionSnapPointToObjectSurface(&work->position,work->groundContact,0xFFFF,(u16)PARAM(work->interactionContacts->traversalHit->actorWork->resource,8))==1) { work->state=1; work->statePhase=0; }
        }
        break;
    }
}

void fldPlayerStateTraversalIdle(Work *work)
{
    s32 direction;
    work->motionSpeed=1.0f; fldPlayerDraw(work);
    switch (work->statePhase) { case 0:
        direction=fldPlayerClassifyStickDirection(work,lbl_80311970.yaw);
        if (direction==0) { actorChangeMotionByIndex(43,work); work->state=17; work->statePhase=0; }
        else if (direction==2) { actorChangeMotionByIndex(42,work); work->state=18; work->statePhase=0; }
        break;
    }
}

void fldPlayerStateTraversalBackward(Work *work)
{
    fldPlayerActionPose delta,saved; s32 direction;
    work->motionSpeed=1.0f; ANIMATION_POSE(work,saved,delta);
    switch (work->statePhase) { case 0: if (work->motionWrapped==1) {
        SAVE_POSITION(work); SAVE_ANGLES(work); direction=fldPlayerClassifyStickDirection(work,lbl_80311970.yaw);
        if (direction==0) { actorChangeMotionByIndex(43,work); work->motionBlendComplete=1; work->state=17; work->statePhase=0; }
        else if (direction==2) { actorChangeMotionByIndex(44,work); work->motionBlendComplete=1; }
        else { actorChangeMotionByIndex(42,work); work->motionBlendComplete=1; work->state=19; work->statePhase=0; }
    } break;
    }
}

#define MOTION(resource,index) ((resource)->motions->count>(index) ? (resource)->motions->entries[index] : 0)
void fldPlayerStateTraversalForward(Work *work)
{
    fldPlayerActionPose delta,saved; s32 direction;
    work->motionSpeed=1.0f; ANIMATION_POSE(work,saved,delta);
    switch (work->statePhase) { case 0: if (work->motionWrapped==1) {
        SAVE_POSITION(work); SAVE_ANGLES(work); direction=fldPlayerClassifyStickDirection(work,lbl_80311970.yaw);
        if (direction==0) actorChangeMotionByIndex(43,work);
        else if (direction==2) { actorChangeMotionByIndex(44,work); work->state=18; work->statePhase=0; }
        else { actorChangeMotionByIndex(42,work); work->motionBlendComplete=1; work->state=19; work->statePhase=0; }
    } break;
    }
}

void fldPlayerStateTraversalReady(Work *work)
{
    fldPlayerActionPose delta,saved; s32 direction;
    work->motionSpeed=1.0f; ANIMATION_POSE(work,saved,delta);
    switch (work->statePhase) { case 0: if ((work->motionWrapped==1 || work->motion==MOTION(work->resource,42))) {
        SAVE_POSITION(work); SAVE_ANGLES(work); direction=fldPlayerClassifyStickDirection(work,lbl_80311970.yaw);
        if (direction==0) { actorChangeMotionByIndex(43,work); work->state=17; work->statePhase=0; }
        else if (direction==2) { actorChangeMotionByIndex(44,work); work->state=18; work->statePhase=0; }
        else { actorChangeMotionByIndex(42,work); work->motionBlendComplete=1; }
    } break;
    }
}

/* NON_MATCHING: fldPlayerStateTraversalEnter - signed angle-conversion bias still has a compiler-pool relocation difference after a bounded permuter search */
void fldPlayerStateTraversalEnter(Work *work)
{
    fldPlayerActionPose delta; fldPlayerActionWaypoint command; fldPlayerActionPose saved; Vec angle; s32 eventYaw;
    work->motionSpeed=1.0f;
    if (work->statePhase==0 || work->statePhase==1) fldPlayerDraw(work); else { PREPARE_POSE(work,saved,delta); }
    switch (work->statePhase) {
    case 0:
        cameraSetFirstPersonAllowed(0);
        command.position.x=lbl_8034741C->position->x; command.position.y=work->position.y; command.position.z=lbl_8034741C->position->z;
        command.speedOrDuration=lbl_80349D68; command.motionId=2; command.secondaryMotionOrEasing=0x7FFFFFFF; command.motionRateDivisor=1.0f; command.groundSelector=work->groundContact->objectId; command.motionFlags=1;
        scptMoveAlongPath(0xFFFF,1,&command);
        angle.x=0.0f; eventYaw=(u16)lbl_8034741C->angles->y; angle.y=lbl_80349D5C*(f32)eventYaw; angle.z=0.0f;
        scptStartActorRotateTo(0xFFFF,&angle,10,2,0x7FFFFFFF,200); scptStartActorRelease(0xFFFF); work->statePhase=1; break;
    case 1: SAVE_POSITION(work); SAVE_ANGLES(work); actorChangeMotionByIndex(40,work); work->statePhase=5; break;
    case 5: if (work->motionBlendComplete==1) work->statePhase=16; break;
    case 16: APPLY_POSE(work,delta); work->state=16; work->statePhase=0; break;
    }
}

extern Collision *lbl_80347418;
extern u8 lbl_8030A35C[0x24];
extern s32 fldPlayerTestGroundPlacement(s32,Vec *,void *,Collision *);
extern void fldPlayerClearAttachmentOffsets(Work *),fldPlayerScanContactCollider(Work *,Collision *);
extern f32 lbl_80347424;
extern s32 vecAngleBetweenPointsXZ(Vec *,Vec *);
#define PIVOT_POSITION(w,m,v) do { njUnitMatrix(m); njTranslate(m,(w)->position.x,(w)->position.y,(w)->position.z); njRotateXYZ(m,(w)->angles.x,(w)->angles.y,(w)->angles.z); njTranslate(m,(w)->translationOffset.x,(w)->translationOffset.y,(w)->translationOffset.z); njRotateXYZ(m,(w)->rotationOffset.x,(w)->rotationOffset.y,(w)->rotationOffset.z); (v).x=0.0f; (v).y=0.0f; (v).z=0.0f; njCalcPoint(m,&(v),&(w)->position); } while (0)
/* NON_MATCHING: fldPlayerTestMotionLanding - instructions agree but the unsigned frame-count conversion has a different pool relocation */
s32 fldPlayerTestMotionLanding(Work *work,fldPlayerActionMotion *motion)
{
    fldPlayerActionPose saved,base,delta; f32 matrix[4][4]; Vec zero; f32 frame; u32 result;
    memCopy(&saved,&work->position,0x24);
    if (work->attachmentMode==1) { PIVOT_POSITION(work,matrix,zero); }
    memCopy(&base,&work->position,0x24);
    for (frame=0.0f;frame<(f32)motion->frameCount;frame+=1.0f) {
        motionSamplePoseOffset(&delta,work,motion,frame);
        work->position.x=base.position.x+delta.position.x; work->position.y=base.position.y+delta.position.y; work->position.z=base.position.z+delta.position.z;
        work->angles.x=base.angles.x+delta.angles.x; work->angles.y=base.angles.y+delta.angles.y; work->angles.z=base.angles.z+delta.angles.z;
    }
    collisionSnapPointToObjectSurface(&work->position,work->groundContact,0xFFFF,(u16)PARAM(lbl_80347418->body.object.actorWork->resource,8));
    if (fldPlayerTestGroundPlacement(3,&work->position,&lbl_8030A35C,work->groundContact)==0) result=1; else result=0;
    memCopy(&work->position,&saved,0x24); return result;
}

void fldPlayerStateRopeExit(Work *work)
{
    fldPlayerActionPose delta,saved; f32 matrix[4][4]; Vec zero;
    s32 index,limit;
    work->motionSpeed=1.0f; ANIMATION_POSE(work,saved,delta);
    switch (work->statePhase) {
    case 0:
        if (work->loopSoundActive==1) { sndStopHandle(work->loopSoundHandle); work->loopSoundActive=0; }
        if (angleDiffWrapped16((u16)(lbl_80347418->angles->y+0x4000),(u16)work->angles.y)<0) work->actionAngles.x=1;
        else work->actionAngles.x=-1;
        work->statePhase=2;
        /* fall through */
    case 2:
        index=lbl_80347418->body.object.kind; limit=work->angles.y+work->actionAngles.x*0x5B0;
        while (work->angles.y!=limit) {
            fldPlayerActionMotionTable *motions=work->resource->motions;
            fldPlayerActionMotion *motion;
            if (motions->count>index) {
                /* Offset the counted table before accessing its pointer field. */
                motions=(fldPlayerActionMotionTable *)((u8 *)motions+index*sizeof(motion));
                motion=motions->entries[0];
            } else motion=0;
            if (fldPlayerTestMotionLanding(work,motion)==1) { work->statePhase=5; break; }
            work->angles.y+=work->actionAngles.x*0xB6;
        }
        work->previousAngles.y=work->angles.y; break;
    case 5:
        actorChangeMotionByIndex(lbl_80347418->body.object.kind,work); work->motionBlendComplete=1;
        if (work->attachmentMode==1) { work->position.y-=1.0f; PIVOT_POSITION(work,matrix,zero); work->attachmentMode=0; }
        SAVE_POSITION(work); SAVE_ANGLES(work); work->statePhase=16; break;
    case 16:
        if (work->motionWrapped!=1) break;
        actorChangeMotionByIndex(1,work); work->motionBlendComplete=1; SAVE_POSITION(work); SAVE_ANGLES(work);
        work->angles.x=0; work->angles.z=0; work->statePhase=32;
        /* fall through */
    case 32:
        if (collisionSnapPointToObjectSurface(&work->position,work->groundContact,0xFFFF,(u16)PARAM(lbl_80347418->body.object.actorWork->resource,8))==1) {
            fldPlayerClearAttachmentOffsets(work); work->state=1; work->statePhase=0;
        }
        cameraSetFirstPersonAllowed(1); break;
    }
}

#define LOOP_SOUND(w,bank,id) do { s32 changed=1,previousBank=(s32)fldPlayerLoopSoundBank; if (previousBank==bank) { s32 previousSound=(s32)fldPlayerLoopSoundId; if (previousSound==id) changed=0; } if ((w)->loopSoundActive!=1 || changed) { if ((w)->loopSoundActive==1 && changed && (w)->loopSoundActive==1) { sndStopHandle((w)->loopSoundHandle); (w)->loopSoundActive=0; } (w)->loopSoundHandle=sndPlaySequence(15,bank,id); fldPlayerLoopSoundBank=bank; fldPlayerLoopSoundId=id; (w)->loopSoundActive=1; } } while (0)
#define STOP_SOUND(w) do { if ((w)->loopSoundActive==1) { sndStopHandle((w)->loopSoundHandle); (w)->loopSoundActive=0; } } while (0)
#define TURN_INPUT(w) do { if (lbl_80311A60[0]->stickX>32) { (w)->angles.y+=0x2D8; (w)->previousAngles.y=(w)->angles.y; } else if (lbl_80311A60[0]->stickX< -32) { (w)->angles.y-=0x2D8; (w)->previousAngles.y=(w)->angles.y; } } while (0)
/* NON_MATCHING: fldPlayerStateRopeClimb - both sound-change gates use different scratch registers after a bounded permuter search */
void fldPlayerStateRopeClimb(Work *work)
{
    f32 step;
    work->motionSpeed=1.0f; fldPlayerDraw(work);
    if (lbl_80311A60[0]->stickY< -10) {
        LOOP_SOUND(work,5,28); actorChangeMotionByIndex(31,work);
        if (work->motionBlendComplete==1) {
            TURN_INPUT(work);
            for (step=0.0f;step<=lbl_80349DD4;step+=lbl_80349DD0) { work->position.y+=lbl_80349DD0; fldPlayerScanContactCollider(work,work->bodyCollider); if (work->state==14) break; }
        }
    } else if (lbl_80311A60[0]->stickY>10) {
        LOOP_SOUND(work,5,29); actorChangeMotionByIndex(32,work);
        if (work->motionBlendComplete==1) {
            TURN_INPUT(work);
            for (step=0.0f;step<=1.0f;step+=lbl_80349DD0) { work->position.y-=lbl_80349DD0; fldPlayerScanContactCollider(work,work->bodyCollider); if (work->state==14) break; }
        }
    } else { STOP_SOUND(work); actorChangeMotionByIndex(30,work); }
    SAVE_POSITION(work); SAVE_ANGLES(work);
}

/* NON_MATCHING: fldPlayerStateRopeStartDescending - sound-change boolean and active-sound byte use different scratch registers after a bounded permuter search and local constant probe */
void fldPlayerStateRopeStartDescending(Work *work)
{
    f32 step;
    work->motionSpeed=1.0f; fldPlayerDraw(work);
    switch (work->statePhase) {
    case 0: fldPlayerRopeEntryDescent=0.0f; work->statePhase=16;
        /* fall through */
    case 16:
        TURN_INPUT(work);
        if (lbl_80311A60[0]->stickY>10) {
            LOOP_SOUND(work,5,29); actorChangeMotionByIndex(32,work);
            if (work->motionBlendComplete==1) {
                for (step=0.0f;step<=1.0f;step+=lbl_80349DD0) { work->position.y-=lbl_80349DD0; fldPlayerScanContactCollider(work,work->bodyCollider); if (work->state==14) break; }
                fldPlayerRopeEntryDescent-=step; if (fldPlayerRopeEntryDescent<lbl_80349DD8) { work->state=13; work->statePhase=0; }
            }
        } else if (lbl_80311A60[0]->stickY< -64) { STOP_SOUND(work); work->state=13; work->statePhase=0; }
        else { STOP_SOUND(work); actorChangeMotionByIndex(30,work); }
        break;
    }
}

/* NON_MATCHING: fldPlayerStateRopeStartAscending - sound-change boolean and active-sound byte use different scratch registers after a bounded permuter search */
void fldPlayerStateRopeStartAscending(Work *work)
{
    f32 step;
    work->motionSpeed=1.0f; fldPlayerDraw(work);
    switch (work->statePhase) {
    case 0: fldPlayerRopeEntryAscent[0]=0.0f; work->statePhase=16;
        /* fall through */
    case 16:
        TURN_INPUT(work);
        if (lbl_80311A60[0]->stickY< -10) {
            LOOP_SOUND(work,5,28); actorChangeMotionByIndex(31,work);
            if (work->motionBlendComplete==1) {
                for (step=0.0f;step<=lbl_80349DD4;step+=lbl_80349DD0) { work->position.y+=lbl_80349DD0; fldPlayerScanContactCollider(work,work->bodyCollider); if (work->state==14) break; }
                fldPlayerRopeEntryAscent[0]+=step; if (fldPlayerRopeEntryAscent[0]>lbl_80349DDC) { work->state=13; work->statePhase=0; }
            }
        } else if (lbl_80311A60[0]->stickY>64) { STOP_SOUND(work); work->state=13; work->statePhase=0; }
        else { STOP_SOUND(work); actorChangeMotionByIndex(30,work); }
        break;
    }
}

/* NON_MATCHING: fldPlayerStateRopeEnter - scalar references now agree; the signed angle-conversion bias still has a compiler-pool relocation difference */
void fldPlayerStateRopeEnter(Work *work)
{
    fldPlayerActionPose delta,destination,saved; Vec direction,target,angle; f32 currentDistance,newDistance,distance;
    work->motionSpeed=1.0f;
    if (work->statePhase==0 || work->statePhase==1) fldPlayerDraw(work); else { PREPARE_POSE(work,saved,delta); }
    switch (work->statePhase) {
    case 0:
        work->loopSoundActive=0; cameraSetFirstPersonAllowed(0);
        direction.x=work->position.x-lbl_8034741C->position->x; direction.y=0.0f; direction.z=work->position.z-lbl_8034741C->position->z; njUnitVector(&direction);
        target.x=lbl_8034741C->position->x; target.y=work->position.y; target.z=lbl_8034741C->position->z;
        currentDistance=fn_80290008(&work->position,&target);
        distance=lbl_8034741C->body.object.kind==34 ? lbl_80349D74:lbl_80349DA8;
        destination.position.x=direction.x*distance+lbl_8034741C->position->x; destination.position.y=work->position.y; destination.position.z=direction.z*distance+lbl_8034741C->position->z;
        newDistance=fn_80290008(&destination.position,&target);
        fldPlayerRopeEntryWaypoint.position.x=destination.position.x; fldPlayerRopeEntryWaypoint.position.y=work->position.y; fldPlayerRopeEntryWaypoint.position.z=destination.position.z;
        fldPlayerRopeEntryWaypoint.speedOrDuration=lbl_80349D68; fldPlayerRopeEntryWaypoint.motionId=2; fldPlayerRopeEntryWaypoint.secondaryMotionOrEasing=0x7FFFFFFF; fldPlayerRopeEntryWaypoint.motionRateDivisor=1.0f; fldPlayerRopeEntryWaypoint.groundSelector=work->groundContact->objectId; fldPlayerRopeEntryWaypoint.motionFlags=1;
        scptMoveAlongPath(0xFFFF,1,&fldPlayerRopeEntryWaypoint);
        if (newDistance>=currentDistance) {
            angle.x=0.0f; angle.y=fldPlayerRopeEntryAngleConstants[0]-lbl_80349D5C*(f32)vecAngleBetweenPointsXZ(lbl_8034741C->position,&destination.position); angle.z=0.0f;
            scptStartActorRotateTo(0xFFFF,&angle,5,2,0x7FFFFFFF,200);
        }
        scptStartActorRelease(0xFFFF); work->statePhase=1; break;
    case 1:
        SAVE_POSITION(work); SAVE_ANGLES(work);
        if (lbl_8034741C->body.object.kind==34) actorChangeMotionByIndex(36,work); else actorChangeMotionByIndex(33,work);
        work->statePhase=5; break;
    case 5: if (work->motionBlendComplete==1) work->statePhase=16; break;
    case 16:
        APPLY_POSE(work,delta);
        if (work->motionWrapped==1) {
            actorChangeMotionByIndex(30,work); work->motionFrame=work->motionSpeed; work->motionBlendComplete=1;
            if (lbl_8034741C->body.object.kind==34) work->state=11; else work->state=12;
            work->statePhase=0; SAVE_POSITION(work); SAVE_ANGLES(work);
            direction.x=lbl_8034741C->position->x-work->position.x; direction.y=0.0f; direction.z=lbl_8034741C->position->z-work->position.z;
            work->translationOffset.z=-njUnitVector(&direction); work->translationOffset.x=0.0f; work->translationOffset.y=0.0f; work->rotationOffset.x=0; work->rotationOffset.y=0; work->rotationOffset.z=0; work->attachmentMode=1;
            work->position.x=lbl_8034741C->position->x; work->position.z=lbl_8034741C->position->z; SAVE_POSITION(work); SAVE_ANGLES(work);
        }
        break;
    }
}

void fldPlayerStateLadderIdle(Work *work)
{
    work->motionSpeed=1.0f; fldPlayerDraw(work);
    if (!fldPlayerSkipLadderIdleInput) {
        if (lbl_80311A60[0]->stickY>0) { actorChangeMotionByIndex(28,work); sndPlaySequence(15,5,27); work->state=7; work->statePhase=0; }
        else if (lbl_80311A60[0]->stickY<0) { actorChangeMotionByIndex(27,work); sndPlaySequence(15,5,27); work->state=7; work->statePhase=0; }
    }
    fldPlayerSkipLadderIdleInput=0;
}

void fldPlayerStateLadderExit(Work *work)
{
    fldPlayerActionPose delta,saved;
    work->motionSpeed=1.0f; PREPARE_POSE(work,saved,delta);
    switch (work->statePhase) {
    case 0:
        if (work->motionWrapped==1) {
            APPLY_POSE(work,delta); SAVE_POSITION(work); SAVE_ANGLES(work);
            work->previousMotionFrame=work->motionFrame; work->motionFrame=0.0f; work->motionBlend=0.0f; work->motionWrapped=0; work->motionBlendComplete=1;
            work->previousMotion=work->motion; work->motion=MOTION(work->resource,lbl_80347418->body.object.kind+10); work->statePhase=16;
        }
        break;
    case 1: if (work->motionBlendComplete==1) work->statePhase=16; break;
    case 16:
        APPLY_POSE(work,delta);
        if (work->motionWrapped!=1) break;
        actorChangeMotionByIndex(1,work); work->motionBlendComplete=1; SAVE_POSITION(work); SAVE_ANGLES(work); work->angles.x=0; work->angles.z=0; work->statePhase=32;
        /* fall through */
    case 32:
        if (collisionSnapPointToObjectSurface(&work->position,work->groundContact,0xFFFF,(u16)PARAM(work->interactionContacts->traversalHit->actorWork->resource,8))==1) { work->state=1; work->statePhase=0; }
        cameraSetFirstPersonAllowed(1); break;
    }
}

void fldPlayerStateLadderClimb(Work *work)
{
    fldPlayerActionPose delta,saved;
    work->motionSpeed=lbl_80347424; PREPARE_POSE(work,saved,delta);
    delta.position.x=0.0f; delta.position.z=0.0f; APPLY_POSE(work,delta);
    if (work->motionWrapped==1) {
        SAVE_POSITION(work); SAVE_ANGLES(work);
        if (lbl_80311A60[0]->stickY<=-10) { actorChangeMotionByIndex(27,work); sndPlaySequence(15,5,27); work->motionFrame=lbl_80347424; }
        else if (lbl_80311A60[0]->stickY>=10) { actorChangeMotionByIndex(28,work); sndPlaySequence(15,5,27); work->motionFrame=lbl_80347424; }
        else { actorChangeMotionByIndex(29,work); work->state=8; work->statePhase=0; }
    }
}

#define RELEASE_HOLD(w) do { fldPlayerSkipLadderIdleInput=1; lbl_80310B3C.fields.interactionFlags&=~1U; (w)->motionWrapped=1; (w)->motionBlendComplete=0; (w)->motionBlendComplete=1; (w)->state=8; (w)->statePhase=0; } while (0)
void fldPlayerStateLadderEntryWait(Work *work)
{
    fldPlayerActionPose delta,saved;
    work->motionSpeed=lbl_80347424; PREPARE_POSE(work,saved,delta);
    delta.position.x=0.0f; delta.position.z=0.0f; APPLY_POSE(work,delta);
    switch (work->statePhase) {
    case 0: if (lbl_8034741C->body.object.kind==14) work->statePhase=1; else work->statePhase=2; break;
    case 1:
        if (lbl_80311A60[0]->stickY<0) { actorChangeMotionByIndex(27,work); sndPlaySequence(15,5,27); work->statePhase=16; }
        else if (lbl_80311A60[0]->stickY>64) { RELEASE_HOLD(work); }
        break;
    case 2:
        if (lbl_80311A60[0]->stickY>0) { actorChangeMotionByIndex(28,work); sndPlaySequence(15,5,27); work->statePhase=16; }
        else if (lbl_80311A60[0]->stickY< -64) { RELEASE_HOLD(work); }
        break;
    case 16:
        if (work->motionWrapped==1) {
            SAVE_POSITION(work); SAVE_ANGLES(work);
            if (lbl_80311A60[0]->stickY==0) { actorChangeMotionByIndex(29,work); work->state=8; work->statePhase=0; }
            else if (lbl_80311A60[0]->stickY>0) {
                sndPlaySequence(15,5,27); actorChangeMotionByIndex(28,work); work->motionFrame=lbl_80347424; work->state=7; work->statePhase=0;
            } else {
                sndPlaySequence(15,5,27); actorChangeMotionByIndex(27,work); work->motionFrame=lbl_80347424; work->state=7; work->statePhase=0;
            }
        }
        break;
    }
}

/* NON_MATCHING: fldPlayerStateLadderEnter - signed angle-conversion bias still has a compiler-pool relocation difference after a bounded permuter search */
void fldPlayerStateLadderEnter(Work *work)
{
    fldPlayerActionPose delta; fldPlayerActionWaypoint command; fldPlayerActionPose saved; Vec angle; s32 eventYaw;
    work->motionSpeed=1.0f; fldPlayerSkipLadderIdleInput=0;
    if (work->statePhase==0 || work->statePhase==1) fldPlayerDraw(work); else { PREPARE_POSE(work,saved,delta); }
    switch (work->statePhase) {
    case 0:
        cameraSetFirstPersonAllowed(0);
        command.position.x=lbl_8034741C->position->x; command.position.y=work->position.y; command.position.z=lbl_8034741C->position->z;
        command.speedOrDuration=lbl_80349D68; command.motionId=2; command.secondaryMotionOrEasing=0x7FFFFFFF; command.motionRateDivisor=1.0f; command.groundSelector=work->groundContact->objectId; command.motionFlags=1;
        scptMoveAlongPath(0xFFFF,1,&command);
        angle.x=0.0f; eventYaw=(u16)lbl_8034741C->angles->y; angle.y=lbl_80349D5C*(f32)eventYaw; angle.z=0.0f;
        scptStartActorRotateTo(0xFFFF,&angle,0,2,0x7FFFFFFF,200); scptStartActorRelease(0xFFFF); work->statePhase=1; break;
    case 1: actorChangeMotionByIndex(lbl_8034741C->body.object.kind+7,work); SAVE_POSITION(work); SAVE_ANGLES(work); work->statePhase=5; break;
    case 5: if (work->motionBlendComplete==1) work->statePhase=16; break;
    case 16:
        APPLY_POSE(work,delta);
        if (work->motionWrapped==1) {
            actorChangeMotionByIndex(29,work); work->motionFrame=work->motionSpeed; work->motionBlendComplete=1; work->state=9; work->statePhase=0; SAVE_POSITION(work); SAVE_ANGLES(work);
        }
        break;
    }
}

__declspec(section ".sdata2") const f32 fldPlayerRopeEntryAngleConstants[2]={90.0f,0.0f};
