#pragma dont_inline on
#include "game/field/fld_object_effects.h"
#include "game/system/game_state.h"

#pragma dont_inline on

typedef fldObjectWork Work;
typedef fldObjectVec3 Vec;
typedef fldObjectAngles3 Angles;
typedef fldObjectParameters Parameters;
typedef fldObjectTextureList TextureList;
typedef fldObjectGroundContact GroundContact;
typedef fldObjectTileSize TileSize;
typedef fldObjectFrameSequence FrameSequence;
typedef struct fldObjectCameraView {
    u8 unk0[0x10]; Vec position; u8 unk1C[0x20]; f32 unk3C;
} fldObjectCameraView;
typedef struct fldObjectPartyEntry {
    u8 unk0[0x18]; s16 currentHP; u8 unk1A[0x42];
} fldObjectPartyEntry;

extern Work *lbl_80347450;
extern fldObjectCameraView lbl_80311970;
extern u32 lbl_803474EC;
extern s32 rand(void);
extern f64 __fabs(f64);
extern f64 ceil(f64);
extern f32 njInnerProduct(Vec *,Vec *);
extern s32 fldEnvUpdateActorVisibility(Work *);
extern void fldStartDecayingVerticalShake(s32,s32,f32,f32);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern UnkTask *mapCreateTaskFromRecord(UnkTask *,UnkTaskCallback,u16,fldObjectRecord *);
extern void fldActorSetCameraPreset(s32,Work *);
extern void scptTskInit(UnkTask *);
extern void mldSetLinkedActorDrawMode(Work *,s32);
extern s32 scptTskUpdateActor(Work *);
extern void scptTskReleaseActor(Work *);
extern s32 scptTskConsumeActorTaskRequest(Work *);
extern void fldActorGetRecordPosition(Work *,Vec *);
extern void fldActorGetRecordAngles(Work *,Angles *);
extern s32 hasPassedTargetXZ(Vec *,Vec *,Vec *);
extern f32 vec3DistanceOrZero(Vec *,Vec *);
extern f32 fldActorGetScaledParameter(Work *,s32);
extern f32 fldActorGetScaledParameterAlt(Work *,s32);
extern void *fldActorGetRecordMotion(Work *,s32);
extern s32 fldActorHasRecordMotions(Work *);
extern s32 fldActorHasRecordTextures(Work *);
extern s32 fldActorHasTextures(Work *);
extern s32 fldActorHasParameterIndex(Work *,s32);
extern s32 fldActorHasParameterCount(Work *,s32);
extern s32 fldActorHasRecord(Work *);
extern f32 fldActorStepFadeOffset(f32,f32);
extern UnkTask **taskAllocPtrArray(s32);
extern void memFreeFieldIfPresent(void *);
extern void taskArrayRequestDestroyAndDetach(UnkTask **,s32);
extern void taskMarkForRemoval(UnkTask *);
extern UnkTask *fldCreateObjectTask(UnkTask *,UnkTaskCallback);
extern void memFreeField(void *);
extern void animFreeFrameSequence(FrameSequence *);
extern FrameSequence *animAllocFrameSequence(void);
extern void texAnimCacheReleaseBinding(u32 *,void *);
extern void *texAnimCacheAcquireBinding(u32 *,void *,TextureList *,TextureList *,TileSize *);
extern s32 fldVisibilityStepFadeToEndpoint(f32 *,f32);
extern void fldHouseReadVisibilityEvent(void *,s8 *,s8 *,s8 *);
extern void *fldHouseFindVisibilityEvent(Work *);
extern s32 fldVisibilityTestActorThreshold(Work *,s32);
extern void actorDrawTextureRange(Work *,u8,u8);
extern void actorDrawMotion(Work *);
extern void actorDrawAndStepSequenceMotion(Work *);
extern void actorDrawAndStepMotion(Work *);
extern void actorSequenceSetCursor(Work *,s16);
extern void actorSequenceStart(Work *,s32);
extern void actorDrawStaticModel(Work *);
extern void sndPlaySequence(s32,s32,s32);
extern void colliderUpdateWorldShapes(void *);
extern s32 colliderTestOverlap(void *,void *);
extern s32 collisionSnapPointToSurface(Vec *,GroundContact *);
extern GroundContact *collisionContactCreate(u16,u16,s32);
extern void texListRelease(TextureList *,s32);
extern void texLoadTexList(TextureList *);
extern void padStartRumblePulse(s32,s32);
extern f32 njCos(s32);
extern f32 fn_802918DC(f32);
extern f32 njSin(s32);
extern f32 fn_80291978(f32);
extern f32 fn_80291A5C(f32);
extern void njCalcPoint(void *,Vec *,Vec *);
extern f32 njScalor(Vec *);
extern f32 njUnitVector(Vec *);
extern void fn_80296EEC(s32,s32,s32);
extern void fn_8029CE6C(s32,s32,s32,s32,s32,s32);
extern __declspec(section ".sdata2") const f32 fldObjectFixedSortDepth[2];

/* [V] Indexed child/segment operations retain the reference's unchecked counts.
 * [I] Valid option counts are a caller precondition; runtime enforcement is unknown. */
#define PARAM(w) ((w)->record->parameters)
#define ZERO_VEC(v) do { (v)->x=0.0f; (v)->y=0.0f; (v)->z=0.0f; } while (0)
#define ZERO_ANGLES(v) do { (v)->fields.x=0; (v)->fields.y=0; (v)->fields.z=0; } while (0)
#define COPY_VEC(dst,src) do { (dst)->x=(src)->x; (dst)->y=(src)->y; (dst)->z=(src)->z; } while (0)
#define ADD_VEC(dst,src) do { (dst)->x+=(src)->x; (dst)->y+=(src)->y; (dst)->z+=(src)->z; } while (0)
#define MOVE_WORK(w) do { ADD_VEC(&(w)->position,&(w)->movement); \
    (w)->rotation.fields.x+=(w)->angularStep.fields.x; (w)->rotation.fields.y+=(w)->angularStep.fields.y; \
    (w)->rotation.fields.z+=(w)->angularStep.fields.z; } while (0)
#define SHOW_WORK(w) do { if (fldActorHasTextures(w)) texLoadTexList((w)->textureList); } while (0)
#define HIDE_WORK(w) do { if (fldActorHasTextures(w)) texListRelease((w)->textureList,0); } while (0)
#define DECREMENT(w) do { s32 ticks=(w)->ticksRemaining; if (ticks>0) --ticks; (w)->ticksRemaining=ticks; } while (0)
#define READ_FLOAT(w,kind,index,out) do { (out)=0.0f; \
    if (fldActorHasParameterCount(w,kind)) (out)=fldActorGetScaledParameter(w,index); } while (0)
#define READ_SPEED(w,kind,out) do { (out)=0.0f; \
    if (fldActorHasParameterCount(w,kind)) (out)=fldActorGetScaledParameterAlt(w,8); } while (0)
#define READ_WORD(w,kind,member,out) do { (out)=0; \
    if (fldActorHasParameterCount(w,kind)) (out)=PARAM(w)->member; } while (0)
#define READ_OPTION(w,kind,index,member,out) do { (out)=0; \
    if (fldActorHasParameterCount(w,kind)) { (out)=0; \
        if (fldActorHasParameterIndex(w,index)) (out)=PARAM(w)->member; } } while (0)
#define UPDATE_EVENT(w) do { if (w) { switch (scptTskConsumeActorTaskRequest(w)) { \
    case 1: (w)->stopRequested=0; break; case 2: (w)->stopRequested=1; break; } } } while (0)

#pragma dont_inline off

#define zeroVec(value) do { \
    if (value) { ZERO_VEC(value); } \
} while (0)

static inline void zeroAngles(Angles *value)
{
    if (value) { ZERO_ANGLES(value); }
}

#define vibration(work,amountValue,damping) do { \
    f32 vibrationAmount=(amountValue); \
    f32 distance; \
    if (work) { \
        distance=vec3DistanceOrZero(&work->position,&lbl_80311970.position); \
        if (distance>1.0f) vibrationAmount/=fn_80291A5C(distance); \
    } \
    vibrationAmount=__fabs(vibrationAmount); \
    if (vibrationAmount>5.0f) vibrationAmount=5.0f; \
    fldStartDecayingVerticalShake(0,2,vibrationAmount,damping); \
} while (0)

#define groundPoint(work,point,out) do { \
    s32 groundFound=0; \
    if ((point)) { \
        ZERO_VEC((point)); \
        if (work) { \
            GroundContact *probe; \
            COPY_VEC((point),&work->position); \
            probe=work->groundContact; \
            if ((point) && probe && collisionSnapPointToSurface((point),probe)==1 && (probe->surfaceFlags&0x2800)!=0x2800) groundFound=1; \
            (point)->y+=work->unk250; \
        } \
    } \
    (out)=groundFound; \
} while (0)

#define collisionDamage(work) do { \
    if (work->ticksRemaining<=0) { \
        s32 hit=0; \
        if (work && lbl_80347450 && colliderTestOverlap(lbl_80347450->collider,work->collider)) hit=1; \
        if (hit && work) { \
            s32 i; \
            vibration(work,100.0f,0.9f); \
            for (i=0;i<4;++i) { \
                s32 index=gameState.party[i]; \
                if (index>=0) { \
                    fldObjectPartyEntry *entry=(fldObjectPartyEntry *)&gameState.characters[index]; \
                    if (entry) { \
                        s32 health=entry->currentHP; \
                        if (health>301) entry->currentHP=health-300; \
                        else if (health>1) entry->currentHP=1; \
                    } \
                } \
            } \
            sndPlaySequence(2,5,1); padStartRumblePulse(0,15); work->ticksRemaining=60; \
        } \
    } \
} while (0)

/* NON_MATCHING: motmv - script-state register lifetimes, switch joins and literal-pool relocations differ. */
void motmv(UnkTask *task)
{
    Work *work;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0:
        SHOW_WORK(work); scptTskInit(task); mldSetLinkedActorDrawMode(work,2);
        work->secondaryMotion=fldActorGetRecordMotion(work,1);
        { s32 ticks; READ_WORD(work,17,unk2C,ticks); work->unk210=ticks;
          READ_WORD(work,17,unk28,ticks); work->unk20C=ticks; }
        task->unk19[0]=work->unk20C>0 ? 1:6;
        if (task->unk19[0]==6) break;
        /* fall through */
    case 1:
        fldActorGetRecordPosition(work,&work->position); fldActorGetRecordAngles(work,&work->rotation);
        work->motionFrame=0.0f;
        { f32 speed; READ_SPEED(work,17,speed); work->motionSpeed=speed; }
        work->ticksRemaining=work->unk20C; task->unk19[0]=2;
        /* fall through */
    case 2:
        if (scptTskUpdateActor(work)) break;
        actorDrawMotion(work);
        if (work->motionWrapped==1) {
            work->motionWrapped=0;
            if (work) {
                work->position.x+=fldActorGetScaledParameter(work,11);
                work->position.y+=fldActorGetScaledParameter(work,12);
                work->position.z+=fldActorGetScaledParameter(work,13);
            }
            if (work) {
                work->rotation.fields.x+=(s32)(182.04445f*fldActorGetScaledParameter(work,14));
                work->rotation.fields.y+=(s32)(182.04445f*fldActorGetScaledParameter(work,15));
                work->rotation.fields.z+=(s32)(182.04445f*fldActorGetScaledParameter(work,16));
            }
        }
        DECREMENT(work);
        if (work->ticksRemaining<=0) task->unk19[0]=work->unk210>0 ? 3:1;
        break;
    case 3:
        work->motionSpeed=0.0f; work->ticksRemaining=work->unk210; task->unk19[0]=4;
        /* fall through */
    case 4:
        actorDrawMotion(work); DECREMENT(work);
        if (work->ticksRemaining<=0) task->unk19[0]=1;
        break;
    case 5: case 255:
        scptTskReleaseActor(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 6: actorDrawStaticModel(work); break;
    case 254: break;
    }
}

/* NON_MATCHING: fldFallingBallCalcTargetVelocity - vector scalar evaluation and saved floating-register allocation differ. */
void fldFallingBallCalcTargetVelocity(Work *work,Vec *target,Vec *out)
{
    if (!out) return;
    zeroVec(out);
    if (fldActorHasParameterCount(work,15) && target) {
        f32 dz=target->z-work->position.z;
        f32 dx=target->x-work->position.x;
        f32 length=dx*dx+dz*dz;
        if (length!=0.0f) {
            f64 speed=__fabs(fldActorGetScaledParameter(work,11));
            f32 inverse=fn_80291978(length);
            f32 scale=(f32)speed*inverse;
            out->x=dx*scale; out->y=0.0f; out->z=dz*scale;
        }
    }
}

static inline void startPoint(Work *work,Vec *out,s32 kind)
{
    if (out) {
        ZERO_VEC(out);
        if (fldActorHasParameterCount(work,kind)) {
            out->x=PARAM(work)->unk24;
            out->y=(s32)PARAM(work)->unk28;
            out->z=(s32)PARAM(work)->unk2C;
        }
    }
}

/* NON_MATCHING: fldFallingBallReset - option conversion temporaries and nullable vector helper joins differ. */
void fldFallingBallReset(Work *work)
{
    f32 value;
    s32 angle;
    if (!work) return;
    fldActorSetCameraPreset(0,work); work->cameraPriority=5;
    if (fldActorHasRecord(work)) { COPY_VEC(&work->position,&work->record->position); }
    work->unk250=work ? 12.5f:0.0f;
    ZERO_ANGLES(&work->angularStep);
    angle=0;
    if (fldActorHasParameterCount(work,15)) angle=(s32)(182.04445f*(s32)PARAM(work)->unk3C);
    work->angularStep.fields.x=angle;
    READ_FLOAT(work,15,12,value); work->bounceSpeed=value;
    READ_FLOAT(work,15,13,value); work->gravityAcceleration=value;
    work->stopRequested=0; work->ticksRemaining=0;
    startPoint(work,&work->referencePosition,15);
    colliderUpdateWorldShapes(work->collider);
}

#pragma dont_inline on

/* NON_MATCHING: tamaoti - repeated collision/ground inline helper locals and state joins differ. */
void tamaoti(UnkTask *task)
{
    Work *work;
    Vec groundA,groundB;
    s32 valid;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0:
        work->groundContact=collisionContactCreate(0xFFFF,0xFFFF,2);
        if (!work->groundContact) break;
        SHOW_WORK(work); task->unk19[0]=1;
        /* fall through */
    case 1:
        if (scptTskConsumeActorTaskRequest(work)==1) task->unk19[0]=2;
        break;
    case 2:
        fldFallingBallReset(work); zeroVec(&work->movement);
        if (work) work->movement.y=-2.0f;
        task->unk19[0]=3;
        /* fall through */
    case 3:
        DECREMENT(work); UPDATE_EVENT(work); MOVE_WORK(work);
        groundPoint(work,&groundA,valid);
        if (!valid) task->unk19[0]=7;
        else if (work->position.y<=groundA.y) {
            fldFallingBallCalcTargetVelocity(work,&work->referencePosition,&work->movement);
            if (work) {
                work->position.y=groundA.y; work->movement.y=work->bounceSpeed;
                if (work->ticksRemaining<=0 || lbl_80311970.unk3C<=0.2f) vibration(work,3.0f,0.9f);
                sndPlaySequence(1,5,0); padStartRumblePulse(0,1);
            }
            task->unk19[0]=4;
        }
        colliderUpdateWorldShapes(work->collider); collisionDamage(work); actorDrawStaticModel(work); break;
    case 4:
        DECREMENT(work); UPDATE_EVENT(work); MOVE_WORK(work); work->movement.y-=work->gravityAcceleration;
        groundPoint(work,&groundB,valid);
        if (!valid || hasPassedTargetXZ(&work->position,&work->referencePosition,&work->movement)) task->unk19[0]=5;
        else if (work->position.y<=groundB.y) {
            work->position.y=groundB.y; work->movement.y=work->bounceSpeed;
            if (work->ticksRemaining<=0 || lbl_80311970.unk3C<=0.2f) vibration(work,3.0f,0.9f);
            sndPlaySequence(1,5,0); padStartRumblePulse(0,1);
        }
        colliderUpdateWorldShapes(work->collider); collisionDamage(work); actorDrawStaticModel(work); break;
    case 5:
        if (work->ticksRemaining<=0) vibration(work,3.0f,0.95f);
        task->unk19[0]=6;
        /* fall through */
    case 6:
        DECREMENT(work); UPDATE_EVENT(work); MOVE_WORK(work); work->movement.y-=work->gravityAcceleration;
        if (hasPassedTargetXZ(&work->position,&work->referencePosition,&work->movement)) {
            ZERO_VEC(&work->movement); work->movement.y=-2.0f; work->gravityAcceleration=0.0f;
        }
        if (work->position.y<=work->referencePosition.y) task->unk19[0]=work->stopRequested ? 1:2;
        colliderUpdateWorldShapes(work->collider); collisionDamage(work); actorDrawStaticModel(work); break;
    case 8: case 255:
        HIDE_WORK(work); memFreeField(work->groundContact); work->groundContact=0; mapReleaseTaskRecordAndCollider(task); break;
    case 7: actorDrawStaticModel(work); break;
    case 254: break;
    }
}

#pragma dont_inline off

/* NON_MATCHING: fldSnowChooseSpawnPosition - randomized radius/origin floating-register lifetimes differ. */
void fldSnowChooseSpawnPosition(Work *work,Vec *out)
{
    if (out) {
        ZERO_VEC(out);
        if (work) {
            f32 ox,oy,oz,radius=0.0f;
            s32 angle;
            if (fldActorHasRecord(work)) {
                ox=work->record->position.x; oy=work->record->position.y; oz=work->record->position.z;
            } else { ox=work->position.x; oy=work->position.y; oz=work->position.z; }
            if (fldActorHasParameterCount(work,12)) radius=(u32)PARAM(work)->unk24;
            radius*=0.000030517578f*rand();
            angle=(s32)(182.04445f*(360.0f*(0.000030517578f*rand())));
            out->x=radius*njCos(angle)+ox; out->y=oy;
            out->z=radius*njSin(angle)+oz;
        }
    }
}

#pragma dont_inline on

/* NON_MATCHING: fldSnowCreateParticleTask - child initialization and threshold temporary lifetimes differ. */
UnkTask *fldSnowCreateParticleTask(UnkTask *parent,s32 index,s32 count)
{
    UnkTask *child=0;
    Work *work;
    if (parent && (work=parent->unk24) && fldActorHasRecord(work) && index>=0 && count>0) {
        child=mapCreateTaskFromRecord(parent,fldSnowParticleTask,((Work *)parent->unk24)->recordIndex,((Work *)parent->unk24)->record);
        if (child) {
            Work *childWork=child->unk24;
            if (!childWork) mapReleaseTaskRecordAndCollider(child);
            else {
                f32 value=0.0f;
                if (index>=count) index%=count;
                childWork->childSlot=index;
                childWork=child->unk24;
                if (childWork) {
                    if (childWork) {
                        childWork->billboardMode=1; fldActorSetCameraPreset(0,childWork); childWork->cameraPriority=5;
                        zeroVec(&childWork->movement);
                        if (fldActorHasParameterCount(childWork,12)) value=-(f32)PARAM(childWork)->unk2C/100.0f;
                        childWork->movement.y=value; fldSnowChooseSpawnPosition(childWork,&childWork->position);
                    }
                value=0.0f;
                if (childWork) {
                    if (fldActorHasRecord(childWork)) {
                        f32 origin=childWork->record->position.y,range=0.0f;
                        if (childWork && fldActorHasParameterCount(childWork,12)) range=PARAM(childWork)->unk28;
                        value=origin-range;
                    } else value=childWork->position.y;
                }
                childWork->unk24C=value;
                }
            }
        }
    }
    return child;
}

#pragma dont_inline off

/* NON_MATCHING: fldSnowParticleTask - nullable parent/pool branch joins differ. */
void fldSnowParticleTask(UnkTask *task)
{
    Work *work;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0: SHOW_WORK(work); task->unk19[0]=2; break;
    case 2:
        if (work) { ADD_VEC(&work->position,&work->movement); actorDrawStaticModel(work); }
        if (work->position.y<=work->unk24C) task->unk19[0]=4;
        break;
    case 4: case 255:
        HIDE_WORK(work);
        if (task->unk8) {
            Work *parent=task->unk8->unk24;
            if (parent && parent->children) parent->children[work->childSlot]=0;
        }
        mapReleaseTaskRecordAndCollider(task); break;
    case 1: case 3: break;
    }
}

static inline s32 emitterInterval(Work *work)
{
    s32 interval=0;
    if (fldActorHasParameterCount(work,12)) {
        f32 velocity=0.0f,range=0.0f;
        u16 count;
        if (fldActorHasParameterCount(work,12)) velocity=-(f32)PARAM(work)->unk2C/100.0f;
        if (work && fldActorHasParameterCount(work,12)) range=PARAM(work)->unk28;
        if (velocity==0.0f || (count=work->childCount)==0) interval=0;
        else {
            f32 value=range/((u32)count*velocity);
            if (value<0.0f) value=-value;
            interval=(s32)fn_802918DC(value);
        }
    }
    return interval;
}

/* NON_MATCHING: yuki - pool-fill loop and repeated interval scalar/register allocation differ. */
void yuki(UnkTask *task)
{
    Work *work;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0:
        work->childSlot=0;
        { s32 count; READ_WORD(work,12,unk30,count); work->childCount=count; }
        work->children=taskAllocPtrArray(work->childCount);
        if (!work->children) { task->unk19[0]=3; break; }
        task->unk19[0]=1;
        /* fall through */
    case 1:
        if (scptTskConsumeActorTaskRequest(work)==1) {
            f32 velocity=0.0f,spacing;
            s32 interval,remaining;
            if (fldActorHasParameterCount(work,12)) velocity=-(f32)PARAM(work)->unk2C/100.0f;
            interval=emitterInterval(work); work->childSlot=0; remaining=work->childCount;
            spacing=velocity*(f32)interval;
            while (remaining>0) {
                UnkTask *child;
                Work *childWork;
                s32 index=work->childSlot;
                if ((u32)index>=(u32)work->childCount) work->childSlot=index%(s32)work->childCount;
                child=fldSnowCreateParticleTask(task,work->childSlot,work->childCount);
                if (!child) break;
                childWork=child->unk24;
                childWork->position.y+=spacing*remaining;
                --remaining;
                index=work->childSlot++; work->children[index]=child;
            }
            work->ticksRemaining=0; task->unk19[0]=2;
        }
        break;
    case 2:
        if (scptTskConsumeActorTaskRequest(work)!=2) {
            DECREMENT(work);
            if (work->ticksRemaining<=0) {
                s32 index=work->childSlot;
                UnkTask *child;
                if ((u32)index>=(u32)work->childCount) work->childSlot=index%(s32)work->childCount;
                if (work->children[work->childSlot]) break;
                child=fldSnowCreateParticleTask(task,work->childSlot,work->childCount);
                if (child) { index=work->childSlot++; work->children[index]=child; }
                work->ticksRemaining=emitterInterval(work);
            }
        } else {
            taskArrayRequestDestroyAndDetach(work->children,work->childCount); work->childSlot=0; task->unk19[0]=1;
        }
        break;
    case 4: case 255:
        taskArrayRequestDestroyAndDetach(work->children,work->childCount); memFreeFieldIfPresent(work->children);
        work->children=0; work->childCount=0; work->childSlot=0; mapReleaseTaskRecordAndCollider(task); break;
    case 3: break;
    }
}

f32 vecProjectionRatio(Vec *a,Vec *b)
{
    f32 result=fldObjectZero;
    if (a && b) {
        Vec second,first;
        f32 length;
        COPY_VEC(&first,a); COPY_VEC(&second,b);
        length=njScalor(&second);
        if (fldObjectZero!=length) {
            njUnitVector(&second);
            first.x/=length; first.y/=length; first.z/=length;
            result=njInnerProduct(&first,&second);
        }
    }
    return result;
}

#pragma dont_inline on

/* NON_MATCHING: hasi - option-vector conversions and player projection locals differ. */
void hasi(UnkTask *task)
{
    Work *work;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    if (task->unk19[0]!=254 && task->unk19[0]!=255 && task->unk19[0]!=0 && task->unk19[0]!=3 && !fldEnvUpdateActorVisibility(work)) return;
    switch (task->unk19[0]) {
    case 0:
        SHOW_WORK(work); fldActorSetCameraPreset(0,work);
        if (fldActorHasRecordMotions(work) && work->record->motions->count>=2) work->secondaryMotion=work->record->motions->entries[1];
        work->motionSpeed=0.0f; work->motionBlendStep=0.0f;
        work->unk24C=work->motion ? (f32)work->motion->frameCount-1.0f:0.0f;
        zeroVec(&work->referencePosition);
        if (fldActorHasParameterCount(work,14)) {
            work->referencePosition.x=PARAM(work)->unk24; work->referencePosition.y=(s32)PARAM(work)->unk28; work->referencePosition.z=(s32)PARAM(work)->unk2C;
        }
        zeroVec(&work->endPosition);
        if (fldActorHasParameterCount(work,14)) {
            work->endPosition.x=(s32)PARAM(work)->unk30; work->endPosition.y=(s32)PARAM(work)->unk34; work->endPosition.z=(s32)PARAM(work)->unk38;
        }
        work->movement.x=work->endPosition.x-work->referencePosition.x;
        work->movement.y=work->endPosition.y-work->referencePosition.y;
        work->movement.z=work->endPosition.z-work->referencePosition.z;
        work->cameraPriority=5; task->unk19[0]=1; break;
    case 1:
        if (lbl_80347450 && lbl_80347450->groundContact && fldActorHasRecord(work) && work->record->id==lbl_80347450->groundContact->objectId) {
            Vec delta;
            f32 ratio;
            delta.x=lbl_80347450->position.x-work->referencePosition.x;
            delta.y=lbl_80347450->position.y-work->referencePosition.y;
            delta.z=lbl_80347450->position.z-work->referencePosition.z;
            ratio=vecProjectionRatio(&delta,&work->movement);
            if (ratio<=0.0f || ratio>1.0f) work->motionFrame=0.0f;
            else work->motionFrame=ratio*work->unk24C;
        } else work->motionFrame=0.0f;
        actorDrawMotion(work); break;
    case 3: case 255: HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    }
}

#pragma dont_inline off

/* NON_MATCHING: kagi - signed displacement conversion and bounce-test branch joins differ. */
void kagi(UnkTask *task)
{
    Work *work=task->unk24;
    switch (task->unk19[0]) {
    case 0:
        SHOW_WORK(work); fldActorSetCameraPreset(0,work); work->cameraPriority=5; zeroVec(&work->movement);
        if (fldActorHasParameterCount(work,13)) {
            f32 speed;
            f32 displacement;
            work->referencePosition.x=PARAM(work)->unk24; work->referencePosition.y=(s32)PARAM(work)->unk28; work->referencePosition.z=(s32)PARAM(work)->unk2C;
            displacement=(s32)PARAM(work)->unk30; speed=(f32)PARAM(work)->unk34/100.0f;
            if (displacement<0.0f) speed=-speed;
            work->endPosition.y=work->referencePosition.y+displacement; work->movement.y=speed;
        } else {
            COPY_VEC(&work->referencePosition,&work->position); work->endPosition.y=work->position.y; work->movement.y=0.0f;
        }
        task->unk19[0]=1; break;
    case 1:
        ADD_VEC(&work->position,&work->movement);
        if ((work->movement.y<0.0f && work->position.y<work->endPosition.y) || (work->movement.y>0.0f && work->position.y>work->endPosition.y)) {
            COPY_VEC(&work->position,&work->referencePosition);
        }
        if (fldEnvUpdateActorVisibility(work)) actorDrawStaticModel(work);
        break;
    case 2: case 255: HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    }
}

/* NON_MATCHING: wall - null-work branch layout and signed-conversion bias relocation remain after bounded permutation and two source probes. */
void wall(UnkTask *task)
{
    Work *work;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    if (task->unk19[0]!=254 && task->unk19[0]!=255 && task->unk19[0]!=0 && task->unk19[0]!=3 && !fldEnvUpdateActorVisibility(work)) return;
    switch (task->unk19[0]) {
    case 0: {
        s32 order;
        SHOW_WORK(work); fldActorSetCameraPreset(0,work); work->cameraPriority=5;
        order=PARAM(work)->count>3 ? PARAM(work)->sortOrder:0;
        if (order>0) task->unk20=-10000.0f+order;
        task->unk19[0]=1; break;
    }
    case 1: {
        u32 flags=PARAM(work)->count>4 ? PARAM(work)->renderFlags:0;
        if (flags&4) {
            fn_8029CE6C(6,128,0,6,128,1); actorDrawMotion(work); fn_8029CE6C(4,0,0,7,0,1);
        } else actorDrawMotion(work);
        break;
    }
    case 3: case 255: HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 254: break;
    }
}

static inline void storeAxis(s32 kind,u8 *out)
{
    if (out) {
        u8 axis;
        switch (kind) {
        case 0: case 1: axis=0; break;
        case 2: case 3: axis=1; break;
        case 4: case 5: axis=2; break;
        default: axis=0; break;
        }
        *out=axis;
    }
}

static inline void storeStep(s32 kind,s32 step,s32 *out)
{
    if (out) {
        switch (kind) {
        case 0: case 2: case 4: break;
        case 1: case 3: case 5: step=-step; break;
        default: step=0; break;
        }
        *out=(s32)(182.04445f*step);
    }
}

static inline void initAxis(Work *work,s32 kind)
{
    if (work) {
        s32 axisKind,step;
        fldActorSetCameraPreset(0,work); work->cameraPriority=5;
        if (fldActorHasParameterCount(work,kind)) { axisKind=PARAM(work)->unk24; step=PARAM(work)->unk28; }
        else { axisKind=0; step=axisKind; }
        storeAxis(axisKind,&work->unk21C);
        storeStep(axisKind,step,&work->unk210);
    }
}

/* NON_MATCHING: rollmot - axis initializer and motion-speed temporary allocation differ. */
void rollmot(UnkTask *task)
{
    Work *work=task->unk24;
    switch (task->unk19[0]) {
    case 0:
        SHOW_WORK(work);
        if (work) {
            initAxis(work,11); work->secondaryMotion=fldActorGetRecordMotion(work,1);
            if (fldActorHasParameterCount(work,11)) work->motionSpeed=fldActorGetScaledParameterAlt(work,10);
            work->useOffsetTransform=1; zeroVec(&work->translationOffset); zeroAngles(&work->rotationOffset);
        }
        scptTskInit(task); mldSetLinkedActorDrawMode(work,2); task->unk19[0]=1;
        /* fall through */
    case 1:
        if (!scptTskUpdateActor(work)) {
            work->rotationOffset.axis[work->unk21C]+=work->unk210; fldEnvUpdateActorVisibility(work); actorDrawMotion(work);
        }
        break;
    case 3: case 255: scptTskReleaseActor(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    }
}

/* NON_MATCHING: rollax - axis initializer lifetime and task initialization statement scheduling differ. */
void rollax(UnkTask *task)
{
    Work *work=task->unk24;
    switch (task->unk19[0]) {
    case 0:
        SHOW_WORK(work); initAxis(work,10);
        work->useOffsetTransform=1; zeroVec(&work->translationOffset); zeroAngles(&work->rotationOffset);
        scptTskInit(task); mldSetLinkedActorDrawMode(work,0); task->unk19[0]=1;
        task->unk20=-1000.0f; work->drawMode|=0x4000;
        /* fall through */
    case 1:
        if (!scptTskUpdateActor(work)) {
            work->rotationOffset.axis[work->unk21C]+=work->unk210;
            if (fldEnvUpdateActorVisibility(work)) actorDrawStaticModel(work);
        }
        break;
    case 3: case 255: scptTskReleaseActor(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    }
}

/* NON_MATCHING: roll1 - signed-conversion bias and axis-scale literal-pool relocations remain after bounded permutation and three source probes. */
void roll1(UnkTask *task)
{
    Work *work=task->unk24;
    switch (task->unk19[0]) {
    case 0:
        SHOW_WORK(work); initAxis(work,10); scptTskInit(task); mldSetLinkedActorDrawMode(work,0);
        task->unk20=-1000.0f; task->unk19[0]=1;
        /* fall through */
    case 1:
        if (!scptTskUpdateActor(work)) {
            work->rotation.axis[work->unk21C]+=work->unk210;
            if (fldEnvUpdateActorVisibility(work)) actorDrawStaticModel(work);
        }
        break;
    case 3: case 255: scptTskReleaseActor(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 254: break;
    }
}

void fldSmokeStepAndDrawParticle(Work *work,UnkTask *parent)
{
    if (work) {
        f32 alpha;
        Work *parentWork;
        ADD_VEC(&work->position,&work->movement); ADD_VEC(&work->scale,&work->scaleStep);
        work->fadeOffset=fldActorStepFadeOffset(work->fadeOffset,work->unk250); fldEnvUpdateActorVisibility(work);
        if (parent && (parentWork=parent->unk24)) {
            alpha=work->fadeOffset; work->fadeOffset+=parentWork->fadeOffset;
            actorDrawTextureRange(work,work->firstTexture,work->textureCount); work->fadeOffset=alpha;
        } else actorDrawTextureRange(work,work->firstTexture,work->textureCount);
    }
}

/* NON_MATCHING: fldSmokeReadVelocity - unsigned conversion bias uses a compiler-generated literal-pool symbol. */
void fldSmokeReadVelocity(Work *work,Vec *out)
{
    if (fldActorHasParameterCount(work,14) && out) {
        f32 speed;
        out->x=fldObjectZero; out->y=fldObjectZero; out->z=fldObjectZero;
        speed=(f32)PARAM(work)->unk28/fldObjectPercentDivisor;
        switch ((s32)PARAM(work)->unk2C) {
        case -1: break;
        case 0: out->x=speed; break;
        case 1: out->x=-speed; break;
        case 2: out->y=speed; break;
        case 3: out->y=-speed; break;
        case 4: out->z=speed; break;
        case 5: out->z=-speed; break;
        }
    }
}

#define INITIAL_ALPHA(work,out) do { \
    f32 alphaValue=0.0f; \
    if (fldActorHasParameterCount(work,14)) { \
        f32 candidate=-1.0f+(f32)PARAM(work)->unk34/100.0f; \
        f32 upper=0.0f; \
        if (candidate>upper) { } else upper=candidate; \
        alphaValue=-1.0f; \
        if (upper<alphaValue) { } else alphaValue=upper; \
    } \
    (out)=alphaValue; \
} while (0)

#define ALPHA_RATE(work,out) do { \
    f32 alphaRateValue=-1.0f; \
    if (fldActorHasParameterCount(work,14)) { \
        f32 candidate=-(f32)PARAM(work)->unk38/100.0f; \
        alphaRateValue=-0.01f; \
        if (candidate>alphaRateValue) { } else alphaRateValue=candidate; \
    } \
    (out)=alphaRateValue; \
} while (0)

#pragma dont_inline on

/* NON_MATCHING: fldSmokeInitParticle - lower alpha/rate clamp joins and conversion-bias relocations remain after three source probes; permuter preflight rejected generated-symbol differences. */
void fldSmokeInitParticle(Work *work)
{
    if (work) {
        work->textureCount=0; work->firstTexture=0;
        if (fldActorHasTextures(work)) work->textureCount=work->textureList->count;
        if (fldActorHasRecordTextures(work)) {
            work->textureList=work->record->textures;
            if (work->textureCount>0) {
                u32 segments=work->record->textures->count/work->textureCount;
                work->firstTexture=work->textureCount*(work->unk21C%segments);
            }
        }
        SHOW_WORK(work);
        if (work) {
            work->billboardMode=3; fldActorSetCameraPreset(0,work);
            {
                f32 alpha=fldObjectZero;
                if (fldActorHasParameterCount(work,14)) {
                    f32 candidate=-1.0f+(f32)PARAM(work)->unk34/fldObjectPercentDivisor;
                    f32 upper=candidate>fldObjectZero ? fldObjectZero:candidate;
                    alpha=-1.0f;
                    if (!(upper<alpha)) alpha=upper;
                }
                work->fadeOffset=alpha;
            }
            {
                f32 rate=-1.0f;
                if (fldActorHasParameterCount(work,14)) {
                    f32 candidate=-(f32)PARAM(work)->unk38/fldObjectPercentDivisor;
                    rate=-0.01f;
                    if (!(candidate>rate)) rate=candidate;
                }
                work->unk250=rate;
            }
            if (&work->scaleStep && fldActorHasRecord(work) && fldActorHasParameterCount(work,14)) {
                f32 factor=(f32)PARAM(work)->unk30/fldObjectPercentDivisor;
                work->scaleStep.x=factor*work->record->scale.x;
                work->scaleStep.y=factor*work->record->scale.y;
                work->scaleStep.z=factor*work->record->scale.z;
            }
            fldSmokeReadVelocity(work,&work->movement); work->cameraPriority=5;
        }
        work->position.y+=0.3f*(fldObjectRandomUnitScale*rand())-0.15f;
        work->position.x+=0.5f*(work->unk21C&1)-0.25f;
        work->position.z+=0.5f*(work->unk21C&1)-0.25f;
    }
}

#pragma dont_inline off

#pragma dont_inline on

/* NON_MATCHING: fldSmokeParticleTask - child cleanup index/parent temporary allocation differs. */
void fldSmokeParticleTask(UnkTask *task)
{
    Work *work;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0: fldSmokeInitParticle(work); task->unk19[0]=2; break;
    case 2: {
        Vec transformed;
        fldSmokeStepAndDrawParticle(work,task->unk8); njCalcPoint(0,&work->position,&transformed);
        task->unk20=-1000.0f+transformed.z;
        if (work->fadeOffset<=-1.0f) { work->fadeOffset=-1.0f; task->unk19[0]=4; }
        break;
    }
    case 4: case 255:
        HIDE_WORK(work);
        if (task->unk8) {
            Work *parent=task->unk8->unk24;
            if (parent && parent->children && work->unk20C>=0) parent->children[work->unk20C]=0;
        }
        mapReleaseTaskRecordAndCollider(task); break;
    }
}

#pragma dont_inline off

/* NON_MATCHING: fldSmokeStepVisibilityFade - floating step relocations differ within the shared literal pool. */
void fldSmokeStepVisibilityFade(Work *work)
{
    if (work) {
        void *event=fldHouseFindVisibilityEvent(work);
        fldHouseReadVisibilityEvent(event,&work->visibilityActive,&work->visibilityLimit,&work->visibilityTargetIndex);
        switch (work->visibilityFadeState) {
        case 0:
            if (work->visibilityActive && fldVisibilityTestActorThreshold(work,work->visibilityLimit)) work->visibilityFadeState=1;
            break;
        case 1:
            if (fldVisibilityStepFadeToEndpoint(&work->fadeOffset,-0.04f)) work->visibilityFadeState=2;
            break;
        case 2:
            if (!work->visibilityActive || !fldVisibilityTestActorThreshold(work,work->visibilityLimit)) work->visibilityFadeState=3;
            break;
        case 3:
            if (fldVisibilityStepFadeToEndpoint(&work->fadeOffset,0.04f)) work->visibilityFadeState=0;
            break;
        }
    }
}

#define EMITTER_PERIOD(work,out) do { \
    s32 periodValue=1; \
    if (fldActorHasParameterCount(work,14)) { \
        s32 candidate=PARAM(work)->unk24; \
        periodValue=1; \
        if (candidate<1) { } else periodValue=candidate; \
    } \
    (out)=periodValue; \
} while (0)

#pragma dont_inline on

/* NON_MATCHING: smoke1 - lifetime rounding and emitter child/index register allocation differ. */
void smoke1(UnkTask *task)
{
    Work *work;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0: {
        s32 count=0;
        if (fldActorHasParameterCount(work,14)) {
            s32 period;
            f32 start,rate,lifespan;
            EMITTER_PERIOD(work,period); INITIAL_ALPHA(work,start); ALPHA_RATE(work,rate);
            lifespan=ceil((-1.0f-start)/rate);
            count=(s32)(f32)ceil((2.0f+lifespan)/(f32)period);
        }
        work->unk210=count; work->children=taskAllocPtrArray(work->unk210); work->unk20C=0; work->fadeOffset=0.0f;
        if (work->unk210<=0) { task->unk19[0]=2; break; }
        EMITTER_PERIOD(work,work->ticksRemaining); task->unk19[0]=1;
    }
        /* fall through */
    case 1:
        fldSmokeStepVisibilityFade(work); DECREMENT(work);
        if (work->ticksRemaining<=0) {
            if (work->unk20C>=work->unk210) work->unk20C=0;
            if (work->children && !work->children[work->unk20C] && work->unk210>0) {
                UnkTask *child=mapCreateTaskFromRecord(task,fldSmokeParticleTask,work->recordIndex,work->record);
                Work *childWork;
                if (child && (childWork=child->unk24)) {
                    work->children[work->unk20C]=child;
                    childWork->unk21C=work->unk21C++;
                    childWork->unk20C=work->unk20C++;
                }
            }
            EMITTER_PERIOD(work,work->ticksRemaining);
        }
        break;
    case 3: case 255:
        taskArrayRequestDestroyAndDetach(work->children,work->unk210); memFreeFieldIfPresent(work->children);
        work->children=0; work->unk20C=0; work->unk210=0; mapReleaseTaskRecordAndCollider(task); break;
    case 2: break;
    }
}

#pragma dont_inline off

#define releaseNode(work) do { \
    if (work) { \
        if ((work)->sequence) { \
            (work)->sequence->table=0; animFreeFrameSequence((work)->sequence); (work)->sequence=0; \
        } \
        if ((work)->textureBinding) { \
            texAnimCacheReleaseBinding(&lbl_803474EC,(work)->textureBinding); (work)->textureBinding=0; \
        } \
    } \
} while (0)

static inline s32 nodeFinished(Work *work)
{
    s32 finished=1;
    if (work) {
        u32 mode;
        READ_OPTION(work,21,19,unk50,mode);
        finished=mode==0;
        if (!finished) {
            u32 current=work->sequence->wrapped;
            finished=(current|(0U-current))>>31;
        }
    }
    return finished;
}

/* NON_MATCHING: fldObjectStepTimedAnimation - repeated completion-mode queries and timer branch joins differ. */
s32 fldObjectStepTimedAnimation(Work *work)
{
    s32 done=1;
    if (work && work->sequence) {
        done=0;
        if (scptTskUpdateActor(work)) return done;
        if (nodeFinished(work)) actorDrawAndStepMotion(work);
        else actorDrawAndStepSequenceMotion(work);
        if (work->motionWrapped) work->motionSpeed=0.0f;
        DECREMENT(work);
        if (work->ticksRemaining<=0) done=1;
        else if ((work->motionWrapped || !work->motion) && nodeFinished(work)) done=1;
    }
    return done;
}

/* [V] The setup blocks differ in option count, pair indices, mode and stream
 * addresses. Keep their reads in the reference's order, including repeated gates. */
#define SETUP_NODE(w,rangeValue,kindValue,pairA,pairB,fieldA,fieldB,modeIndex,modeField,tailIndex,tailField,previous,out) do { \
    (out)=0; \
    if (w) { \
        u32 sequenceCount=0,sequenceDelay=0; u32 *stream=0; \
        if (&(rangeValue)) { \
            if (fldActorHasParameterIndex(w,pairA) && fldActorHasParameterIndex(w,pairB)) { \
                Parameters *pairOptions=PARAM(w); \
                (rangeValue).width=pairOptions->fieldA; (rangeValue).height=pairOptions->fieldB; \
            } else { (rangeValue).width=0; (rangeValue).height=0; } \
        } \
        if (fldActorHasParameterCount(w,kindValue)) { sequenceCount=0; \
            if (fldActorHasParameterIndex(w,tailIndex)) sequenceCount=PARAM(w)->count-(tailIndex); } \
        READ_OPTION(w,kindValue,modeIndex,modeField,sequenceDelay); \
        if (fldActorHasParameterCount(w,kindValue)) { stream=0; \
            if (fldActorHasParameterIndex(w,tailIndex)) stream=&PARAM(w)->tailField; } \
        (out)=fldObjectInitTextureSequence(w,&(rangeValue),sequenceCount,sequenceDelay,stream,previous); \
    } \
} while (0)

#define NODE_RENDER(work,out) do { \
    TextureList *renderValue=0; \
    if (work) renderValue=fldActorHasRecordTextures(work) ? (work)->record->textures:(work)->textureList; \
    (out)=renderValue; \
} while (0)

#define MOTION_MODE(work,kind,out) do { \
    s16 motionModeValue=0; \
    if (fldActorHasParameterCount(work,kind)) { \
        motionModeValue=0; \
        switch ((s32)PARAM(work)->unk28) { \
        case 0: break; \
        case 1: motionModeValue=2; break; \
        case 2: motionModeValue=3; break; \
        case 3: motionModeValue=4; break; \
        case 4: motionModeValue=1; break; \
        } \
    } \
    (out)=motionModeValue; \
} while (0)

#define restartMotion(work,kind) do { \
    if (work) { \
        f32 restartSpeed; \
        if (work) { (work)->motionFrame=0.0f; (work)->motionWrapped=0; actorSequenceSetCursor(work,0); } \
        READ_SPEED(work,kind,restartSpeed); (work)->motionSpeed=restartSpeed; \
    } \
} while (0)

#define WAIT_MOTION(work,out) do { \
    s32 waitDone=1; \
    if (work) { \
        waitDone=0; \
        if (!scptTskUpdateActor(work)) { \
            s32 enabled=0; \
            if (fldActorHasParameterCount(work,21) && PARAM(work)->unk34!=0) enabled=1; \
            if (enabled) actorDrawAndStepMotion(work); \
            DECREMENT(work); \
            if ((work)->ticksRemaining<=0) waitDone=1; \
        } \
    } \
    (out)=waitDone; \
} while (0)

static inline s32 pauseTicks(Work *work,s32 kind)
{
    s32 ticks;
    READ_OPTION(work,kind,10,unk2C,ticks);
    return ticks>0 ? ticks:0;
}

#pragma dont_inline on

/* NON_MATCHING: timingPmot - inline node setup and wait/restart local/register lifetimes differ. */
void timingPmot(UnkTask *task)
{
    Work *work;
    TileSize range;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0: {
        TextureList *previous=work->textureList;
        s32 initialized;
        u32 mode;
        NODE_RENDER(work,work->textureList); SHOW_WORK(work);
        SETUP_NODE(work,range,21,17,18,unk48,unk4C,19,unk50,20,unk54,previous,initialized);
        if (!initialized) task->unk19[0]=6;
        scptTskInit(task);
        if (task->unk19[0]==6) break;
        READ_OPTION(work,21,19,unk50,mode); if (mode==0) mldSetLinkedActorDrawMode(work,3); else mldSetLinkedActorDrawMode(work,4);
        work->secondaryMotion=fldActorGetRecordMotion(work,1); work->motionSpeed=0.0f; MOTION_MODE(work,21,work->billboardMode);
        { s32 ticks; READ_WORD(work,21,unk2C,ticks); work->ticksRemaining=ticks; }
        if (work->ticksRemaining>0) {
            s32 done; WAIT_MOTION(work,done);
            if (done) task->unk19[0]=2; else task->unk19[0]=4; break;
        }
        task->unk19[0]=2;
    }
        /* fall through */
    case 2:
        restartMotion(work,21);
        { s32 ticks; READ_WORD(work,21,unk30,ticks); work->ticksRemaining=ticks; }
        task->unk19[0]=3;
        /* fall through */
    case 3:
        if (fldObjectStepTimedAnimation(work)) task->unk19[0]=work->ticksRemaining>0 ? 4:2;
        break;
    case 4: { s32 done; WAIT_MOTION(work,done); if (done) task->unk19[0]=2; break; }
    case 5: case 255:
        scptTskReleaseActor(work); releaseNode(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 6: actorDrawStaticModel(work); break;
    case 254: break;
    }
}

#pragma dont_inline off

/* NON_MATCHING: pcharandever - paired animation hold/restart state locals and branch joins differ. */
void pcharandever(UnkTask *task)
{
    Work *work;
    TileSize range;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0: {
        TextureList *previous=work->textureList;
        s32 initialized;
        f32 speed;
        NODE_RENDER(work,work->textureList); SHOW_WORK(work);
        SETUP_NODE(work,range,15,11,12,unk30,unk34,13,unk38,14,unk3C,previous,initialized);
        task->unk19[0]=initialized==1 ? 1:9; scptTskInit(task);
        if (task->unk19[0]==9) break;
        work->unk250=0.0f; work->savedSequenceCursor=0; mldSetLinkedActorDrawMode(work,4);
        work->secondaryMotion=fldActorGetRecordMotion(work,1); READ_SPEED(work,15,speed); work->motionSpeed=speed;
        MOTION_MODE(work,15,work->billboardMode);
    }
        /* fall through */
    case 1: work->ticksRemaining=pauseTicks(work,15); task->unk19[0]=2;
        /* fall through */
    case 2:
        if (scptTskUpdateActor(work)) break;
        DECREMENT(work);
        if (work->ticksRemaining<=0) task->unk19[0]=(0.000030517578f*rand()<0.5f) ? 3:1;
        break;
    case 3: restartMotion(work,15); task->unk19[0]=4;
        /* fall through */
    case 4:
        if (scptTskUpdateActor(work)) break;
        if (work) {
            work->unk250=work->motionFrame;
            if (work->sequence) work->savedSequenceCursor=work->sequence->cursor;
        }
        actorDrawAndStepSequenceMotion(work);
        if (work->sequence->wrapped==0 && work->motionWrapped==1) work->motionWrapped=0;
        if (work->sequence->wrapped==1) {
            work->motionFrame=work->unk250; actorSequenceSetCursor(work,work->savedSequenceCursor); task->unk19[0]=5;
        }
        break;
    case 5: work->motionWrapped=0; work->motionSpeed=0.0f; task->unk19[0]=6;
        /* fall through */
    case 6: work->ticksRemaining=pauseTicks(work,15); task->unk19[0]=7;
        /* fall through */
    case 7:
        if (scptTskUpdateActor(work)) break;
        actorDrawAndStepMotion(work); DECREMENT(work);
        if (work->ticksRemaining<=0) task->unk19[0]=(0.000030517578f*rand()<0.5f) ? 3:6;
        break;
    case 8: case 255:
        scptTskReleaseActor(work); releaseNode(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 9: actorDrawStaticModel(work); break;
    case 254: break;
    }
}

/* NON_MATCHING: pcharand - inline animation setup and randomized wait local/register allocation differ. */
void pcharand(UnkTask *task)
{
    Work *work;
    TileSize range;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0: {
        TextureList *previous=work->textureList;
        s32 initialized;
        f32 speed;
        NODE_RENDER(work,work->textureList); SHOW_WORK(work);
        SETUP_NODE(work,range,15,11,12,unk30,unk34,13,unk38,14,unk3C,previous,initialized);
        task->unk19[0]=initialized==1 ? 1:6; scptTskInit(task);
        if (task->unk19[0]==6) break;
        mldSetLinkedActorDrawMode(work,4); work->secondaryMotion=fldActorGetRecordMotion(work,1);
        READ_SPEED(work,15,speed); work->motionSpeed=speed; MOTION_MODE(work,15,work->billboardMode);
    }
        /* fall through */
    case 1: work->ticksRemaining=pauseTicks(work,15); task->unk19[0]=2;
        /* fall through */
    case 2:
        if (scptTskUpdateActor(work)) break;
        DECREMENT(work);
        if (work->ticksRemaining<=0) task->unk19[0]=(0.000030517578f*rand()<0.5f) ? 3:1;
        break;
    case 3: restartMotion(work,15); task->unk19[0]=4;
        /* fall through */
    case 4:
        if (scptTskUpdateActor(work)) break;
        actorDrawAndStepSequenceMotion(work);
        if (work->sequence->wrapped==1) task->unk19[0]=1;
        break;
    case 5: case 255:
        scptTskReleaseActor(work); releaseNode(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 6: actorDrawStaticModel(work); break;
    case 254: break;
    }
}

/* NON_MATCHING: sndTaskPlayAfterDelay - timer branch and signed sound-byte argument scheduling differ. */
void sndTaskPlayAfterDelay(UnkTask *task)
{
    Work *work;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0:
        if (work->ticksRemaining>0) {
            s32 ticks=work->ticksRemaining;
            if (ticks>0) --ticks;
            work->ticksRemaining=ticks;
        }
        else {
            sndPlaySequence(work->unk20C,(s8)work->unk210,(s8)work->unk214); taskMarkForRemoval(task);
        }
        break;
    case 254: break;
    }
}

/* NON_MATCHING: motrandse - node setup and deferred sound-task local/register allocation differ. */
void motrandse(UnkTask *task)
{
    Work *work;
    TileSize range;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0: {
        TextureList *previous=work->textureList;
        s32 initialized;
        f32 speed;
        NODE_RENDER(work,work->textureList); SHOW_WORK(work);
        SETUP_NODE(work,range,19,15,16,unk40,unk44,17,unk48,18,unk4C,previous,initialized);
        task->unk19[0]=initialized==1 ? 1:6; scptTskInit(task);
        if (task->unk19[0]==6) break;
        mldSetLinkedActorDrawMode(work,4); work->secondaryMotion=fldActorGetRecordMotion(work,1);
        READ_SPEED(work,19,speed); work->motionSpeed=speed; MOTION_MODE(work,19,work->billboardMode);
    }
        /* fall through */
    case 1:
        if (work) { restartMotion(work,19); work->ticksRemaining=pauseTicks(work,19); }
        task->unk19[0]=2;
        /* fall through */
    case 2:
        if (scptTskUpdateActor(work)) break;
        DECREMENT(work);
        if (work->ticksRemaining<=0) task->unk19[0]=(0.000030517578f*rand()<0.5f) ? 3:1;
        break;
    case 3:
        if (fldActorHasParameterCount(work,19)) {
            Parameters *params=PARAM(work);
            s32 sound=params->unk30,bank=params->unk34,index=params->unk38,ticks=params->unk3C;
            UnkTask *soundTask=fldCreateObjectTask(task,sndTaskPlayAfterDelay);
            if (soundTask) {
                ((Work *)soundTask->unk24)->unk20C=sound;
                ((Work *)soundTask->unk24)->unk210=bank;
                ((Work *)soundTask->unk24)->unk214=index;
                ((Work *)soundTask->unk24)->ticksRemaining=ticks;
            }
        }
        task->unk19[0]=4;
        /* fall through */
    case 4:
        if (scptTskUpdateActor(work)) break;
        actorDrawAndStepSequenceMotion(work);
        if (work->motionWrapped==1) task->unk19[0]=1;
        break;
    case 5: case 255:
        scptTskReleaseActor(work); releaseNode(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 6: actorDrawStaticModel(work); break;
    case 254: break;
    }
}

/* NON_MATCHING: motrand - inline animation setup and wait/restart branch joins differ. */
void motrand(UnkTask *task)
{
    Work *work;
    TileSize range;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0: {
        TextureList *previous=work->textureList;
        s32 initialized;
        f32 speed;
        NODE_RENDER(work,work->textureList); SHOW_WORK(work);
        SETUP_NODE(work,range,15,11,12,unk30,unk34,13,unk38,14,unk3C,previous,initialized);
        task->unk19[0]=initialized==1 ? 1:5; scptTskInit(task);
        if (task->unk19[0]==5) break;
        mldSetLinkedActorDrawMode(work,4); work->secondaryMotion=fldActorGetRecordMotion(work,1);
        READ_SPEED(work,15,speed); work->motionSpeed=speed; MOTION_MODE(work,15,work->billboardMode);
    }
        /* fall through */
    case 1:
        if (work) { restartMotion(work,15); work->ticksRemaining=pauseTicks(work,15); }
        task->unk19[0]=2;
        /* fall through */
    case 2:
        if (scptTskUpdateActor(work)) break;
        DECREMENT(work);
        if (work->ticksRemaining<=0) task->unk19[0]=(0.000030517578f*rand()<0.5f) ? 3:1;
        break;
    case 3:
        if (scptTskUpdateActor(work)) break;
        actorDrawAndStepSequenceMotion(work);
        if (work->motionWrapped==1) task->unk19[0]=1;
        break;
    case 4: case 255:
        scptTskReleaseActor(work); releaseNode(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 5: actorDrawStaticModel(work); break;
    case 254: break;
    }
}

/* NON_MATCHING: pchangemot - node setup, projected sort and temporary render-state lifetimes differ. */
void pchangemot(UnkTask *task)
{
    Work *work;
    TileSize range;
    if (!task) return;
    work=task->unk24;
    if (!work) return;
    switch (task->unk19[0]) {
    case 0: {
        TextureList *previous=work->textureList;
        s32 initialized=0;
        u32 mode;
        f32 speed;
        NODE_RENDER(work,work->textureList); SHOW_WORK(work);
        if (work && previous) {
            SETUP_NODE(work,range,14,10,11,unk2C,unk30,12,unk34,13,unk38,previous,initialized);
        }
        task->unk19[0]=initialized==1 ? 1:3; scptTskInit(task);
        if (task->unk19[0]==3) break;
        READ_OPTION(work,14,12,unk34,mode); if (mode==0) mldSetLinkedActorDrawMode(work,3); else mldSetLinkedActorDrawMode(work,4);
        work->secondaryMotion=fldActorGetRecordMotion(work,1); READ_SPEED(work,14,speed); work->motionSpeed=speed;
        MOTION_MODE(work,14,work->billboardMode);
    }
        /* fall through */
    case 1: {
        s32 order;
        u32 flags,mode;
        if (scptTskUpdateActor(work)) break;
        fldEnvUpdateActorVisibility(work);
        order=PARAM(work)->count>3 ? PARAM(work)->sortOrder:0;
        if (order==0) {
            Vec transformed;
            njCalcPoint(0,&work->position,&transformed); task->unk20=-100.0f+transformed.z;
            if (task->unk20> -32.0f) task->unk20=-32.0f;
        } else if (order>=256) task->unk20=-240.0f-(order-256);
        else if (order>0) task->unk20=fldObjectFixedSortDepth[0];
        flags=PARAM(work)->count>4 ? PARAM(work)->renderFlags:0;
        if (!(flags&8)) fn_80296EEC(1,3,0);
        READ_OPTION(work,14,12,unk34,mode);
        if (mode==0) actorDrawAndStepMotion(work); else actorDrawAndStepSequenceMotion(work);
        flags=PARAM(work)->count>4 ? PARAM(work)->renderFlags:0;
        if (!(flags&8)) fn_80296EEC(1,3,1);
        break;
    }
    case 2: case 255:
        scptTskReleaseActor(work); releaseNode(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 3: actorDrawStaticModel(work); break;
    }
}

s32 fldObjectInitTextureSequence(Work *work,TileSize *tileSize,u32 count,u32 delay,u32 *stream,TextureList *modelTextures)
{
    if (work && stream && modelTextures && count) {
        if (!work->textureBinding) {
            if (tileSize && tileSize->width==0 && tileSize->height==0) tileSize=0;
            work->textureBinding=texAnimCacheAcquireBinding(&lbl_803474EC,work->model,modelTextures,work->textureList,tileSize);
            if (!work->textureBinding) { releaseNode(work); return 0; }
        }
        if (!work->sequence) {
            work->sequence=animAllocFrameSequence();
            if (!work->sequence) { releaseNode(work); return 0; }
        }
        if (!work->sequence->table) {
            work->sequence->table=stream;
            if (!work->sequence->table) { releaseNode(work); return 0; }
            work->sequence->count=count; work->sequence->delay=delay;
            actorSequenceStart(work,1); return 1;
        }
    }
    return 0;
}

void onepic(UnkTask *task)
{
    Work *work=task->unk24;
    switch (task->unk19[0]) {
    case 0:
        SHOW_WORK(work); work->billboardMode=3; fldActorSetCameraPreset(0,work); work->cameraPriority=5;
        scptTskInit(task); mldSetLinkedActorDrawMode(work,2); task->unk19[0]=1;
        /* fall through */
    case 1:
        if (!scptTskUpdateActor(work)) { fldEnvUpdateActorVisibility(work); actorDrawMotion(work); }
        break;
    case 3: case 255: scptTskReleaseActor(work); HIDE_WORK(work); mapReleaseTaskRecordAndCollider(task); break;
    case 254: break;
    }
}

__declspec(section ".sdata2") const f32 fldObjectFixedSortDepth[2]={-200.0f,0.0f};
