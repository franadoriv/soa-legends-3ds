#include "game/field/fld_manship.h"

#pragma dont_inline on

typedef fldManshipWork Work;
typedef fldManshipVector Vec;
typedef fldManshipParameters Parameters;
typedef union fldManshipGameFlagsView {
    u32 words[1];
    struct { u8 unk0[0x88]; u32 unk88; } fields;
} fldManshipGameFlagsView;

extern fldManshipGameFlagsView lbl_80310B3C;
extern s8 lbl_80310A1C[];
extern s32 lbl_80303410[7];
extern Work *lbl_80347450;
extern s32 lbl_803473A8,lbl_80347444;
extern u32 lbl_80346CE4,lbl_803467A0;
extern s32 fldFlightHudEventMarkerAngle;
extern f32 lbl_80347560,lbl_80346788,lbl_8034678C;
extern void *memcpy(void *,void *,u32);
extern void fldManshipStoreState(u16,void *);
extern s32 fldManshipIsNewState(void);
extern void *fldManshipAcquireState(Work *,u32);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern s32 scptTskUpdateActor(Work *);
extern void scptTskReleaseActor(Work *);
extern s32 scptTskConsumeActorTaskRequest(Work *);
extern void scptTskInit(UnkTask *);
extern void gfxPushClipZ(void);
extern void gfxPopClipZ(void);
extern void debugPrintf(char *,...);
extern void actorDrawMotion(Work *);
extern void scptStartActorEvent(u32);
extern s32 scptTestActorEventCondition(u32);
extern void sndPlaySequence(s32,s32,s32);
extern void colliderUpdateWorldShapes(void *);
extern void colliderListRemove(void *);
extern void texListRelease(fldManshipTextureList *,s32);
extern void texLoadTexList(fldManshipTextureList *);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern f32 njCos(s32);
extern f32 njSin(s32);
extern f32 fn_80291A5C(f32);
extern void njCalcVector(void *,Vec *,Vec *);
extern f32 njInnerProduct(Vec *,Vec *);
extern void njRotate(void *,Vec *,s32);
extern void njUnitMatrix(void *);
extern f32 njUnitVector(Vec *);
extern void njPopMatrixEx(void);
extern void njPushMatrixEx(void);
extern void njClipZ(f32,f32);
extern f64 atan2(f64,f64);
extern f64 acos(f64);
extern __declspec(section ".sdata2") const f32 fldManshipPitchSmoothingData[2];

const char fldManshipFEventError[]="fldManshipF Event Error";
const char fldManshipFOptionCountError[]="fldManshipF Option Num Error";
const char fldManshipEOptionCountError[]="fldManshipE Option Num Error";
const char fldManshipCEventError[]="fldManshipC Event Error";
const char fldManshipCOptionCountError[]="fldManshipC Option Num Error";
const char fldManshipBOptionCountError[]="fldManshipB Option Num Error";
/* [V] The final 29-byte diagnostic plus its three-byte section tail. */
const char fldManshipAOptionCountError[32]="fldManshipA Option Num Error";

s32 fldManshipCSoundTimer;
s32 fldManshipCEventMarkerTimer;
void (*fldManshipMovementCallback)(Work *);
u32 lbl_80346E2C;

/* [V] Repeated inline world-distance and lifecycle sequences in the six
 * callbacks. Their differing gates/call order remain at their call sites. */
#define ABS_VALUE(x) ((x)<0.0f ? -(x) : (x))
#define MAX_VALUE(a,b) ((a)>(b) ? (a) : (b))
#define MAX_THREE(a,b,c) MAX_VALUE(a,MAX_VALUE(b,c))
#define FLAG_SET(flag) flagIsSet(flag)
#define SET_STATE(task,w,id) do { (task)->unk19[0]=(id); (w)->state.movementState=(id); } while (0)
#define MATRIX_BEGIN() do { \
    gfxPushClipZ(); lbl_80346788=lbl_80347560; lbl_8034678C=-1200.0f; \
    njClipZ(lbl_80347560,-1200.0f); \
} while (0)
#define DRAW_WORK(w) do { if ((w)->collider) colliderUpdateWorldShapes((w)->collider); actorDrawMotion(w); } while (0)
#define FORWARD_VECTOR(w) do { \
    (w)->state.velocity.x=0.01*njCos((w)->rotation.y-0x4000); \
    (w)->state.velocity.z=0.01*-njSin((w)->rotation.y-0x4000); fldManshipAlignToRoutePoint(w); \
} while (0)
#define RESTORE_STATE(task,w) do { \
    memcpy(&(w)->state,(w)->savedState,0x70); \
    memcpy(&(w)->position,&(w)->state.savedPosition,12); memcpy(&(w)->rotation,&(w)->state.savedRotation,12); \
    (task)->unk19[0]=(w)->state.movementState; \
} while (0)
#define SAVE_STATE(w) do { \
    memcpy(&(w)->state.savedRotation,&(w)->rotation,12); memcpy(&(w)->state.savedPosition,&(w)->position,12); \
    memcpy((w)->savedState,&(w)->state,0x70); fldManshipStoreState((w)->id,(w)->savedState); \
} while (0)
#define INIT_BASE(task,w) do { \
    (w)->depthFadeStart=-1100.0f; (w)->depthFadeEnd=-1200.0f; (w)->depthFadeMode=1; (w)->visible=1; scptTskInit(task); \
    (w)->secondaryMotion=(w)->mapRecord->motionTable->count>1 ? (w)->mapRecord->motionTable->entries[1] : 0; \
    (w)->savedState=fldManshipAcquireState(w,0x70); \
} while (0)
#define START_POSITION(w,params) do { \
    (w)->position.x=(params)->fields.routeCoordinates[0]; \
    (w)->position.y=(params)->fields.routeCoordinates[1]; \
    (w)->position.z=(params)->fields.routeCoordinates[2]; \
} while (0)
#define ROUTE_INDEX(w) do { \
    (w)->state.routePointIndex=1; (w)->state.stopListBaseIndex=3*(w)->mapRecord->parameters->fields.routePointCount+14; \
} while (0)
#define CHECK_OPTIONS(w,extra,exact,message) do { \
    Parameters *options=(w)->mapRecord->parameters; u32 index=(w)->state.stopListBaseIndex; \
    u32 expected=index+options->words[index+1]+(extra); \
    if ((exact) ? options->fields.count!=expected : options->fields.count<expected) debugPrintf((char *)(message)); \
} while (0)
#define CULL_WORK(w,out) do { \
    s32 category=(w)->mapRecord->parameters->fields.priority; Work *player=lbl_80347450; \
    if (!player) (out)=1; \
    else { \
        f32 dx,dz,dy; dx=(w)->position.x-player->position.x; if (dx<0.0f) dx=-dx; \
        dy=(w)->position.y-player->position.y; if (dy<0.0f) dy=-dy; \
        dz=(w)->position.z-player->position.z; if (dz<0.0f) dz=-dz; \
        if (dx<16800.0f-dx) { } else dx=16800.0f-dx; \
        if (dz<14400.0f-dz) { } else dz=14400.0f-dz; \
        if (dx>1200.0f || dz>1200.0f) (out)=1; \
        else { fldUpdatePriorityMinDistance(category,MAX_THREE(dx,dy,dz)); (out)=0; } \
    } \
} while (0)
#define ACTIVE_WORK(w) do { \
    s32 culled; CULL_WORK(w,culled); \
    if (culled) { scptTskUpdateActor(w); goto finish; } \
    if (scptTskUpdateActor(w)) goto finish; \
} while (0)
#define ROUTE_DISTANCE(w,out) do { \
    s32 *coordinates=(w)->mapRecord->parameters->fields.routeCoordinates; u32 point=3*(w)->state.routePointIndex; \
    f32 dx=(w)->position.x-coordinates[point],dy=(w)->position.y-coordinates[point+1],dz=(w)->position.z-coordinates[point+2]; \
    dx=dx*dx; dy=dy*dy; dz=dz*dz; (out)=fn_80291A5C(dz+(dx+dy)); \
} while (0)
#define MOVE_CALLBACK(w,indirect) do { if (indirect) fldManshipMovementCallback(w); else fldManshipMoveTowardRoutePoint(w); } while (0)
#define ACCELERATE(task,w,indirect) do { \
    f32 targetDistance,speed=0.0f,maxSpeed=0.01f*(w)->mapRecord->parameters->fields.maxSpeedHundredths; Vec direction; \
    ROUTE_DISTANCE(w,targetDistance); memcpy(&direction,&(w)->state.velocity,12); \
    if (direction.x!=0.0f || direction.y!=0.0f || direction.z!=0.0f) { \
        speed=njUnitVector(&direction); \
        if (speed>=maxSpeed) SET_STATE(task,w,2); \
        else { \
            (w)->state.velocity.x+=0.01f*direction.x; (w)->state.velocity.y+=0.01f*direction.y; (w)->state.velocity.z+=0.01f*direction.z; \
        } \
        MOVE_CALLBACK(w,indirect); \
    } else { FORWARD_VECTOR(w); } \
    if (speed>=targetDistance) { if (fldManshipAdvanceRouteAndCheckStop(w)) SET_STATE(task,w,3); else SET_STATE(task,w,2); } \
    DRAW_WORK(w); \
} while (0)
#define CRUISE(task,w,indirect) do { \
    f32 targetDistance,speed; Vec direction; \
    ROUTE_DISTANCE(w,targetDistance); memcpy(&direction,&(w)->state.velocity,12); speed=njUnitVector(&direction); \
    MOVE_CALLBACK(w,indirect); \
    if (speed>=targetDistance && fldManshipAdvanceRouteAndCheckStop(w)) SET_STATE(task,w,3); \
    DRAW_WORK(w); \
} while (0)
#define DECELERATE(task,w,indirect) do { \
    f32 targetDistance; Vec direction; ROUTE_DISTANCE(w,targetDistance); \
    memcpy(&direction,&(w)->state.velocity,12); \
    if (targetDistance>0.1f) { \
        f32 distance=30.0f*njUnitVector(&direction); \
        if (distance>targetDistance) { f32 ratio=targetDistance/distance; \
            (w)->state.velocity.x*=ratio; (w)->state.velocity.y*=ratio; (w)->state.velocity.z*=ratio; } \
    } else { fldManshipAdvanceRouteAndCheckStop(w); SET_STATE(task,w,1); } \
    MOVE_CALLBACK(w,indirect); DRAW_WORK(w); \
} while (0)
#define COMPLETE_TASK(task,w,stateId) do { \
    if ((task)->unk19[0]!=255 && scptTskConsumeActorTaskRequest(w)==2) (task)->unk19[0]=(stateId); \
} while (0)
#define WORLD_OFFSET(w,player,dx,dy,dz) do { \
    (dx)=(player)->position.x-(w)->position.x; \
    if ((dx)<-8400.0f) (dx)+=16800.0f; else if ((dx)>8400.0f) (dx)-=16800.0f; \
    (dz)=(player)->position.z-(w)->position.z; \
    if ((dz)<-7200.0f) (dz)+=14400.0f; else if ((dz)>7200.0f) (dz)-=14400.0f; \
    (dy)=ABS_VALUE((player)->position.y-(w)->position.y); \
} while (0)
#define EVENT_TRIGGER(w,distance,message) do { \
    Parameters *eventParams=(w)->mapRecord->parameters; \
    if ((distance)<eventParams->words[eventParams->fields.count-3] && !lbl_80347444) { \
        lbl_80347444=1; \
        if (scptTestActorEventCondition((w)->mapRecord->actorId)) { \
            (w)->state.unk258=1.0f; lbl_80346E2C=1; scptStartActorEvent((w)->mapRecord->actorId); \
        } else debugPrintf((char *)(message)); \
    } \
} while (0)
#define EVENT_DIRECTION(task,w,dx,dz) do { \
    s32 angle; \
    if ((dz)==0.0f && (dx)==0.0f) angle=0; \
    else { f32 radians=atan2(dx,dz); angle=(s32)(10430.378f*radians); } \
    angle=lbl_80347450->rotation.y-angle+0x4000; \
    if ((task)->unk19[0]) { \
        lbl_803467A0=*(w)->mapRecord->eventTextures->entries->textureReference->storage; fldFlightHudEventMarkerAngle=angle; \
    } \
} while (0)
#define TAIL_DISTANCE(w,player,dx,dy,dz,out) do { \
    Parameters *tailParams=(w)->mapRecord->parameters; u32 tailCount=tailParams->fields.count; \
    (dx)=(player)->position.x-(s32)tailParams->words[tailCount-2]; \
    (dy)=(s32)tailParams->words[tailCount-1]; (dz)=(s32)tailParams->words[tailCount]; \
    if ((dx)<0.0f) (dx)=-(dx); (dz)=(player)->position.z-(dz); if ((dz)<0.0f) (dz)=-(dz); \
    if ((dx)<16800.0f-(dx)) { } else (dx)=16800.0f-(dx); \
    if ((dz)<14400.0f-(dz)) { } else (dz)=14400.0f-(dz); \
    (dy)=(player)->position.y-(dy); (dy)=ABS_VALUE(dy); (out)=MAX_THREE(dx,dy,dz); \
} while (0)

#pragma dont_inline off

static inline s32 flagIsSet(u32 flag)
{
    u32 selected=lbl_80310B3C.words[flag>>5]&(1U<<(flag&31));
    return (selected|(0U-selected))>>31;
}

/* NON_MATCHING: fldManshipF - event-distance, culling and acceleration local/register lifetimes and branch joins differ. */
void fldManshipF(UnkTask *task)
{
    Work *work=task->unk24;
    Parameters *params=work->mapRecord->parameters;
    if (FLAG_SET(params->words[params->fields.count-5])) {
        if (work->collider) colliderListRemove(work->collider); task->unk19[0]=6;
    }
    if (work->cellUnloadState->unloadRequested) task->unk19[0]=255;
    else {
        Work *player=lbl_80347450;
        if (!player || (task->unk19[0]!=255 && !lbl_803473A8)) return;
        if (task->unk19[0]>1 && task->unk19[0]<5 && !(lbl_80310B3C.fields.unk88&0x8000)) {
            f32 dx,dy,dz,distance;
            TAIL_DISTANCE(work,player,dx,dy,dz,distance);
            if (distance<params->words[params->fields.count-4]) {
                fldManshipMovementCallback=fldManshipMoveTowardPlayer;
                WORLD_OFFSET(work,player,dx,dy,dz); distance=MAX_THREE(ABS_VALUE(dx),ABS_VALUE(dy),ABS_VALUE(dz));
                EVENT_TRIGGER(work,distance,fldManshipFEventError);
                if (!work->state.pursuitSoundTimer) sndPlaySequence(8,5,14);
                ++work->state.pursuitSoundTimer;
                if ((f32)(7*work->state.pursuitSoundTimer)>distance) work->state.pursuitSoundTimer=0;
                ++work->state.eventMarkerTimer;
                switch (work->state.eventMarkerTimer) {
                case 1: case 2: EVENT_DIRECTION(task,work,dx,dz); break;
                case 4: work->state.eventMarkerTimer=0; break;
                }
            } else fldManshipMovementCallback=fldManshipMoveTowardRoutePoint;
        } else fldManshipMovementCallback=fldManshipMoveTowardRoutePoint;
    }
    MATRIX_BEGIN();
    switch (task->unk19[0]) {
    case 0:
        work->state.resourcesInitialized=1;
        if (work->textureList) texLoadTexList(work->textureList);
        if (work->mapRecord->eventTextures) texLoadTexList(work->mapRecord->eventTextures);
        INIT_BASE(task,work);
        if (fldManshipIsNewState()) {
            params=work->mapRecord->parameters;
            switch (params->fields.routeMode) {
            case 0: { SET_STATE(task,work,4); DRAW_WORK(work); gfxPopClipZ(); return; }
            case 1: case 2: {
                START_POSITION(work,params); ROUTE_INDEX(work); CHECK_OPTIONS(work,7,1,fldManshipFOptionCountError);
                FORWARD_VECTOR(work); SET_STATE(task,work,1); break;
            }
            }
        } else {
            RESTORE_STATE(task,work); if (lbl_80346E2C) task->unk19[0]=5; goto finish;
        }
        /* fall through */
    case 1: ACTIVE_WORK(work); ACCELERATE(task,work,1); break;
    case 2: ACTIVE_WORK(work); CRUISE(task,work,1); break;
    case 3: ACTIVE_WORK(work); DECELERATE(task,work,1); break;
    case 4: ACTIVE_WORK(work); DRAW_WORK(work); break;
    case 5: {
        f32 dx,dy,dz,distance;
        scptTskUpdateActor(work); TAIL_DISTANCE(work,lbl_80347450,dx,dy,dz,distance);
        if (dx>1500.0f || dz>1500.0f) {
            work->state.unk258=0.0f; lbl_80346E2C=0; task->unk19[0]=work->state.movementState;
        }
        break;
    }
    case 6: break;
    case 255:
        if (work->state.resourcesInitialized) {
            SAVE_STATE(work); scptTskReleaseActor(work);
            if (work->textureList) texListRelease(work->textureList,0);
            if (work->mapRecord->eventTextures) texListRelease(work->mapRecord->eventTextures,0);
        }
        mapReleaseTaskRecordAndCollider(task); break;
    }
finish:
    COMPLETE_TASK(task,work,6); gfxPopClipZ();
}

/* NON_MATCHING: fldManshipE - inlined culling/acceleration temporaries and branch joins differ. */
void fldManshipE(UnkTask *task)
{
    Work *work=task->unk24;
    if (work->cellUnloadState->unloadRequested) task->unk19[0]=255;
    MATRIX_BEGIN();
    switch (task->unk19[0]) {
    case 0: {
        Parameters *params=work->mapRecord->parameters;
        if (FLAG_SET(params->words[params->fields.count])) { mapReleaseTaskRecordAndCollider(task); gfxPopClipZ(); return; }
        work->state.resourcesInitialized=1; texLoadTexList(work->textureList); INIT_BASE(task,work);
        if (fldManshipIsNewState()) {
            params=work->mapRecord->parameters;
            switch (params->fields.routeMode) {
            case 0: { SET_STATE(task,work,4); DRAW_WORK(work); gfxPopClipZ(); return; }
            case 1: case 2: {
                START_POSITION(work,params); ROUTE_INDEX(work); CHECK_OPTIONS(work,2,0,fldManshipEOptionCountError);
                FORWARD_VECTOR(work); SET_STATE(task,work,1); break;
            }
            }
        } else { RESTORE_STATE(task,work); goto finish; }
    }
        /* fall through */
    case 1: ACTIVE_WORK(work); ACCELERATE(task,work,0); break;
    case 2: ACTIVE_WORK(work); CRUISE(task,work,0); break;
    case 3: ACTIVE_WORK(work); DECELERATE(task,work,0); break;
    case 4: ACTIVE_WORK(work); DRAW_WORK(work); break;
    case 255:
        if (work->state.resourcesInitialized) { SAVE_STATE(work); scptTskReleaseActor(work); texListRelease(work->textureList,0); }
        mapReleaseTaskRecordAndCollider(task); break;
    }
finish:
    COMPLETE_TASK(task,work,255); gfxPopClipZ();
}

/* NON_MATCHING: fldManshipD - inlined distance/acceleration and final proximity-box local/register scheduling differs. */
void fldManshipD(UnkTask *task)
{
    Work *work=task->unk24;
    MATRIX_BEGIN();
    switch (task->unk19[0]) {
    case 0:
        texLoadTexList(work->textureList);
        work->depthFadeStart=-1100.0f; work->depthFadeEnd=-1200.0f; work->depthFadeMode=1; work->visible=1;
        work->flags|=0x1000; task->unk20=-60000.0f; scptTskInit(task);
        work->secondaryMotion=work->mapRecord->motionTable->count>1 ? work->mapRecord->motionTable->entries[1] : 0;
        work->savedState=fldManshipAcquireState(work,0x70);
        if (fldManshipIsNewState()) {
            Parameters *params=work->mapRecord->parameters;
            switch (params->fields.routeMode) {
            case 0: { SET_STATE(task,work,4); DRAW_WORK(work); gfxPopClipZ(); return; }
            case 1: case 2: {
                START_POSITION(work,params); ROUTE_INDEX(work);
                params=work->mapRecord->parameters;
                work->state.proximityOptionIndex=work->state.stopListBaseIndex+params->words[work->state.stopListBaseIndex+1]+3;
                work->state.unk1FC=work->state.proximityOptionIndex-15;
                FORWARD_VECTOR(work); SET_STATE(task,work,1); break;
            }
            }
        } else { RESTORE_STATE(task,work); goto finish; }
        /* fall through */
    case 1: ACTIVE_WORK(work); ACCELERATE(task,work,0); break;
    case 2: ACTIVE_WORK(work); CRUISE(task,work,0); break;
    case 3: ACTIVE_WORK(work); DECELERATE(task,work,0); break;
    case 4: ACTIVE_WORK(work); DRAW_WORK(work); break;
    case 255: SAVE_STATE(work); scptTskReleaseActor(work); texListRelease(work->textureList,0); mapReleaseTaskRecordAndCollider(task); break;
    }
finish:
    gfxPopClipZ();
    {
        Parameters *params=work->mapRecord->parameters;
        s32 index=work->state.proximityOptionIndex;
        if (!FLAG_SET(params->words[index]+0xB54)) {
            f32 radius=params->words[index-1];
            Work *player=lbl_80347450;
            if (!player) return;
            if (work->position.x+radius>player->position.x && work->position.x-radius<player->position.x &&
                work->position.z+radius>player->position.z && work->position.z-radius<player->position.z &&
                work->position.y+radius>player->position.y && work->position.y-radius<player->position.y) lbl_80346CE4|=1;
        }
    }
    if (task->unk19[0]!=255 && scptTskConsumeActorTaskRequest(work)==2) { task->unk19[0]=255; task->unk20=0.0f; }
}

/* NON_MATCHING: fldManshipC - event-distance/culling temporaries, preserved direction lifetimes and branch joins differ. */
void fldManshipC(UnkTask *task)
{
    Work *work=task->unk24;
    Parameters *params=work->mapRecord->parameters;
    f32 dx,dz;
    if (FLAG_SET(params->words[params->fields.count-5])) task->unk19[0]=255;
    else {
        Work *player=lbl_80347450;
        f32 dy,distance;
        if (!player || (task->unk19[0]!=255 && !lbl_803473A8)) return;
        TAIL_DISTANCE(work,player,dx,dy,dz,distance);
        if (distance<params->words[params->fields.count-4]) {
            fldManshipMovementCallback=fldManshipMoveTowardPlayer;
            WORLD_OFFSET(work,player,dx,dy,dz); distance=MAX_THREE(ABS_VALUE(dx),ABS_VALUE(dy),ABS_VALUE(dz));
            if (task->unk19[0]>1 && task->unk19[0]<5 && !(lbl_80310B3C.fields.unk88&0x8000)) {
                EVENT_TRIGGER(work,distance,fldManshipCEventError);
                ++fldManshipCSoundTimer;
                if ((f32)(7*fldManshipCSoundTimer)>distance) { fldManshipCSoundTimer=0; sndPlaySequence(8,5,14); }
                ++fldManshipCEventMarkerTimer;
                switch (fldManshipCEventMarkerTimer) {
                case 1: case 2: EVENT_DIRECTION(task,work,dx,dz); break;
                case 4: fldManshipCEventMarkerTimer=0; break;
                }
            }
        } else fldManshipMovementCallback=fldManshipMoveTowardRoutePoint;
    }
    MATRIX_BEGIN();
    switch (task->unk19[0]) {
    case 0:
        if (work->textureList) texLoadTexList(work->textureList);
        if (work->mapRecord->eventTextures) texLoadTexList(work->mapRecord->eventTextures);
        INIT_BASE(task,work);
        if (fldManshipIsNewState()) {
            params=work->mapRecord->parameters;
            switch (params->fields.routeMode) {
            case 0: { SET_STATE(task,work,4); DRAW_WORK(work); gfxPopClipZ(); return; }
            case 1: case 2: {
                START_POSITION(work,params); ROUTE_INDEX(work); CHECK_OPTIONS(work,7,1,fldManshipCOptionCountError);
                FORWARD_VECTOR(work); SET_STATE(task,work,1); break;
            }
            }
        } else { RESTORE_STATE(task,work); if (lbl_80346E2C) task->unk19[0]=5; goto finish; }
        /* fall through */
    case 1: ACTIVE_WORK(work); ACCELERATE(task,work,1); break;
    case 2: ACTIVE_WORK(work); CRUISE(task,work,1); break;
    case 3: ACTIVE_WORK(work); DECELERATE(task,work,1); break;
    case 4: ACTIVE_WORK(work); DRAW_WORK(work); break;
    case 5:
        /* [V] This path uses the offsets retained by the entry event check. */
        scptTskUpdateActor(work);
        if (dx>1500.0f || dz>1500.0f) {
            work->state.unk258=0.0f; lbl_80346E2C=0; task->unk19[0]=work->state.movementState;
        }
        break;
    case 255:
        memcpy(&work->state.savedRotation,&work->rotation,12); memcpy(&work->state.savedPosition,&work->position,12);
        if (work->savedState) { memcpy(work->savedState,&work->state,0x70); fldManshipStoreState(work->id,work->savedState); }
        scptTskReleaseActor(work);
        if (work->textureList) texListRelease(work->textureList,0);
        if (work->mapRecord->eventTextures) texListRelease(work->mapRecord->eventTextures,0);
        mapReleaseTaskRecordAndCollider(task); break;
    }
finish:
    COMPLETE_TASK(task,work,255); gfxPopClipZ();
}

/* NON_MATCHING: fldManshipB - inlined culling/acceleration, stop and counter-update local/register scheduling differs. */
void fldManshipB(UnkTask *task)
{
    Work *work=task->unk24;
    Parameters *params=work->mapRecord->parameters;
    u32 end=work->state.stopListBaseIndex+params->words[work->state.stopListBaseIndex+1];
    u32 flag=params->words[end+2],counter=params->words[end+3];
    MATRIX_BEGIN();
    switch (task->unk19[0]) {
    case 0:
        texLoadTexList(work->textureList); INIT_BASE(task,work);
        if (fldManshipIsNewState()) {
            ROUTE_INDEX(work); CHECK_OPTIONS(work,3,0,fldManshipBOptionCountError); SET_STATE(task,work,4);
            if (work->collider) colliderUpdateWorldShapes(work->collider);
            FORWARD_VECTOR(work); actorDrawMotion(work); gfxPopClipZ(); return;
        } else { RESTORE_STATE(task,work); goto finish; }
    case 1: ACTIVE_WORK(work); ACCELERATE(task,work,0); break;
    case 2: ACTIVE_WORK(work); CRUISE(task,work,0); break;
    case 3: {
        f32 targetDistance; Vec direction;
        ACTIVE_WORK(work); ROUTE_DISTANCE(work,targetDistance); memcpy(&direction,&work->state.velocity,12);
        if (targetDistance>0.2f) {
            f32 distance=10.0f*njUnitVector(&direction);
            if (distance>targetDistance) { f32 ratio=targetDistance/distance;
                work->state.velocity.x*=ratio; work->state.velocity.y*=ratio; work->state.velocity.z*=ratio; }
        } else {
            fldManshipAdvanceRouteAndCheckStop(work); fldManshipAdvanceRouteAndCheckStop(work);
            lbl_80310B3C.words[flag>>5]|=1U<<(flag&31); lbl_80310A1C[counter]=0;
            work->state.unk258=0.0f; lbl_80346E2C=0; SET_STATE(task,work,4);
        }
        fldManshipMoveTowardRoutePoint(work); DRAW_WORK(work); break;
    }
    case 4: {
        s32 culled;
        if (scptTskUpdateActor(work)) break;
        CULL_WORK(work,culled); if (culled) break;
        switch (scptTskConsumeActorTaskRequest(work)) {
        case 2: {
            Work *current=task->unk24;
            params=current->mapRecord->parameters;
            START_POSITION(work,params);
            work->rotation.y=(s32)(182.04445f*work->mapRecord->initialYawDegrees); FORWARD_VECTOR(work); break;
        }
        case 1: task->unk19[0]=1; break;
        default:
            /* [V] The reference sign-extends this byte before comparing 200. */
            if (lbl_80310A1C[counter]<200) { work->state.unk258+=1.0f; ++lbl_80346E2C; }
            if (lbl_80346E2C>30) { lbl_80346E2C=0; ++lbl_80310A1C[counter]; } break;
        }
        DRAW_WORK(work); break;
    }
    case 255: SAVE_STATE(work); scptTskReleaseActor(work); texListRelease(work->textureList,0); mapReleaseTaskRecordAndCollider(task); break;
    }
finish:
    COMPLETE_TASK(task,work,255); gfxPopClipZ();
}

/* NON_MATCHING: fldManshipA - inlined culling/acceleration local/register scheduling and diagnostic-symbol extent differ. */
void fldManshipA(UnkTask *task)
{
    Work *work=task->unk24;
    MATRIX_BEGIN();
    switch (task->unk19[0]) {
    case 0:
        texLoadTexList(work->textureList); INIT_BASE(task,work);
        if (fldManshipIsNewState()) {
            Parameters *params=work->mapRecord->parameters;
            switch (params->fields.routeMode) {
            case 0: { SET_STATE(task,work,4); DRAW_WORK(work); gfxPopClipZ(); return; }
            case 1: case 2: {
                START_POSITION(work,params); ROUTE_INDEX(work); CHECK_OPTIONS(work,1,0,fldManshipAOptionCountError);
                FORWARD_VECTOR(work); SET_STATE(task,work,1); break;
            }
            }
        } else { RESTORE_STATE(task,work); goto finish; }
        /* fall through */
    case 1: ACTIVE_WORK(work); ACCELERATE(task,work,0); break;
    case 2: ACTIVE_WORK(work); CRUISE(task,work,0); break;
    case 3: ACTIVE_WORK(work); DECELERATE(task,work,0); break;
    case 4: ACTIVE_WORK(work); DRAW_WORK(work); break;
    case 255: SAVE_STATE(work); scptTskReleaseActor(work); texListRelease(work->textureList,0); mapReleaseTaskRecordAndCollider(task); break;
    }
finish:
    COMPLETE_TASK(task,work,255); gfxPopClipZ();
}

#pragma dont_inline on

s32 fldManshipAdvanceRouteAndCheckStop(Work *work)
{
    s32 stopCount,stopIndex;
    u32 stopCountWordIndex;
    Parameters *params;
    fldManshipMapRecord *resource;
    resource=work->mapRecord; stopCount=work->state.stopListBaseIndex; stopCountWordIndex=(u32)stopCount+1; params=resource->parameters; stopCount=params->words[stopCountWordIndex];
    if ((u32)params->fields.routeMode==1) {
        if (work->state.routeReversed) {
            if (!work->state.routePointIndex) { work->state.routeReversed=0; work->state.routePointIndex=1; }
            else --work->state.routePointIndex;
        } else {
            u32 nextPointIndex=work->state.routePointIndex+1;
            if (nextPointIndex==params->fields.routePointCount) { work->state.routeReversed=1; --work->state.routePointIndex; }
            else work->state.routePointIndex=nextPointIndex;
        }
    } else {
        u32 nextPointIndex=work->state.routePointIndex+1;
        if (nextPointIndex<params->fields.routePointCount) work->state.routePointIndex=nextPointIndex;
        else work->state.routePointIndex=0;
    }
    for (stopIndex=0;stopIndex<stopCount;++stopIndex) {
        if (work->state.routePointIndex==work->mapRecord->parameters->words[stopCountWordIndex+stopIndex+1]) return 1;
    }
    return 0;
}

#define NORMALIZE_ANGLE(angle) do { \
    if ((angle)>0) { while ((angle)>=0x8000) (angle)-=0x10000; } \
    else { while ((angle)<-0x8000) (angle)+=0x10000; } \
} while (0)
#define STEER_VECTOR(w,delta,axis,maxTurn,minTurn) do { \
    (axis).x=(w)->state.velocity.y*(delta).z-(w)->state.velocity.z*(delta).y; \
    (axis).y=(w)->state.velocity.z*(delta).x-(w)->state.velocity.x*(delta).z; \
    (axis).z=(w)->state.velocity.x*(delta).y-(w)->state.velocity.y*(delta).x; \
    if ((axis).x!=0.0f || (axis).y!=0.0f || (axis).z!=0.0f) { \
        f32 targetLength=fn_80291A5C((delta).x*(delta).x+(delta).y*(delta).y+(delta).z*(delta).z); \
        f32 xx=(w)->state.velocity.x*(w)->state.velocity.x; \
        f32 yy=(w)->state.velocity.y*(w)->state.velocity.y,zz=(w)->state.velocity.z*(w)->state.velocity.z; \
        f32 length=fn_80291A5C(zz+(xx+yy)); f32 radians; s32 angle; \
        targetLength=length*targetLength; \
        radians=acos(njInnerProduct(&(w)->state.velocity,&(delta))/targetLength); \
        angle=(s32)(10430.381f*radians); NORMALIZE_ANGLE(angle); \
        njUnitVector(&(axis)); njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0); \
        if (angle>(maxTurn)) njRotate(0,&(axis),maxTurn); \
        else if (angle<(minTurn)) njRotate(0,&(axis),minTurn); else njRotate(0,&(axis),angle); \
        njCalcVector(0,&(w)->state.velocity,&(w)->state.velocity); njPopMatrixEx(); \
    } \
} while (0)
#define VECTOR_YAW(w,save) do { \
    s32 angle,zero=0; \
    if (0.0f==(w)->state.velocity.x && 0.0f==(w)->state.velocity.z) zero=1; \
    if (zero) angle=0; \
    else { f32 radians=atan2((w)->state.velocity.z,(w)->state.velocity.x); angle=(s32)(10430.378f*radians); } \
    angle=0x4000-angle; (w)->rotation.y=angle; if (save) (w)->state.previousYaw=angle; \
} while (0)
#define MOVE_VECTOR(w) do { \
    (w)->position.x+=(w)->state.velocity.x; (w)->position.y+=(w)->state.velocity.y; (w)->position.z+=(w)->state.velocity.z; \
    (w)->rotation.x=(s32)((f32)(w)->rotation.x+((f32)-(s32)(182.04445f*(200.0f*(w)->state.velocity.y))-(f32)(w)->rotation.x)/fldManshipPitchSmoothingData[0]); \
    if ((w)->rotation.x>0x1555) (w)->rotation.x=0x1555; else if ((w)->rotation.x<-0x1555) (w)->rotation.x=-0x1555; \
    VECTOR_YAW(w,0); \
    switch ((w)->mapRecord->parameters->fields.bankMode) { \
    case 1: { s32 delta=(w)->rotation.y-(w)->state.previousYaw; NORMALIZE_ANGLE(delta); \
        delta*= (s32)(w)->mapRecord->parameters->fields.bankScale; (w)->rotation.z=(delta+7*(w)->rotation.z)>>3; \
        (w)->state.previousYaw=(w)->rotation.y; break; } \
    case 2: { s32 delta=(w)->state.previousYaw-(w)->rotation.y; NORMALIZE_ANGLE(delta); \
        delta*= (s32)(w)->mapRecord->parameters->fields.bankScale; (w)->rotation.z=(delta+3*(w)->rotation.z)>>2; \
        (w)->state.previousYaw=(w)->rotation.y; break; } \
    } \
} while (0)

void fldManshipAlignToRoutePoint(Work *work)
{
    Vec delta,axis;
    Parameters *params=work->mapRecord->parameters;
    s32 *coordinates=params->fields.routeCoordinates;
    u32 point=3*work->state.routePointIndex;
    s32 maxTurn=(s32)(1.82*params->fields.turnRateHundredthsDegrees),minTurn=-maxTurn;
    if (lbl_80310B3C.fields.unk88&0x8000) return;
    delta.x=coordinates[point]-work->position.x; delta.y=coordinates[point+1]-work->position.y; delta.z=coordinates[point+2]-work->position.z;
    STEER_VECTOR(work,delta,axis,maxTurn,minTurn);
    work->rotation.x=-(s32)(182.04445f*(200.0f*work->state.velocity.y));
    if (work->rotation.x>0x2000) work->rotation.x=0x2000; else if (work->rotation.x<-0x2000) work->rotation.x=-0x2000;
    VECTOR_YAW(work,1);
}

void fldManshipMoveTowardPlayer(Work *work)
{
    Vec delta,axis;
    Parameters *params=work->mapRecord->parameters;
    s32 maxTurn=(s32)(1.82*params->fields.turnRateHundredthsDegrees),minTurn=-maxTurn;
    Work *player;
    if (lbl_80310B3C.fields.unk88&0x8000) return;
    player=lbl_80347450;
    if (player && lbl_803473A8) {
        delta.x=player->position.x-work->position.x; delta.y=player->position.y-work->position.y; delta.z=player->position.z-work->position.z;
        STEER_VECTOR(work,delta,axis,maxTurn,minTurn); MOVE_VECTOR(work);
    }
}

void fldManshipMoveTowardRoutePoint(Work *work)
{
    Vec delta,axis;
    Parameters *params=work->mapRecord->parameters;
    s32 *coordinates=params->fields.routeCoordinates;
    u32 point=3*work->state.routePointIndex;
    s32 maxTurn=(s32)(1.82*params->fields.turnRateHundredthsDegrees),minTurn=-maxTurn;
    if (lbl_80310B3C.fields.unk88&0x8000) return;
    delta.x=coordinates[point]-work->position.x; delta.y=coordinates[point+1]-work->position.y; delta.z=coordinates[point+2]-work->position.z;
    STEER_VECTOR(work,delta,axis,maxTurn,minTurn); MOVE_VECTOR(work);
}

#define UPDATE_DISTANCE(slot) do { if ((f32)lbl_80303410[slot]<distance) distance=lbl_80303410[slot]; lbl_80303410[slot]=(s32)distance; } while (0)

void fldUpdatePriorityMinDistance(s32 category,f32 distance)
{
    switch (category) {
    case 3: UPDATE_DISTANCE(0); break;
    case 4: UPDATE_DISTANCE(1); break;
    case 20: UPDATE_DISTANCE(2); break;
    case 21: UPDATE_DISTANCE(3); break;
    case 22: UPDATE_DISTANCE(4); break;
    case 23: UPDATE_DISTANCE(5); break;
    case 24: UPDATE_DISTANCE(6); break;
    }
}

__declspec(section ".sdata2") const f32 fldManshipPitchSmoothingData[2]={5.0f,0.0f};
