#include "game/battle/b_effect_particles.h"

/* [V] Widths, offsets, state fallthroughs and call order follow the GEAE8P
 * reference. [I] Offset accessors leave the incomplete engine layouts unnamed. */
/* The unit remains partial. Its owned scalar values and state are defined
 * below; compiler-generated conversion biases add another 16 literal bytes. */
#define B(p,n) (*(u8 *)((u8 *)(p)+(n)))
#define H(p,n) (*(s16 *)((u8 *)(p)+(n)))
#define UH(p,n) (*(u16 *)((u8 *)(p)+(n)))
#define W(p,n) (*(u32 *)((u8 *)(p)+(n)))
#define I(p,n) (*(s32 *)((u8 *)(p)+(n)))
#define F(p,n) (*(f32 *)((u8 *)(p)+(n)))
#define P(p,n) (*(void **)((u8 *)(p)+(n)))
#define T(p,n) (*(UnkTask **)((u8 *)(p)+(n)))
#define A(p,n) ((u8 *)(p)+(n))
#define STATE(t) ((t)->unk19[0])

typedef struct bEffectCopyWords4C { u32 words[0x4C/4]; } bEffectCopyWords4C;
typedef struct bEffectCopyWords1F0 { u32 words[0x1F0/4]; } bEffectCopyWords1F0;
typedef struct bEffectCopyWords10 { u32 words[4]; } bEffectCopyWords10;
#define COPY4C(dst,src) (*(bEffectCopyWords4C *)(dst)=*(const bEffectCopyWords4C *)(src))
#define COPY1F0(dst,src) (*(bEffectCopyWords1F0 *)(dst)=*(const bEffectCopyWords1F0 *)(src))
#define COPY10(dst,src) (*(bEffectCopyWords10 *)(dst)=*(const bEffectCopyWords10 *)(src))

extern u8 lbl_8030A10C[];
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern s32 rand(void);
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
extern void njUnitMatrix(void *);
extern void njTranslateV(void *, const void *);
extern void njRotateY(void *, void *);
extern void bAddGetMotMat(void *, void *, u16, s32);
extern void bDelGetMotMatByNodeIndex(void *, void *, u16);
extern void bActorGetModelNodeWorldPosition(UnkTask *, void *);
extern void bActorGetTargetWorldPosition(UnkTask *, void *);
extern UnkTask *bEffectCreateCountedTask(UnkTaskCallback);
extern s32 memAllocFilled(void *, u32, u8);
extern s32 bRetainMldFileId(s32);
extern s32 bFreeMldFileId(s32);
extern s32 bEffectCheckRestoreAbort(void *, u8 *);
extern void drawStateInitDefault(void *);
extern s32 drawStatePush(void *);
extern void drawStatePop(s32);
extern void bCameraGetPosition(void *);
extern void calcRotatedRingPoint(void *, void *, f32, f32, f32);
extern void vecCopy(const void *, void *);
extern void transformPointByMatrix(const void *, void *, void *);
extern void spriteDrawFacingQuad(void *, s16, void *, s8);
extern void vecBetweenPoints(const void *, const void *, void *);
extern void vecNormalizeInPlace(void *);
extern s32 getGroundHeight(void *, f32, f32);
extern void spriteDrawObjectQuad(s32, void *, s16, void *, s16, s8, f32);
extern void vecAnglesFromPoints(void *, const void *, const void *);
extern s32 mldGetRecordMotion(void *, void *, s32, s16);
extern void nodeFindLastModelNode(void *, void *);
extern void modelSetTextureWrapFlags(void *, s32);
extern void bActorCalcSceneLineNodeOffsetPosition(void *, void *, UnkTask *);
extern void taskLocalToWorldPoint(void *, void *, UnkTask *);
extern void modelScrollStripUv(void *, void *, s32);
extern s32 drawGetObjectFlags(void);
extern void drawSetObjectFlags(s32);
extern void fn_80299040(void *);
extern void drawTransformedObjectMotionShape(void *, s16, void *, void *, void *, f32);
extern void drawTransformedObjectMotion(void *, s16, void *, void *, f32);
extern void bEffectSpawnAttachedModelCopy(UnkTask *);

/* [V] Complete owned scalar pool, including its two alignment words. */
#pragma explicit_zero_data on
__declspec(section ".sdata2") f32 bEffectZero = 0.0f;
__declspec(section ".sdata2") f32 bEffectRandomUnitScale = 0.000030517578125f;
__declspec(section ".sdata2") f32 bEffectSmokeMinRandomScale = 0.8f;
__declspec(section ".sdata2") f32 bEffectFullTurnDegrees = 360.0f;
__declspec(section ".sdata2") f32 bEffectNegativeOne = -1.0f;
__declspec(section ".sdata2") f64 lbl_80348650 = 4503601774854144.0;
__declspec(section ".sdata2") f32 bEffectOne = 1.0f;
__declspec(section ".sdata2") f32 bEffectAngleUnitsPerDegree = 182.04445f;
__declspec(section ".sdata2") f32 bEffectHalf = 0.5f;
__declspec(section ".sdata2") f64 bEffectFullTurnDegreesDouble = 360.0;
__declspec(section ".sdata2") f64 bEffectAngleUnitsPerTurnDouble = 65536.0;
__declspec(section ".sdata2") f64 lbl_80348678 = 4503599627370496.0;
__declspec(section ".sdata2") f32 bEffectAlphaByteMax = 255.0f;
__declspec(section ".sdata2") f32 bEffectFragmentSpinVelocityScale = 10.0f;
__declspec(section ".sdata2") f32 bEffectNegativeAlphaByteMax = -255.0f;
__declspec(section ".sdata2") f32 bEffectUpCircleTiltDegrees = 0.01f;

u32 bEffectSavedObjectFlags[2];

void bEffectApplyDrawState(void *drawState, u32 flags, u8 *drawMode, f32 alphaOffset)
{
    u32 initialFlags=W(drawState,0);
    f32 zero=bEffectZero;
    W(drawState,0) = initialFlags | 0x800;
    F(drawState,0xC) = alphaOffset;
    if (zero != alphaOffset) W(drawState,8) = 0x800;
    W(drawState,4) &= ~0x200;
    W(drawState,0) &= ~0x100;
    if (flags & 0x800000) { *drawMode = 2; W(drawState,8) |= 0x300; }
    if (flags & 0x1000000) {
        W(drawState,4) &= ~0x700;
        W(drawState,8) = 0x4000;
        *drawMode = 2;
    }
    if (flags & 0x20000000) W(drawState,8) |= 0x800;
}

void bEffectFreePlacementMatrix(u32 flags, UnkTask *owner, s16 nodeIndex, void **placementMatrix)
{
    if (*placementMatrix != 0) {
        switch (flags & 15) {
        case 0: case 4: case 5: break;
        default: bDelGetMotMatByNodeIndex(*placementMatrix, P(P(owner->unk24,0x4C),0x154), (u16)nodeIndex); break;
        }
        memFree(*placementMatrix);
    }
}

void bEffectCreatePlacementMatrix(u32 flags, UnkTask *owner, s16 nodeIndex, void **placementMatrix)
{
    switch (flags & 15) {
    case 0:
        if (!(flags & 0x4000000)) {
            f32 translation[3];
            translation[0] = F(owner->unk24,0x1C); translation[1] = F(owner->unk24,0x20); translation[2] = F(owner->unk24,0x24);
            *placementMatrix = fn_801E1C7C(0x40);
            njUnitMatrix(*placementMatrix);
            njTranslateV(*placementMatrix,translation);
            njRotateY(*placementMatrix,P(owner->unk24,0x2C));
        }
        break;
    case 2:
        *placementMatrix = fn_801E1C7C(0x40);
        bAddGetMotMat(*placementMatrix,P(P(owner->unk24,0x4C),0x154),(u16)nodeIndex,0);
        break;
    case 4: {
        f32 nodePosition[3],translation[3];
        bActorGetModelNodeWorldPosition(owner,nodePosition);
        translation[0]=nodePosition[0]; translation[1]=nodePosition[1]; translation[2]=nodePosition[2];
        *placementMatrix=fn_801E1C7C(0x40); njUnitMatrix(*placementMatrix); njTranslateV(*placementMatrix,translation);
        njRotateY(*placementMatrix,P(owner->unk24,0x2C));
        break;
    }
    case 5: {
        f32 nodePosition[3],translation[3];
        bActorGetModelNodeWorldPosition(owner,nodePosition);
        translation[0]=nodePosition[0]; translation[1]=F(owner->unk24,0x20); translation[2]=nodePosition[2];
        *placementMatrix=fn_801E1C7C(0x40); njUnitMatrix(*placementMatrix); njTranslateV(*placementMatrix,translation);
        njRotateY(*placementMatrix,P(owner->unk24,0x2C));
        break;
    }
    }
}

void bEffectFreeNodeMatrix(void *modelRoot, s16 nodeIndex, void **nodeMatrix)
{
    if (*nodeMatrix != 0) {
        bDelGetMotMatByNodeIndex(*nodeMatrix,modelRoot,(u16)nodeIndex);
        memFree(*nodeMatrix);
    }
}

void bEffectAllocNodeMatrix(void *modelRoot, s16 nodeIndex, void **nodeMatrix)
{
    *nodeMatrix=fn_801E1C7C(0x40);
    bAddGetMotMat(*nodeMatrix,modelRoot,(u16)nodeIndex,0);
}

/* NON_MATCHING: animLookupFrameIndex - Halfword lifetime and remainder scheduling differ after 23 declaration, width and loop probes; 30000 synthetic reference/compiled cases agree. */
s16 animLookupFrameIndex(s16 elapsedFrames, bEffectFrameDuration *table, s16 loopFirst, s16 loopLast)
{
    bEffectFrameDuration *entry;
    s16 duration, entryIndex, totalDuration, loopDuration, loopElapsed, accumulatedDuration;
    if (table[0].duration == 0 ||
        (table[1].duration == 0 && table[0].duration == 1 && table[0].frameIndex == 0)) return -1;
    entry=table; entryIndex=0; totalDuration=0; loopDuration=0;
    while ((duration=entry->duration) != 0 && entryIndex < 0x40) {
        totalDuration += duration;
        if (totalDuration > elapsedFrames) return table[entryIndex].frameIndex;
        if (entryIndex >= loopFirst && entryIndex <= loopLast) loopDuration += duration;
        ++entry; ++entryIndex;
    }
    if (loopFirst >= loopLast) return table[entryIndex-1].frameIndex;
    loopElapsed = (s16)(elapsedFrames-totalDuration) % loopDuration;
    accumulatedDuration=0; entry=&table[loopFirst];
    while ((duration=entry->duration) != 0 && loopFirst <= loopLast) {
        accumulatedDuration += duration;
        if (accumulatedDuration > loopElapsed) return table[loopFirst].frameIndex;
        ++entry; ++loopFirst;
    }
    return -1;
}

static inline void finish(UnkTask *task)
{
    task->unk18 |= 0x40;
    W(lbl_8030A10C,0x1C4)--;
}
#define start(task,id) do { \
    bRetainMldFileId(id); STATE(task)=1; \
    W((task)->unk24,0x50)=(id); I((task)->unk24,0x54)=-1; \
} while (0)
static inline s8 mode(u32 flags)
{
    if (flags & 0x80) return 1;
    if (flags & 0x40) return 2;
    if (flags & 0x10) return 3;
    return 0;
}
static inline void add3(void *dst, const void *src)
{
    F(dst,0)+=F(src,0); F(dst,4)+=F(src,4); F(dst,8)+=F(src,8);
}
static inline void angles(void *dst, const void *src)
{
    I(dst,0)=(s32)(bEffectAngleUnitsPerDegree*F(src,0));
    I(dst,4)=(s32)(bEffectAngleUnitsPerDegree*F(src,4));
    I(dst,8)=(s32)(bEffectAngleUnitsPerDegree*F(src,8));
}
static inline void tick(UnkTask *task, void *work, s32 counterOffset, void *request)
{
    H(work,counterOffset)++;
    bEffectCheckRestoreAbort(request,&STATE(task));
}

#pragma dont_inline on
/* NON_MATCHING: bEffectSpawnParticleTrail - Aggregate-copy and scalar-cache probes recover the copy loop, but the final constant-load schedule differs. */
void bEffectSpawnParticleTrail(void *sourceWork, s16 fadeDuration)
{
    UnkTask *task=bEffectCreateCountedTask(bEffectParticleTask);
    void *work;
    f32 one,zero;
    s32 fadeStep;
    memAllocFilled(&task->unk24,0x58,0);
    memAllocFilled(A(task->unk24,0x4C),0x1F0,0);
    work=P(task->unk24,0x4C);
    COPY1F0(work,sourceWork);
    fadeStep=255/fadeDuration;
    H(work,0)=0; zero=bEffectZero;
    H(work,2)=0; one=bEffectOne;
    W(work,0x40)&=~0x8000000;
    H(work,4)=0; B(work,0x49)=fadeStep;
    F(work,0x14)=zero; F(work,0x18)=zero; F(work,0x1C)=zero;
    F(work,0x30)=one; F(work,0x2C)=zero;
}
#pragma dont_inline reset

/* NON_MATCHING: bEffectSmokeRingTask - Sprite workspace, ring-loop and scalar-load scheduling differ after helper, inline, scheduling and FP-contraction probes; fade and deferred cleanup paths were reviewed. */
void bEffectSmokeRingTask(UnkTask *task)
{
    void *resource=task->unk24, *work=P(resource,0x4C);
    u32 drawState[10]; u8 sprite[0x50]; f32 ringPoint[3]; s16 spriteIndex;
    switch (STATE(task)) {
    case 0: start(task,I(work,0x30));
    case 1:
        if (H(work,4) >= H(work,0)) {
            STATE(task)=2; B(work,0x14)=255; B(work,0x15)=255/H(work,0x40);
            bEffectCreatePlacementMatrix(W(work,0x38),T(work,8),H(work,0x50),(void **)A(work,0xC));
            angles(A(work,0x1C),A(work,0x74));
        }
        break;
    case 2:
        if (H(work,2)>=0 && H(work,4)>=H(work,2)) STATE(task)=250;
        else {
            if (H(work,4)>=H(work,2)-H(work,0x40)) {
                if (B(work,0x14)>=B(work,0x15)) B(work,0x14)-=B(work,0x15);
                else { B(work,0x14)=0; STATE(task)=250; }
            }
            drawStateInitDefault(drawState);
            if (W(work,0x38)&0x20000000) { drawState[7]=8; drawState[8]=10; }
            if (drawStatePush(drawState)) {
                memset(sprite,0,0x50);
                H(work,0x16)=animLookupFrameIndex(H(work,6),(bEffectFrameDuration *)A(work,0x80),H(work,0x180),H(work,0x182));
                W(sprite,0x38)=0; F(sprite,0x28)=F(sprite,0x2C)=F(work,0x64);
                W(sprite,0x4C)=W(resource,8); H(sprite,0x34)=H(work,0x16);
                bCameraGetPosition(A(sprite,0x10));
                memset(A(sprite,0x3C),255,16);
                B(sprite,0x3C)=B(sprite,0x40)=B(sprite,0x44)=B(sprite,0x48)=B(work,0x14);
                for (spriteIndex=0; spriteIndex<H(work,0x56); ++spriteIndex) {
                    calcRotatedRingPoint(ringPoint,A(work,0x1C),(f32)spriteIndex*(bEffectFullTurnDegrees/(f32)H(work,0x56))+F(work,0x10),F(work,0x6C),F(work,0x18));
                    add3(ringPoint,A(work,0x44));
                    switch (W(work,0x38)&15) {
                    case 1: vecCopy(ringPoint,A(sprite,4)); break;
                    default: transformPointByMatrix(ringPoint,A(sprite,4),P(work,0xC)); break;
                    }
                    spriteDrawFacingQuad(sprite,0,0,mode(W(work,0x38)));
                }
                F(work,0x18)+=F(work,0x58); F(work,0x58)+=F(work,0x60);
                F(work,0x6C)+=F(work,0x70); F(work,0x64)+=F(work,0x68);
                drawStatePop(0);
            }
            F(work,0x10)+=F(work,0x5C);
        }
        H(work,6)++;
        break;
    case 249: case 250:
        bFreeMldFileId(I(work,0x30));
        bEffectFreePlacementMatrix(W(work,0x38),T(work,8),H(work,0x50),(void **)A(work,0xC));
        memFree(work); finish(task); return;
    }
    tick(task,work,4,A(work,0x28));
}

/* NON_MATCHING: bEffectTargetSpriteEmitterTask - Aggregate-copy and helper-expansion probes leave different emitter temporaries and register allocation; spawn cadence and shortened child lifetimes were reviewed. */
void bEffectTargetSpriteEmitterTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C),*parameters=P(work,0x34),*childWork;
    UnkTask *childTask; f32 origin[3],target[3],direction[3];
    switch (STATE(task)) {
    case 0: start(task,I(parameters,8));
    case 1:
        if (H(work,0)>=H(parameters,0x14)) {
            STATE(task)=3;
            bEffectCreatePlacementMatrix(W(parameters,0x10),T(work,8),H(parameters,0x1E),(void **)A(work,4));
            H(work,0x30)=H(parameters,0x18);
        }
        break;
    case 3:
        if (H(work,0)>=H(parameters,0x16)+H(parameters,0x18)) STATE(task)=250;
        else if (H(work,2)%H(parameters,0x44)==0) {
            transformPointByMatrix(A(parameters,0x20),origin,P(work,4)); bActorGetTargetWorldPosition(T(work,8),target);
            vecBetweenPoints(origin,target,direction); vecNormalizeInPlace(direction);
            childTask=bEffectCreateCountedTask(bEffectTargetSpriteParticleTask); memAllocFilled(&childTask->unk24,0x58,0);
            childWork=childTask->unk24; COPY4C(childWork,resource);
            memAllocFilled(A(childWork,0x4C),0x38,0); childWork=P(childWork,0x4C);
            P(childWork,8)=P(work,8); P(childWork,0x34)=P(work,0x34);
            vecCopy(origin,A(childWork,0x18));
            F(childWork,0x24)=direction[0]*F(parameters,0x2C);
            F(childWork,0x28)=direction[1]*F(parameters,0x2C);
            F(childWork,0x2C)=direction[2]*F(parameters,0x2C);
            H(childWork,0x30)=H(work,0x30);
            if (H(work,0)>=H(parameters,0x16)) {
                H(work,0x30)-=H(parameters,0x44);
                if (H(work,0x30)<0) STATE(task)=250;
            }
        }
        H(work,2)++; break;
    case 249: case 250:
        bFreeMldFileId(I(parameters,8)); bEffectFreePlacementMatrix(W(parameters,0x10),T(work,8),H(parameters,0x1E),(void **)A(work,4));
        memFree(work); finish(task); return;
    }
    tick(task,work,0,parameters);
}

/* NON_MATCHING: bEffectTargetSpriteParticleTask - Fade, terrain-contact and random-drift temporaries differ after inline and scalar-pool probes; both active states and terminal fades were reviewed. */
void bEffectTargetSpriteParticleTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C),*parameters=P(work,0x34);
    f32 groundHeight; s32 spriteFlag;
    switch (STATE(task)) {
    case 0: start(task,I(parameters,8));
    case 1:
        F(work,0xC)=H(parameters,0x1A)!=0 ? bEffectNegativeOne : bEffectZero;
        F(work,0x14)=F(parameters,0x3C);
        if (H(parameters,0x40)>=H(parameters,0x42)) H(parameters,0x42)=H(parameters,0x16);
        STATE(task)=3;
    case 3: case 4:
        if (F(work,0xC)<bEffectZero && H(work,0)<H(work,0x30)) {
            F(work,0xC)+=bEffectOne/(f32)H(parameters,0x1A);
            if (F(work,0xC)>bEffectZero) F(work,0xC)=bEffectZero;
        }
        if (H(work,0)>=H(work,0x30)) {
            if (H(parameters,0x1C)!=0) {
                F(work,0xC)-=bEffectOne/(f32)H(parameters,0x1C);
                if (F(work,0xC)<=bEffectNegativeOne) { F(work,0xC)=bEffectNegativeOne; STATE(task)=250; }
            } else STATE(task)=250;
        }
        vecCopy(A(work,0x18),A(resource,0x1C));
        if (F(work,0x14)<F(parameters,0x38) && H(work,0)>=H(parameters,0x34)) F(work,0x14)+=F(parameters,0x30);
        H(work,0x10)=animLookupFrameIndex(H(work,2),(bEffectFrameDuration *)A(parameters,0x46),H(parameters,0x146),H(parameters,0x148));
        spriteFlag=0; if (W(parameters,0x10)&0x20000000) spriteFlag=1;
        if (H(work,0x10)<0) H(work,0x10)=0;
        F(resource,0x34)=F(work,0x14);
        spriteDrawObjectQuad(spriteFlag,resource,H(work,0x10),0,0,mode(W(parameters,0x10)),F(work,0xC));
        if (H(work,0)>=H(parameters,0x40) && H(work,0)<H(parameters,0x42)) add3(A(work,0x18),A(work,0x24));
        switch (STATE(task)) {
        case 3:
            getGroundHeight(&groundHeight,F(resource,0x1C),F(resource,0x24));
            if (F(resource,0x20)<groundHeight) {
                F(resource,0x20)=F(work,0x14);
                F(work,0x24)=bEffectHalf*(bEffectRandomUnitScale*(f32)rand());
                if (rand()%2) F(work,0x24)*=bEffectNegativeOne;
                F(work,0x2C)=bEffectHalf*(bEffectRandomUnitScale*(f32)rand());
                if (rand()%2) F(work,0x2C)*=bEffectNegativeOne;
                F(work,0x28)=bEffectZero; STATE(task)=4;
            }
            break;
        }
        H(work,2)++; break;
    case 249: case 250:
        bFreeMldFileId(I(parameters,8)); memFree(work); finish(task); return;
    }
    tick(task,work,0,parameters);
}

/* NON_MATCHING: bEffectTargetModelEmitterTask - Aggregate-copy and angle-conversion probes retain different child-initialization scheduling and pool relocations; first-child-only material fields are preserved. */
void bEffectTargetModelEmitterTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C),*childWork;
    UnkTask *childTask; f32 origin[3],target[3],direction[3]; s32 targetAngles[3];
    switch (STATE(task)) {
    case 0: start(task,I(work,0x18));
    case 1:
        if (H(work,0)>=H(work,0x24)) {
            STATE(task)=3; bEffectCreatePlacementMatrix(W(work,0x20),T(work,8),H(work,0x2E),(void **)A(work,0xC));
        }
        break;
    case 3:
        if (H(work,0)>=H(work,0x26)) STATE(task)=250;
        else if (H(work,2)%H(work,0x84)==0) {
            transformPointByMatrix(A(work,0x30),origin,P(work,0xC)); bActorGetTargetWorldPosition(T(work,8),target);
            vecAnglesFromPoints(targetAngles,target,origin); vecBetweenPoints(origin,target,direction); vecNormalizeInPlace(direction);
            childTask=bEffectCreateCountedTask(bEffectFadeModelTask); memAllocFilled(&childTask->unk24,0x58,0);
            childWork=childTask->unk24; COPY4C(childWork,resource); memAllocFilled(A(childWork,0x4C),0xAC,0); childWork=P(childWork,0x4C);
            P(childWork,4)=P(work,8); COPY10(A(childWork,0x1C),A(work,0x10));
            W(childWork,0x2C)=W(work,0x20); W(childWork,0x2C)&=~15; W(childWork,0x2C)|=1;
            H(childWork,0x32)=H(work,0x28); H(childWork,0x36)=H(work,0x2A); H(childWork,0x38)=H(work,0x2C); H(childWork,0x3A)=H(work,0x2E);
            vecCopy(origin,A(childWork,0x3C));
            F(childWork,0x48)=(f32)(bEffectFullTurnDegreesDouble*(f64)(targetAngles[0]&65535)/bEffectAngleUnitsPerTurnDouble);
            F(childWork,0x4C)=(f32)(bEffectFullTurnDegreesDouble*(f64)(targetAngles[1]&65535)/bEffectAngleUnitsPerTurnDouble);
            F(childWork,0x50)=(f32)(bEffectFullTurnDegreesDouble*(f64)(targetAngles[2]&65535)/bEffectAngleUnitsPerTurnDouble);
            F(childWork,0x54)=direction[0]*F(work,0x48); F(childWork,0x58)=direction[1]*F(work,0x48); F(childWork,0x5C)=direction[2]*F(work,0x48);
            vecCopy(A(work,0x4C),A(childWork,0x60)); vecCopy(A(work,0x58),A(childWork,0x6C));
            H(childWork,0x78)=H(work,0x64); H(childWork,0x7A)=H(work,0x66); vecCopy(A(work,0x68),A(childWork,0x7C));
            if (H(work,2)==0) { H(childWork,0x98)=H(work,0x74); H(childWork,0x9A)=H(work,0x76); }
            F(childWork,0x9C)=F(work,0x78); H(childWork,0xA0)=H(work,0x7C); H(childWork,0xA2)=H(work,0x7E);
            H(childWork,0xA4)=H(work,0x80); H(childWork,0xA6)=H(work,0x82); H(childWork,0xA8)=H(work,0x86); H(childWork,0xAA)=H(work,0x88);
        }
        H(work,2)++; break;
    case 249: case 250:
        bFreeMldFileId(I(work,0x18)); bEffectFreePlacementMatrix(W(work,0x20),T(work,8),H(work,0x2E),(void **)A(work,0xC));
        memFree(work); finish(task); return;
    }
    tick(task,work,0,A(work,0x10));
}

/* NON_MATCHING: bEffectFadeModelTask - Matrix, scale and model-draw temporaries differ after helper-expansion, pool and compiler probes; paired global-state save/restore and both cleanup registrations were reviewed. */
void bEffectFadeModelTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C),*shapeMotion;
    u32 drawState[10]; u8 savedDrawMode; s16 uvStep[2]; f32 lastMotionFrame; s32 scaleOffset;
    switch (STATE(task)) {
    case 0: start(task,I(work,0x24));
    case 1:
        if (H(work,0)<H(work,0x30)) break;
        STATE(task)=3; bEffectCreatePlacementMatrix(W(work,0x2C),T(work,4),H(work,0x3A),(void **)A(work,8));
        if (W(work,0x2C)&0x8000) bEffectAllocNodeMatrix(P(resource,0),0,(void **)A(work,0xC));
        angles(A(resource,0x28),A(work,0x48));
        if (H(work,0)>=H(work,0x34) && H(work,0x36)!=0) F(work,0x10)=bEffectNegativeOne+bEffectOne/(f32)H(work,0x36);
        else F(work,0x10)=bEffectNegativeOne;
        vecCopy(A(work,0x7C),A(resource,0x34));
        mldGetRecordMotion(P(P(resource,0x10),8),A(resource,0xC),0,H(resource,0x16));
        if (H(work,0x98)!=0 || H(work,0x9A)!=0) {
            nodeFindLastModelNode(P(resource,0),A(work,0x18)); modelSetTextureWrapFlags(P(resource,0),0);
        }
        if (H(work,0xA4)>=H(work,0xA6)) H(work,0xA6)=H(work,0x32);
        break;
    case 3:
        if (H(work,0)>=H(work,0x34) && F(work,0x10)<bEffectZero && H(work,0)<H(work,0x32)) {
            F(work,0x10)+=bEffectOne/(f32)H(work,0x36); if (F(work,0x10)>bEffectZero) F(work,0x10)=bEffectZero;
        }
        if (H(work,0)>=H(work,0x32) && H(work,0x30)<H(work,0x32)) {
            if (H(work,0x38)!=0) {
                F(work,0x10)-=bEffectOne/(f32)H(work,0x38);
                if (F(work,0x10)<=bEffectNegativeOne) { F(work,0x10)=bEffectNegativeOne; STATE(task)=250; }
            } else STATE(task)=250;
        }
        if (P(work,8)==0) {
            switch (W(work,0x2C)&15) {
            case 0: taskLocalToWorldPoint(A(work,0x3C),A(resource,0x1C),T(work,4)); break;
            case 1: vecCopy(A(work,0x3C),A(resource,0x1C)); break;
            case 3: bActorCalcSceneLineNodeOffsetPosition(A(work,0x3C),A(resource,0x1C),T(work,4)); break;
            }
        } else vecCopy(A(work,0x3C),A(resource,0x1C));
        if ((W(work,0x2C)&15)!=3 && H(work,0)>=H(work,0xA4) && H(work,0)<H(work,0xA6)) add3(A(work,0x3C),A(work,0x54));
        if (H(work,0xA0)==H(work,0xA2) || (H(work,0xA2)>H(work,0) && H(work,0xA0)<=H(work,0))) {
            I(resource,0x28)+=(s32)(bEffectAngleUnitsPerDegree*F(work,0x60));
            I(resource,0x2C)+=(s32)(bEffectAngleUnitsPerDegree*F(work,0x64));
            I(resource,0x30)+=(s32)(bEffectAngleUnitsPerDegree*F(work,0x68));
        }
        if (H(work,0x7A)>0 && H(work,0)>=H(work,0x78)) { add3(A(resource,0x34),A(work,0x6C)); H(work,0x7A)--; }
        if (H(work,0x96)>0 && H(work,0)>=H(work,0x94)) { add3(A(resource,0x34),A(work,0x88)); H(work,0x96)--; }
        for (scaleOffset=0x34;scaleOffset<=0x3C;scaleOffset+=4) if (F(resource,scaleOffset)<bEffectZero) F(resource,scaleOffset)=bEffectZero;
        if (P(resource,0xC)!=0) {
            F(work,0x14)+=F(work,0x9C); lastMotionFrame=(f32)W(P(resource,0xC),4)-bEffectOne;
            if (F(work,0x14)>=lastMotionFrame) F(work,0x14)=(W(work,0x2C)&0x8000000) ? lastMotionFrame : bEffectZero;
        }
        if (H(work,0x98)!=0 || H(work,0x9A)!=0) {
            uvStep[0]=H(work,0x98); uvStep[1]=H(work,0x9A); modelScrollStripUv(P(work,0x18),uvStep,0);
        }
        if (I(resource,0x50)>0x195DC && I(resource,0x50)<0x195FA) {
            bEffectSavedObjectFlags[0]=drawGetObjectFlags(); drawSetObjectFlags(0x1000000);
        }
        drawStateInitDefault(drawState); savedDrawMode=B(resource,0x44);
        bEffectApplyDrawState(drawState,W(work,0x2C),A(resource,0x44),F(work,0x10));
        if (drawStatePush(drawState)) {
            fn_80299040(P(resource,8)); shapeMotion=0;
            mldGetRecordMotion(P(P(resource,0x10),8),&shapeMotion,1,H(resource,0x16));
            if (shapeMotion) drawTransformedObjectMotionShape(resource,-1,P(work,8),P(resource,0xC),shapeMotion,F(work,0x14));
            else drawTransformedObjectMotion(resource,-1,P(work,8),P(resource,0xC),F(work,0x14));
            drawStatePop(0);
        }
        B(resource,0x44)=savedDrawMode;
        if (H(work,0xA8)!=0 && H(work,2)%H(work,0xA8)==0) bEffectSpawnAttachedModelCopy(task);
        if (I(resource,0x50)>0x195DC && I(resource,0x50)<0x195FA) drawSetObjectFlags(bEffectSavedObjectFlags[0]);
        H(work,2)++; break;
    case 249: case 250:
        bFreeMldFileId(I(work,0x24)); bEffectFreePlacementMatrix(W(work,0x2C),T(work,4),H(work,0x3A),(void **)A(work,8));
        bEffectFreeNodeMatrix(P(resource,0),0,(void **)A(work,0xC));
        memFree(work); finish(task); return;
    }
    tick(task,work,0,A(work,0x1C));
}

extern void bActorLocalToNodeWorldPoint(void *, void *, UnkTask *);
extern void bActorLocalToNodeWorldPointXZ(void *, void *, UnkTask *);
extern void calcArcPointBetweenPoints(void *, const void *, const void *, f32, f32);
extern UnkTask *bActorGetTargetTask(UnkTask *);
extern void bActorGetOriginalActionKey(UnkTask *, void *, void *);
extern void bActorApplyActionWithTemporaryKey(UnkTask *, s16, s16, s32);
extern void bActorFlushPendingActionCompletion(void *);

/* NON_MATCHING: bEffectSmokeBurstTask - Cached parameter and aggregate-copy probes leave different random-value lifetimes and scheduling; RNG order, nested spawn counts and delayed termination are preserved. */
void bEffectSmokeBurstTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C),*parameters=P(work,0x8C),*childWork;
    UnkTask *childTask; s16 burstIndex,particleIndex,spawnDelay; u8 spriteKind;
    f32 horizontalOffset,verticalOffset,arcFraction,scaleMultiplier,arcAngle;
    switch (STATE(task)) {
    case 0:
        if (H(work,0)>=H(parameters,0x14)) {
            for (burstIndex=0;burstIndex<H(parameters,0x142);++burstIndex) {
                spawnDelay=H(parameters,0x16)!=0 ? rand()%H(parameters,0x16) : 0;
                horizontalOffset=F(parameters,0x14C)*(bEffectRandomUnitScale*(f32)rand());
                verticalOffset=F(parameters,0x150)*(bEffectRandomUnitScale*(f32)rand());
                arcFraction=bEffectRandomUnitScale*(f32)rand();
                scaleMultiplier=bEffectRandomUnitScale*(f32)rand();
                arcAngle=bEffectRandomUnitScale*(f32)rand();
                if (scaleMultiplier<bEffectSmokeMinRandomScale) scaleMultiplier=bEffectSmokeMinRandomScale;
                spriteKind=H(parameters,0x3C)==8 ? (u8)(rand()%4) : (u8)H(parameters,0x3C);
                arcAngle=bEffectFullTurnDegrees*arcAngle;
                for (particleIndex=0;particleIndex<H(parameters,0x1C);++particleIndex) {
                    childTask=bEffectCreateCountedTask(bEffectSmokeBurstParticleTask); memAllocFilled(&childTask->unk24,0x58,0);
                    childWork=childTask->unk24; COPY4C(childWork,resource); memAllocFilled(A(childWork,0x4C),0x48,0); childWork=P(childWork,0x4C);
                    P(childWork,0x20)=P(work,0x8C); P(childWork,4)=P(work,4);
                    H(childWork,0x26)=spawnDelay+H(parameters,0x1E)*particleIndex;
                    H(childWork,0x28)=spawnDelay+(H(parameters,0x18)-H(parameters,0x14))+H(parameters,0x1E)*particleIndex;
                    F(childWork,0x2C)=F(parameters,0x144)+horizontalOffset; F(childWork,0x30)=F(parameters,0x148)+verticalOffset;
                    F(childWork,0x10)=F(parameters,0x154)-F(parameters,0x158);
                    if (F(childWork,0x10)<bEffectZero) F(childWork,0x10)*=bEffectNegativeOne;
                    F(childWork,0x10)*=arcFraction;
                    if (F(parameters,0x154)<F(parameters,0x158)) F(childWork,0x10)+=F(parameters,0x154);
                    else F(childWork,0x10)+=F(parameters,0x158);
                    F(childWork,0x14)=arcAngle; H(childWork,0x24)=spriteKind;
                    F(childWork,0x34)=F(parameters,0x30)*scaleMultiplier; F(childWork,0x38)=F(parameters,0x34)*scaleMultiplier; F(childWork,0x3C)=F(parameters,0x38)*scaleMultiplier;
                }
            }
            STATE(task)=250;
            return;
        }
        if (I(parameters,8)==0x19729) H(parameters,6)|=0x2000;
        break;
    case 249: case 250: memFree(work); finish(task); return;
    }
    tick(task,work,0,parameters);
}

/* NON_MATCHING: bEffectSmokeBurstParticleTask - Coordinate-switch and random-jitter temporaries differ after scalar-pool, inline and FP-contraction probes; cumulative sign changes and fade limits were reviewed. */
void bEffectSmokeBurstParticleTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C),*parameters=P(work,0x20);
    f32 arcStart[3],arcEnd[3],driftSign;
    switch (STATE(task)) {
    case 0: start(task,I(parameters,8));
    case 1:
        if (H(work,0)>=H(work,0x26)) {
            H(work,0x40)=H(parameters,0x15C); H(work,0x40)=255; B(work,0xC)=H(work,0x40);
            F(work,0x44)=F(parameters,0x28); B(work,0xD)=B(work,0xC)/H(parameters,0x1A);
            switch (W(parameters,0x10)&15) {
            case 1: vecCopy(A(parameters,0x160),arcStart); vecCopy(A(parameters,0x160),arcEnd); break;
            case 0: taskLocalToWorldPoint(A(parameters,0x160),arcStart,T(work,4)); taskLocalToWorldPoint(A(parameters,0x160),arcEnd,T(work,4)); break;
            case 4: bActorLocalToNodeWorldPoint(A(parameters,0x160),arcStart,T(work,4)); bActorLocalToNodeWorldPoint(A(parameters,0x160),arcEnd,T(work,4)); break;
            case 5: bActorLocalToNodeWorldPointXZ(A(parameters,0x160),arcStart,T(work,4)); bActorLocalToNodeWorldPointXZ(A(parameters,0x160),arcEnd,T(work,4)); break;
            }
            arcStart[2]-=F(work,0x2C); arcEnd[2]+=F(work,0x2C); arcStart[1]+=F(work,0x30); arcEnd[1]+=F(work,0x30);
            calcArcPointBetweenPoints(A(resource,0x1C),arcStart,arcEnd,F(work,0x10),F(work,0x14)); STATE(task)=3;
        }
        if (I(parameters,8)==0x19729) H(parameters,6)|=0x2000;
        break;
    case 3:
        if (H(work,0x28)>=0 && H(work,0)>=H(work,0x28)) STATE(task)=250;
        else {
            if (H(work,0)>=H(work,0x28)-H(parameters,0x1A)) {
                if (B(work,0xC)>=B(work,0xD)) B(work,0xC)-=B(work,0xD);
                else { B(work,0xC)=0; STATE(task)=250; }
            }
            F(work,0x34)+=F(work,0x3C); if (F(work,0x34)>=F(work,0x38)) F(work,0x34)=F(work,0x38);
            driftSign=bEffectOne;
            if (bEffectRandomUnitScale*(f32)rand()>=bEffectHalf) driftSign*=bEffectNegativeOne;
            F(resource,0x1C)=driftSign*(F(parameters,0x24)*(bEffectRandomUnitScale*(f32)rand()))+F(resource,0x1C);
            F(resource,0x20)+=F(work,0x44);
            if (bEffectRandomUnitScale*(f32)rand()>=bEffectHalf) driftSign*=bEffectNegativeOne;
            F(resource,0x24)=driftSign*(F(parameters,0x2C)*(bEffectRandomUnitScale*(f32)rand()))+F(resource,0x24);
            F(work,0x44)+=F(parameters,0x20);
            H(work,0x18)=animLookupFrameIndex(H(work,2),(bEffectFrameDuration *)A(parameters,0x3E),H(parameters,0x13E),H(parameters,0x140));
            if (H(work,0x18)<0) H(work,0x18)=0;
            F(resource,0x34)=F(work,0x34);
            spriteDrawObjectQuad((W(parameters,0x10)&0x20000000)!=0,resource,H(work,0x18),0,H(work,0x24),mode(W(parameters,0x10)),bEffectNegativeOne+(f32)B(work,0xC)/bEffectAlphaByteMax);
        }
        H(work,2)++; break;
    case 249: case 250: bFreeMldFileId(I(parameters,8)); memFree(work); finish(task); return;
    }
    tick(task,work,0,parameters);
}

static inline void wait_state(UnkTask *task,u8 resumeState)
{
    s32 taskState=STATE(task);
    if (taskState!=1) W(lbl_8030A10C,0x1CC)|=0x10;
    if ((W(lbl_8030A10C,0x1CC)&0x80) && !(W(lbl_8030A10C,0x1CC)&0x20)) {
        switch (STATE(task)) { case 1: STATE(task)=resumeState; break; }
    }
}

void bEffectSetCommandTask(UnkTask *task)
{
    void *work=task->unk24,*actorWork=P(T(work,8)->unk24,0x4C),*targetActorWork;
    s32 actionFlag=0;
    if (W(actorWork,0x50)&0x200000) {
        switch (STATE(task)) { case 3: break; case 0: STATE(task)=250; break; default: STATE(task)=4; break; }
    }
    switch (STATE(task)) {
    case 0:
        T(work,0xC)=bActorGetTargetTask(T(work,8)); STATE(task)=1;
        if (W(work,0x20)&0x20000000) W(actorWork,0xEC)|=0x80000;
        if (W(work,0x20)&0x10000000) W(actorWork,0xEC)|=0x40000;
        bActorGetOriginalActionKey(T(work,8),A(work,2),A(work,4)); H(work,6)=(s8)B(actorWork,4); break;
    case 1:
        if (H(work,0x24)!=0) { H(work,0x24)--; break; }
        STATE(task)=2;
    case 2:
        if (W(work,0x20)&0x20000000) {
            if (W(work,0x20)&0x400) actionFlag=1;
            W(actorWork,0xEC)|=0x80; B(actorWork,0x5A)=H(work,6);
            bActorApplyActionWithTemporaryKey(T(work,8),H(work,2),H(work,4),actionFlag); W(actorWork,0xEC)&=~0x80;
            STATE(task)=3;
        } else {
            targetActorWork=P(T(work,0xC)->unk24,0x4C); H(targetActorWork,0x18)=H(work,0x26); W(targetActorWork,0xEC)|=0x40000000;
            STATE(task)=3;
        }
        break;
    case 3:
        if (W(work,0x20)&0x10000000) bActorFlushPendingActionCompletion(P(T(work,8)->unk24,0x4C));
        finish(task); return;
    case 5:
        if (W(lbl_8030A10C,0x1CC)&0x20) { STATE(task)=1; H(work,0x24)=0; }
        break;
    case 4:
        if (W(work,0x20)&0x20000000) W(actorWork,0xEC)&=~0x80000;
        if (W(work,0x20)&0x10000000) W(actorWork,0xEC)&=~0x40000;
    case 250: finish(task); return;
    }
    if (H(work,0x16)&0x2000) wait_state(task,5);
}

extern void bEffectSpinningModelParticleTask(UnkTask *);
extern void drawPolygonsWithAlpha(void *, f32);
extern void bActorPopRenderParameters(void);
extern void drawStateSetSpriteFlagPreset(void *);
extern void vecCalcRotatedOffset(void *, void *, f32, f32, f32);

/* NON_MATCHING: bEffectSparkEmitterTask - Aggregate-copy, helper-expansion and compiler probes retain different direction-vector and child-work allocation; RNG order and all four direction selections were reviewed. */
void bEffectSparkEmitterTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C),*childWork;
    UnkTask *childTask; f32 mirroredOffset[3],mirroredPoint[3],sidePoint[3],oppositeSidePoint[3],mirroredDirection[3],sideDirection[3],oppositeSideDirection[3];
    f32 swapComponent; s16 particleIndex; s32 axis;
    /* [V] State 3 is consumed by the state-2 fallthrough in this invocation;
     * it stores 250 before returning. The extra two sides are consumed only
     * with 0x80000. Skip the original unused stack arithmetic without that bit. */
    switch (STATE(task)) {
    case 0: start(task,I(work,0x30));
    case 1:
        STATE(task)=2;
        switch (W(work,0x38)&15) { case 3: W(work,0x38)&=~15; break; }
        bEffectCreatePlacementMatrix(W(work,0x38),T(work,4),H(work,0x40),(void **)A(work,8)); B(work,0x24)=255;
        break;
    case 2:
        if (H(work,0)<H(work,0x3C)) break;
        switch (W(work,0x38)&15) {
        case 1:
            vecCopy(A(work,0x44),A(resource,0x1C)); vecCopy(A(work,0x50),A(work,0xC));
            vecCopy(A(work,0x50),mirroredOffset); mirroredOffset[0]*=bEffectNegativeOne; vecCopy(mirroredOffset,mirroredPoint);
            if (W(work,0x38)&0x80000) {
                swapComponent=mirroredOffset[0]; mirroredOffset[0]=mirroredOffset[2]; mirroredOffset[2]=swapComponent; vecCopy(mirroredOffset,sidePoint);
                mirroredOffset[2]*=bEffectNegativeOne; vecCopy(mirroredOffset,oppositeSidePoint);
            }
            for (axis=0;axis<3;++axis) {
                F(work,0xC+4*axis)+=F(work,0x44+4*axis);
                mirroredPoint[axis]+=F(work,0x44+4*axis);
                if (W(work,0x38)&0x80000) {
                    oppositeSidePoint[axis]+=F(work,0x44+4*axis); sidePoint[axis]+=F(work,0x44+4*axis);
                }
            }
            break;
        default:
            transformPointByMatrix(A(work,0x44),A(resource,0x1C),P(work,8)); transformPointByMatrix(A(work,0x50),A(work,0xC),P(work,8));
            vecCopy(A(work,0x50),mirroredOffset); mirroredOffset[0]*=bEffectNegativeOne; transformPointByMatrix(mirroredOffset,mirroredPoint,P(work,8));
            if (W(work,0x38)&0x80000) {
                swapComponent=mirroredOffset[0]; mirroredOffset[0]=mirroredOffset[2]; mirroredOffset[2]=swapComponent; transformPointByMatrix(mirroredOffset,sidePoint,P(work,8));
                mirroredOffset[2]*=bEffectNegativeOne; transformPointByMatrix(mirroredOffset,oppositeSidePoint,P(work,8));
            }
            break;
        }
        STATE(task)=3;
    case 3:
        STATE(task)=250;
        if (P(work,8)==0 && (W(work,0x38)&15)!=1) break;
        vecBetweenPoints(A(resource,0x1C),A(work,0xC),A(work,0x18)); vecBetweenPoints(A(resource,0x1C),mirroredPoint,mirroredDirection);
        if (W(work,0x38)&0x80000) {
            vecBetweenPoints(A(resource,0x1C),sidePoint,sideDirection); vecBetweenPoints(A(resource,0x1C),oppositeSidePoint,oppositeSideDirection);
        }
        for (particleIndex=0;particleIndex<H(work,0x5C);++particleIndex) {
            childTask=bEffectCreateCountedTask((W(work,0x38)&0x200)?bEffectSpinningModelParticleTask:bEffectParticleTask);
            memAllocFilled(&childTask->unk24,0x58,0); memAllocFilled(A(childTask->unk24,0x4C),0x1F0,0);
            COPY4C(childTask->unk24,resource); childWork=P(childTask->unk24,0x4C);
            W(childWork,0x38)=W(resource,8); vecCopy(A(resource,0x1C),A(childWork,8));
            COPY10(A(childWork,0x1E0),A(work,0x28)); W(childWork,0x44)=W(work,0x38);
            if (W(work,0x38)&0x80000) {
                switch (rand()%4) {
                case 0: vecCopy(A(work,0x18),A(childWork,0x14)); break;
                case 1: vecCopy(mirroredDirection,A(childWork,0x14)); break;
                case 2: vecCopy(sideDirection,A(childWork,0x14)); break;
                case 3: vecCopy(oppositeSideDirection,A(childWork,0x14)); break;
                }
            } else if (rand()%2) vecCopy(A(work,0x18),A(childWork,0x14));
            else vecCopy(mirroredDirection,A(childWork,0x14));
            F(childWork,0x14)*=F(work,0x70); F(childWork,0x18)*=F(work,0x74); F(childWork,0x1C)*=F(work,0x78);
            F(childWork,0x14)*=bEffectRandomUnitScale*(f32)rand(); F(childWork,0x18)*=bEffectRandomUnitScale*(f32)rand(); F(childWork,0x1C)*=bEffectRandomUnitScale*(f32)rand();
            F(childWork,0x2C)=F(work,0x7C); F(childWork,0x30)=F(work,0x80); F(childWork,0x34)=F(work,0x84);
            if (!(W(work,0x38)&0x8000)) { W(childWork,0x40)=0xA0000000; H(childWork,0x4C)=3; }
            if (W(work,0x38)&0x20000000) W(childWork,0x40)|=0x10000000;
            H(childWork,2)=H(work,0x5E)==0 ? 0 : rand()%H(work,0x5E);
            H(childWork,4)=H(work,0x3E); B(childWork,0x48)=255;
            B(childWork,0x49)=F(work,0x64)!=bEffectZero ? (s32)(bEffectAlphaByteMax/F(work,0x64)) : 5;
            H(childWork,0x1D4)=H(work,0x188); H(childWork,0x1D6)=H(work,0x18A); memcpy(A(childWork,0xD4),A(work,0x88),0x100);
            if (W(work,0x38)&0x200) {
                switch (H(work,0x60)) {
                case 0: W(childWork,0x40)|=0x2000000; F(childWork,0x98)=F(work,0x68); break;
                case 1: W(childWork,0x40)|=0x1000000; F(childWork,0x9C)=F(work,0x68); break;
                case 2: W(childWork,0x40)|=0x800000; F(childWork,0xA0)=F(work,0x68); break;
                case 3:
                    W(childWork,0x40)|=0x400000;
                    switch (rand()%3) {
                    case 0: F(childWork,0x98)=F(work,0x68); break;
                    case 1: F(childWork,0x9C)=F(work,0x68); break;
                    case 2: F(childWork,0xA0)=F(work,0x68); break;
                    }
                    break;
                }
            }
            F(childWork,0x50)=F(work,0x6C); W(childWork,0x1DC)=W(work,0x30);
        }
        break;
    case 249: case 250:
        bEffectFreePlacementMatrix(W(work,0x38),T(work,4),H(work,0x40),(void **)A(work,8));
        bFreeMldFileId(I(work,0x30)); memFree(work); finish(task); return;
    }
    tick(task,work,0,A(work,0x28));
}

static inline void integrate(void *work)
{
    add3(A(work,8),A(work,0x20));
    if (W(work,0x40)&0x4000000) F(work,0x24)+=F(work,0x2C);
    else { F(work,0x20)*=F(work,0x30); F(work,0x24)+=F(work,0x2C); F(work,0x28)*=F(work,0x30); }
}
static inline void fade(UnkTask *task,void *work,s32 alphaOffset,s32 stepOffset)
{
    if (B(work,alphaOffset)<=B(work,stepOffset)) { B(work,alphaOffset)=0; STATE(task)=250; }
    else B(work,alphaOffset)-=B(work,stepOffset);
}
static inline void bounce(void *work,void *resource,s32 bounceCountOffset,BOOL friction)
{
    getGroundHeight(A(resource,0x20),F(work,8),F(work,0x10));
    if (F(resource,0x20)>=F(work,0xC)) {
        if (friction) { F(work,0x20)*=F(work,0x30); F(work,0x28)*=F(work,0x30); }
        F(work,0xC)=F(resource,0x20);
        if (friction) { F(work,0x18)*=F(work,0x30); F(work,0x24)=F(work,0x18); }
        else F(work,0x24)=F(work,0x18)*F(work,0x30);
        if (F(work,0x24)<bEffectZero) F(work,0x24)*=bEffectNegativeOne;
        H(work,bounceCountOffset)++;
    }
}
static inline void sprite_init(void *sprite,f32 scale,void *texlist,s16 frameIndex,u8 alpha)
{
    memset(sprite,0,0x50); W(sprite,0x38)=0; F(sprite,0x28)=F(sprite,0x2C)=scale; P(sprite,0x4C)=texlist;
    H(sprite,0x34)=frameIndex; bCameraGetPosition(A(sprite,0x10));
    memset(A(sprite,0x3C),255,16);
    B(sprite,0x3C)=B(sprite,0x40)=B(sprite,0x44)=B(sprite,0x48)=alpha;
}

/* NON_MATCHING: bEffectPolygonFragmentTask - Vector helper and scalar-cache probes leave different pointer registers and conversion scheduling; bounce counters, friction and alpha exhaustion were reviewed. */
void bEffectPolygonFragmentTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C),*polygon; u32 drawState[10]; s32 axis;
    switch (STATE(task)) {
    case 0: start(task,I(work,0xD0));
    case 1:
        if (H(work,0)<H(work,2)) break;
        STATE(task)=2; vecCopy(A(work,0x14),A(work,0x20));
    case 2:
        integrate(work);
        if (H(work,0)>=H(work,4)) fade(task,work,0x44,0x45);
        if (W(work,0x40)&0x4000000) {
            if (W(work,0x40)&0x80000000) bounce(work,resource,0x46,1);
            vecCopy(A(work,8),A(P(work,0x50),0x18));
            if (I(work,0xD4)!=0) {
                for (axis=0;axis<3;++axis) {
                    polygon=P(work,0x50); F(polygon,0x30+4*axis)+=(f32)(s32)(bEffectAngleUnitsPerDegree*(bEffectFragmentSpinVelocityScale*F(work,0x20+4*axis)));
                }
            }
            fn_80299040(P(work,0x38)); drawStateInitDefault(drawState);
            if (drawStatePush(drawState)) { drawPolygonsWithAlpha(A(work,0x4C),(bEffectNegativeAlphaByteMax+(f32)B(work,0x44))/bEffectAlphaByteMax); bActorPopRenderParameters(); }
        }
        H(work,0xCC)++; break;
    case 249: case 250: bFreeMldFileId(I(work,0xD0)); memFree(work); finish(task); return;
    }
    H(work,0)++;
    if ((W(work,0x40)&0x20000000) && H(work,0x46)>=H(work,0x48)) H(work,0)=H(work,4);
    bEffectCheckRestoreAbort(A(work,0xD8),&STATE(task));
}

/* NON_MATCHING: bEffectParticleTask - Inline and sprite-workspace probes retain different stack layout and literal loads; both model and sprite branches, bounce limits and trailing copies were reviewed. */
void bEffectParticleTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C); u32 drawState[10]; u8 sprite[0x50];
    switch (STATE(task)) {
    case 0: start(task,I(work,0x1DC));
    case 1:
        if (H(work,0)<H(work,2)) break;
        STATE(task)=2; vecCopy(A(work,0x14),A(work,0x20));
    case 2:
        integrate(work);
        if (H(work,0)>=H(work,4) || F(work,0xC)<bEffectZero) fade(task,work,0x48,0x49);
        if (W(work,0x40)&0x4000000) {
            if (W(work,0x40)&0x80000000) bounce(work,resource,0x4A,1);
            vecCopy(A(work,8),A(P(work,0x58),0x18)); fn_80299040(P(resource,8)); drawStateInitDefault(drawState);
            if (drawStatePush(drawState)) { drawPolygonsWithAlpha(A(work,0x54),(bEffectNegativeAlphaByteMax+(f32)B(work,0x48))/bEffectAlphaByteMax); bActorPopRenderParameters(); }
        } else {
            H(work,0x3C)=animLookupFrameIndex(H(work,0x1D8),(bEffectFrameDuration *)A(work,0xD4),H(work,0x1D4),H(work,0x1D6));
            if (W(work,0x40)&0x80000000) bounce(work,resource,0x4A,0);
            drawStateInitDefault(drawState); drawStateSetSpriteFlagPreset(A(drawState,4));
            if (W(work,0x40)&0x10000000) { drawState[7]=8; drawState[8]=10; }
            if (drawStatePush(drawState)) {
                if (H(work,0x3C)<0) H(work,0x3C)=0;
                sprite_init(sprite,F(work,0x34),P(work,0x38),H(work,0x3C),B(work,0x48));
                vecCopy(A(work,8),A(sprite,4)); spriteDrawFacingQuad(sprite,0,0,mode(W(work,0x44))); drawStatePop(0);
            }
            if (W(work,0x40)&0x8000000) bEffectSpawnParticleTrail(work,10);
        }
        H(work,0x1D8)++; break;
    case 249: case 250: bFreeMldFileId(I(work,0x1DC)); memFree(work); finish(task); return;
    }
    H(work,0)++;
    if ((W(work,0x40)&0x20000000) && H(work,0x4A)>=H(work,0x4C)) H(work,0)=H(work,4);
    bEffectCheckRestoreAbort(A(work,0x1E0),&STATE(task));
}

/* NON_MATCHING: bEffectUpCircleExTask - Sprite helper, scalar-pool and loop probes retain different frame/ring temporaries; unsigned frame-count comparison and zero-mode context alpha were reviewed. */
void bEffectUpCircleExTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C); u32 drawState[10]; u8 sprite[0x50]; f32 ringPoint[3]; s16 spriteIndex; s8 drawMode;
    switch (STATE(task)) {
    case 0: start(task,I(work,0x2C));
    case 1:
        if (H(work,0)>=H(work,0x38)) {
            STATE(task)=2; B(work,0x10)=255; B(work,0x11)=255/H(work,0x3C);
            H(work,0x12)=(s32)((f32)(W(P(resource,8),4)-1)*(bEffectRandomUnitScale*(f32)rand()));
            bEffectCreatePlacementMatrix(W(work,0x34),T(work,4),H(work,0x4C),(void **)A(work,8)); angles(A(work,0x18),A(work,0x70));
        }
        break;
    case 2:
        if (H(work,0x3A)>=0 && H(work,0)>=H(work,0x3A)) { STATE(task)=250; break; }
        if (H(work,0)>=H(work,0x3A)-H(work,0x3C)) {
            if (B(work,0x10)>=B(work,0x11)) B(work,0x10)-=B(work,0x11);
            else { B(work,0x10)=0; STATE(task)=250; }
        }
        drawStateInitDefault(drawState);
        if (W(work,0x34)&0x20000000) { drawState[7]=8; drawState[8]=10; }
        drawMode=mode(W(work,0x34));
        if (drawMode==0) { F(drawState,0xC)=(f32)B(work,0x10)/bEffectAlphaByteMax; F(drawState,0x10)=F(drawState,0x14)=F(drawState,0x18)=bEffectOne; }
        if (drawStatePush(drawState)) {
            sprite_init(sprite,F(work,0x60),P(resource,8),H(work,0x12),B(work,0x10));
            H(work,0x12)++; if ((u32)(s32)H(work,0x12)>=W(P(resource,8),4)) H(work,0x12)=0;
            for (spriteIndex=0;spriteIndex<H(work,0x52);++spriteIndex) {
                calcRotatedRingPoint(ringPoint,A(work,0x18),(f32)spriteIndex*(bEffectFullTurnDegrees/(f32)H(work,0x52))+F(work,0xC),F(work,0x68),F(work,0x14));
                add3(ringPoint,A(work,0x40));
                switch (W(work,0x34)&15) {
                case 1: vecCopy(ringPoint,A(sprite,4)); break;
                default: transformPointByMatrix(ringPoint,A(sprite,4),P(work,8)); break;
                }
                spriteDrawFacingQuad(sprite,0,0,drawMode);
            }
            F(work,0x14)+=F(work,0x54); F(work,0x54)+=F(work,0x5C); F(work,0x68)+=F(work,0x6C); F(work,0x60)+=F(work,0x64); drawStatePop(0);
        }
        F(work,0xC)+=F(work,0x58); break;
    case 249: case 250:
        bFreeMldFileId(I(work,0x2C)); bEffectFreePlacementMatrix(W(work,0x34),T(work,4),H(work,0x4C),(void **)A(work,8));
        memFree(work); finish(task); return;
    }
    tick(task,work,0,A(work,0x24));
}

/* NON_MATCHING: bEffectUpCircleTask - Sprite helper, loop and scalar-pool probes leave different ring-position scheduling and workspace registers; the separate initialization frame and alpha edge paths are preserved. */
void bEffectUpCircleTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C); u32 drawState[10]; u8 sprite[0x50]; f32 origin[3],ringOffset[3]; s16 spriteIndex;
    switch (STATE(task)) {
    case 0: start(task,I(work,0x18));
    case 1:
        if (H(work,0)>=H(work,0x24)) { STATE(task)=2; B(work,0xC)=255; B(work,0xD)=255/H(work,0x28); }
        break;
    case 2:
        STATE(task)=3; H(work,0xE)=(s32)((f32)(W(P(resource,8),4)-1)*(bEffectRandomUnitScale*(f32)rand())); break;
    case 3:
        if (H(work,0x26)>=0 && H(work,0)>=H(work,0x26)) { STATE(task)=250; break; }
        if (H(work,0)>=H(work,0x26)-H(work,0x28)) {
            if (B(work,0xC)>=B(work,0xD)) B(work,0xC)-=B(work,0xD);
            else { B(work,0xC)=0; STATE(task)=250; }
        }
        drawStateInitDefault(drawState); if (W(work,0x20)&0x20000000) { drawState[7]=8; drawState[8]=10; }
        if (drawStatePush(drawState)) {
            sprite_init(sprite,F(work,0x4C),P(resource,8),H(work,0xE),B(work,0xC));
            H(work,0xE)++; if ((u32)(s32)H(work,0xE)>=W(P(resource,8),4)) H(work,0xE)=0;
            switch (W(work,0x20)&15) {
            case 1: vecCopy(A(work,0x2C),origin); break;
            default: taskLocalToWorldPoint(A(work,0x2C),origin,T(work,4)); break;
            }
            for (spriteIndex=0;spriteIndex<H(work,0x3C);++spriteIndex) {
                vecCalcRotatedOffset(ringOffset,0,bEffectUpCircleTiltDegrees,(f32)spriteIndex*(bEffectFullTurnDegrees/(f32)H(work,0x3C))+F(work,8),F(work,0x50));
                F(resource,0x1C)=ringOffset[0]+origin[0]; F(resource,0x20)=ringOffset[1]+origin[1]; F(resource,0x24)=ringOffset[2]+origin[2];
                vecCopy(A(resource,0x1C),A(sprite,4)); spriteDrawFacingQuad(sprite,0,0,mode(W(work,0x20)));
            }
            F(work,0x30)+=F(work,0x40); F(work,0x40)+=F(work,0x48); drawStatePop(0);
        }
        F(work,8)+=F(work,0x44); break;
    case 249: case 250: bFreeMldFileId(I(work,0x18)); memFree(work); finish(task); return;
    }
    tick(task,work,0,A(work,0x10));
}

static inline void position(void *src,void *dst,UnkTask *actor,u32 flags,void *matrix)
{
    if (matrix!=0) vecCopy(src,dst);
    else switch (flags&15) {
    case 0: taskLocalToWorldPoint(src,dst,actor); break;
    case 1: vecCopy(src,dst); break;
    case 3: bActorCalcSceneLineNodeOffsetPosition(src,dst,actor); break;
    }
}
static inline void rotate(void *resource,const void *delta)
{
    I(resource,0x28)+=(s32)(bEffectAngleUnitsPerDegree*F(delta,0));
    I(resource,0x2C)+=(s32)(bEffectAngleUnitsPerDegree*F(delta,4));
    I(resource,0x30)+=(s32)(bEffectAngleUnitsPerDegree*F(delta,8));
}
static inline void clamp_scale(void *resource)
{
    if (F(resource,0x34)<bEffectZero) F(resource,0x34)=bEffectZero;
    if (F(resource,0x38)<bEffectZero) F(resource,0x38)=bEffectZero;
    if (F(resource,0x3C)<bEffectZero) F(resource,0x3C)=bEffectZero;
}
static inline void animate(void *resource,void *work,s32 speedOffset,u32 flags)
{
    f32 lastMotionFrame;
    if (P(resource,0xC)!=0) {
        F(work,0x14)+=F(work,speedOffset); lastMotionFrame=(f32)W(P(resource,0xC),4)-bEffectOne;
        if (F(work,0x14)>=lastMotionFrame) F(work,0x14)=(flags&0x8000000)?lastMotionFrame:bEffectZero;
    }
}
static inline void fade_in(void *work,s32 alphaOffset,s16 duration)
{
    F(work,alphaOffset)+=bEffectOne/(f32)duration;
    if (F(work,alphaOffset)>bEffectZero) F(work,alphaOffset)=bEffectZero;
}
static inline void fade_out(UnkTask *task,void *work,s32 alphaOffset,s16 duration)
{
    if (duration!=0) {
        F(work,alphaOffset)-=bEffectOne/(f32)duration;
        if (F(work,alphaOffset)<=bEffectNegativeOne) { F(work,alphaOffset)=bEffectNegativeOne; STATE(task)=250; }
    } else STATE(task)=250;
}
static inline void draw_model(void *resource,void *work,s32 frameIndex)
{
    void *shapeMotion=0;
    mldGetRecordMotion(P(P(resource,0x10),8),&shapeMotion,1,H(resource,0x16));
    if (shapeMotion) drawTransformedObjectMotionShape(resource,(s16)frameIndex,P(work,8),P(resource,0xC),shapeMotion,F(work,0x14));
    else drawTransformedObjectMotion(resource,(s16)frameIndex,P(work,8),P(resource,0xC),F(work,0x14));
}

/* NON_MATCHING: bEffectUpSmokeParticleTask - Coordinate-switch, scalar-cache and FP-contraction probes retain different jitter registers; one-time matrix removal and pre-draw frame advancement were reviewed. */
void bEffectUpSmokeParticleTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C); f32 driftSign; s32 randomValue;
    switch (STATE(task)) {
    case 0: start(task,I(work,0x28));
    case 1:
        if (H(work,0)<H(work,0x34)) break;
        STATE(task)=2;
        if ((W(work,0x30)&15)==2) bEffectAllocNodeMatrix(P(P(T(work,4)->unk24,0x4C),0x154),H(work,0x3A),(void **)A(work,8));
        if (H(work,0x6A)==0 || H(work,0x6A)>255) H(work,0x6A)=255;
        B(work,0xC)=H(work,0x6A); B(work,0xD)=B(work,0xC)/H(work,0x38); break;
    case 2:
        STATE(task)=3;
        if (P(work,8)!=0) {
            bDelGetMotMatByNodeIndex(P(work,8),P(P(T(work,4)->unk24,0x4C),0x154),(u16)H(work,0x3A));
            transformPointByMatrix(A(work,0x3C),A(resource,0x1C),P(work,8)); memFree(P(work,8));
        } else switch (W(work,0x30)&15) {
        case 0: taskLocalToWorldPoint(A(work,0x3C),A(resource,0x1C),T(work,4)); break;
        case 1: vecCopy(A(work,0x3C),A(resource,0x1C)); break;
        case 3: bActorCalcSceneLineNodeOffsetPosition(A(work,0x3C),A(resource,0x1C),T(work,4)); break;
        case 4: bActorLocalToNodeWorldPoint(A(work,0x3C),A(resource,0x1C),T(work,4)); break;
        case 5: bActorLocalToNodeWorldPointXZ(A(work,0x3C),A(resource,0x1C),T(work,4)); break;
        }
        randomValue=rand(); H(work,0x1C)=(s32)((f32)(W(P(resource,8),4)-1)*(bEffectRandomUnitScale*(f32)randomValue)); break;
    case 3:
        if (H(work,0x36)>=0 && H(work,0)>=H(work,0x36)) { STATE(task)=250; break; }
        if (H(work,0)>=H(work,0x36)-H(work,0x38)) {
            if (B(work,0xC)>=B(work,0xD)) B(work,0xC)-=B(work,0xD);
            else { B(work,0xC)=0; STATE(task)=250; }
        }
        F(work,0x5C)+=F(work,0x64); if (F(work,0x5C)>=F(work,0x60)) F(work,0x5C)=F(work,0x60);
        driftSign=bEffectOne; if (bEffectRandomUnitScale*(f32)rand()>=bEffectHalf) driftSign*=bEffectNegativeOne;
        F(resource,0x1C)=driftSign*(F(work,0x50)*(bEffectRandomUnitScale*(f32)rand()))+F(resource,0x1C);
        F(resource,0x20)+=F(work,0x54);
        if (bEffectRandomUnitScale*(f32)rand()>=bEffectHalf) driftSign*=bEffectNegativeOne;
        F(resource,0x24)=driftSign*(F(work,0x58)*(bEffectRandomUnitScale*(f32)rand()))+F(resource,0x24);
        F(work,0x54)+=F(work,0x4C);
        if (H(work,0x1C)<0) H(work,0x1C)=0;
        F(resource,0x34)=F(work,0x5C); H(work,0x1C)++;
        if ((u32)(s32)H(work,0x1C)>=W(P(resource,8),4)) H(work,0x1C)=0;
        spriteDrawObjectQuad((W(work,0x30)&0x20000000)!=0,resource,H(work,0x1C),0,H(work,0x68),mode(W(work,0x30)),bEffectNegativeOne+(f32)B(work,0xC)/bEffectAlphaByteMax);
        break;
    case 249: case 250: bFreeMldFileId(I(work,0x28)); memFree(work); finish(task); return;
    }
    tick(task,work,0,A(work,0x20));
}

extern s32 fn_8001DB44(UnkTask *,s32);
extern s32 bActorGridContainsPosition(void *);
extern void bEffectCreateModelShatter(void *,void *,s16,void *,s16,s16,s32,void *,f32,f32);
extern void bEffectSpawnAnimatedModelCopy(UnkTask *);
extern void bEffectOverrideResourceObjectFlags(s32,UnkTask *);
extern s32 trackAdvanceVec3Keyframes(void *);
extern void vecAddAssign(const void *,void *);
extern void texSetTextureListIfNotEmpty(void *);
extern void drawTransformedObjectFacing(void *,s16,void *,void *,void *,s32,f32);

/* NON_MATCHING: bEffectMoveModelTask - Hit-condition, helper-expansion and compiler probes retain different control-flow and work registers; wait gating, equal-range rotation and forced termination were reviewed. */
void bEffectMoveModelTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C); u32 drawState[10]; f32 worldPosition[3]; s16 uvStep[2]; u8 savedDrawMode;
    BOOL animationActive=0; s32 shatterMode=(W(work,0x2C)&0x200)!=0;
    if (I(work,0x1BC)==0) I(work,0x1BC)=fn_8001DB44(T(work,4),(UH(work,0x30)&0x1000)!=0);
    switch (STATE(task)) {
    case 0: start(task,I(work,0x24));
    case 1:
        if ((UH(work,0x30)&0x8000) && I(work,0x1BC)==0) break;
        STATE(task)=2;
    case 2:
        if (H(work,0)==0) bEffectCreatePlacementMatrix(W(work,0x2C),T(work,4),H(work,0x3C),(void **)A(work,8));
        if (H(work,0)<H(work,0x32)) break;
        STATE(task)=3; angles(A(resource,0x28),A(work,0x4C));
        F(work,0xC)=(H(work,0)>=H(work,0x36) && H(work,0x38)!=0)?bEffectNegativeOne+bEffectOne/(f32)H(work,0x38):bEffectNegativeOne;
        vecCopy(A(work,0x184),A(resource,0x34)); mldGetRecordMotion(P(P(resource,0x10),8),A(resource,0xC),0,H(resource,0x16));
        if (H(work,0x190)!=0 || H(work,0x192)!=0) { nodeFindLastModelNode(P(resource,0),A(work,0x18)); modelSetTextureWrapFlags(P(resource,0),0); }
        if (H(work,0x1B4)>=H(work,0x1B6)) {
            H(work,0x1B6)=H(work,0x34); if (H(work,0x1B6)==0) H(work,0x1B6)=999;
        }
        break;
    case 3:
        if (H(work,0)>=H(work,0x36) && F(work,0xC)<bEffectZero &&
            ((H(work,0)<H(work,0x34) && (UH(work,0x30)&0x8000)) || (I(work,0x1BC)==0 && !(UH(work,0x30)&0x8000))))
            fade_in(work,0xC,H(work,0x38));
        if (H(work,0)>=H(work,0x34) || (I(work,0x1BC)!=0 && !(UH(work,0x30)&0x8000))) fade_out(task,work,0xC,H(work,0x3A));
        if (P(work,8)==0) {
            position(A(work,0x40),A(resource,0x1C),T(work,4),W(work,0x2C),0);
            if (!bActorGridContainsPosition(A(resource,0x1C))) STATE(task)=250;
        } else {
            vecCopy(A(work,0x40),A(resource,0x1C)); transformPointByMatrix(A(resource,0x1C),worldPosition,P(work,8));
            if (!bActorGridContainsPosition(worldPosition)) STATE(task)=250;
        }
        if ((W(work,0x2C)&0x8000) && I(work,0x1BC)!=0) animationActive=1;
        if (!(W(work,0x2C)&0x8000) && I(work,0x1BC)==0) animationActive=1;
        if (animationActive && H(work,0)>=H(work,0x1B4) && H(work,0)<H(work,0x1B6)) add3(A(work,0x40),A(work,0x15C));
        if (H(work,0x198)==H(work,0x19A) || (H(work,0x19A)>H(work,0) && H(work,0x198)<=H(work,0) && animationActive)) rotate(resource,A(work,0x168));
        if (H(work,0x182)>0 && H(work,0)>=H(work,0x180) && animationActive) { add3(A(resource,0x34),A(work,0x174)); H(work,0x182)--; }
        clamp_scale(resource);
        if (animationActive) H(work,0x10)=animLookupFrameIndex(H(work,2),(bEffectFrameDuration *)A(work,0x58),H(work,0x158),H(work,0x15A));
        if (animationActive) animate(resource,work,0x194,W(work,0x2C));
        if ((H(work,0x190)!=0 || H(work,0x192)!=0) && animationActive) { uvStep[0]=H(work,0x190); uvStep[1]=H(work,0x192); modelScrollStripUv(P(work,0x18),uvStep,0); }
        if ((W(work,0x2C)&0x4000000) || P(resource,0)==0) {
            if (H(work,0x10)<0) H(work,0x10)=0;
            spriteDrawObjectQuad((W(work,0x2C)&0x20000000)!=0,resource,H(work,0x10),P(work,8),H(work,0x19C),mode(W(work,0x2C)),F(work,0xC));
        } else {
            drawStateInitDefault(drawState); savedDrawMode=B(resource,0x44); bEffectApplyDrawState(drawState,W(work,0x2C),A(resource,0x44),F(work,0xC));
            if (drawStatePush(drawState)) {
                fn_80299040(P(resource,8));
                if ((UH(work,0x30)&0x2000) && I(work,0x1BC)!=0) {
                    bEffectCreateModelShatter(resource,P(work,8),0,A(work,0x1A0),H(work,0x1B0),H(work,0x1B2),shatterMode,A(work,0x1C),F(work,0x1AC),F(work,0xC)); STATE(task)=250;
                } else draw_model(resource,work,H(work,0x10));
                drawStatePop(0);
            }
            B(resource,0x44)=savedDrawMode;
        }
        if (H(work,0x1B8)!=0 && H(work,0)>=H(work,0x1B4) && H(work,0)<H(work,0x1B6) && H(work,2)%H(work,0x1B8)==0 && animationActive) bEffectSpawnAnimatedModelCopy(task);
        H(work,2)++; break;
    case 249: case 250:
        bFreeMldFileId(I(work,0x24)); bEffectFreePlacementMatrix(W(work,0x2C),T(work,4),H(work,0x3C),(void **)A(work,8));
        memFree(work); finish(task); return;
    }
    if (STATE(task)>1) H(work,0)++;
    bEffectCheckRestoreAbort(A(work,0x1C),&STATE(task));
}

/* NON_MATCHING: bEffectPutModelExTask - Helper-expansion, scalar-pool and compiler probes leave different model/sprite branch scheduling; fade windows, paired render toggles and terminal draw paths were reviewed. */
void bEffectPutModelExTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C); u32 drawState[10]; s16 uvStep[2]; u8 savedDrawMode; s32 shatterMode=(W(work,0x2C)&0x200)!=0;
    switch (STATE(task)) {
    case 0: start(task,I(work,0x24));
    case 1:
        if (H(work,0)<H(work,0x30)) break;
        STATE(task)=3; bEffectCreatePlacementMatrix(W(work,0x2C),T(work,4),H(work,0x3A),(void **)A(work,8)); angles(A(resource,0x28),A(work,0x48));
        F(work,0xC)=(H(work,0)>=H(work,0x34) && H(work,0x36)!=0)?bEffectNegativeOne+bEffectOne/(f32)H(work,0x36):bEffectNegativeOne;
        vecCopy(A(work,0x180),A(resource,0x34)); mldGetRecordMotion(P(P(resource,0x10),8),A(resource,0xC),0,H(resource,0x16));
        if (H(work,0x19C)!=0 || H(work,0x19E)!=0) { nodeFindLastModelNode(P(resource,0),A(work,0x18)); modelSetTextureWrapFlags(P(resource,0),0); }
        if (H(work,0x1C0)>=H(work,0x1C2)) H(work,0x1C2)=H(work,0x32);
        break;
    case 3:
        if (H(work,0)>=H(work,0x34) && F(work,0xC)<bEffectZero && H(work,0)<H(work,0x32)) fade_in(work,0xC,H(work,0x36));
        if (H(work,0)>=H(work,0x32) && H(work,0x30)<H(work,0x32)) fade_out(task,work,0xC,H(work,0x38));
        position(A(work,0x3C),A(resource,0x1C),T(work,4),W(work,0x2C),P(work,8));
        if ((W(work,0x2C)&15)!=3 && H(work,0)>=H(work,0x1C0) && H(work,0)<H(work,0x1C2)) add3(A(work,0x3C),A(work,0x158));
        if (H(work,0x1A4)==H(work,0x1A6) || (H(work,0x1A6)>H(work,0) && H(work,0x1A4)<=H(work,0))) rotate(resource,A(work,0x164));
        if (H(work,0x17E)>0 && H(work,0)>=H(work,0x17C)) { add3(A(resource,0x34),A(work,0x170)); H(work,0x17E)--; }
        if (H(work,0x19A)>0 && H(work,0)>=H(work,0x198)) { add3(A(resource,0x34),A(work,0x18C)); H(work,0x19A)--; }
        clamp_scale(resource);
        H(work,0x10)=animLookupFrameIndex(H(work,2),(bEffectFrameDuration *)A(work,0x54),H(work,0x154),H(work,0x156));
        animate(resource,work,0x1A0,W(work,0x2C));
        if (H(work,0x19C)!=0 || H(work,0x19E)!=0) { uvStep[0]=H(work,0x19C); uvStep[1]=H(work,0x19E); modelScrollStripUv(P(work,0x18),uvStep,0); }
        bEffectOverrideResourceObjectFlags(1,task);
        if ((W(work,0x2C)&0x4000000) || P(resource,0)==0) {
            if (H(work,0x10)<0) H(work,0x10)=0;
            spriteDrawObjectQuad((W(work,0x2C)&0x20000000)!=0,resource,H(work,0x10),P(work,8),H(work,0x1A8),mode(W(work,0x2C)),F(work,0xC));
        } else {
            drawStateInitDefault(drawState); savedDrawMode=B(resource,0x44); bEffectApplyDrawState(drawState,W(work,0x2C),A(resource,0x44),F(work,0xC));
            if (drawStatePush(drawState)) {
                fn_80299040(P(resource,8));
                if (H(work,0x1AA)!=0 && H(work,0)>=H(work,0x1AA)) {
                    bEffectCreateModelShatter(resource,P(work,8),H(work,0x1AA),A(work,0x1AC),H(work,0x1BC),H(work,0x1BE),shatterMode,A(work,0x1C),F(work,0x1B8),F(work,0xC)); STATE(task)=250;
                } else draw_model(resource,work,H(work,0x10));
                drawStatePop(0);
            }
            B(resource,0x44)=savedDrawMode;
        }
        bEffectOverrideResourceObjectFlags(0,task); H(work,2)++; break;
    case 249: case 250:
        bFreeMldFileId(I(work,0x24)); bEffectFreePlacementMatrix(W(work,0x2C),T(work,4),H(work,0x3A),(void **)A(work,8));
        memFree(work); finish(task); return;
    }
    tick(task,work,0,A(work,0x1C));
}

/* NON_MATCHING: bEffectPutModelTask - Track, helper-expansion and compiler probes retain different registers and material-state scheduling; null resource, private track reset and flag-release cleanup were reviewed. */
void bEffectPutModelTask(UnkTask *task)
{
    void *resource=task->unk24,*work=P(resource,0x4C),*parameters=P(work,0x68),*shapeMotion;
    u32 drawState[10]; s16 uvStep[2]; u8 savedDrawMode; s32 resourceId;
    switch (STATE(task)) {
    case 0: start(task,I(parameters,8));
    case 1:
        if (H(work,0)<H(parameters,0x14)) break;
        bEffectCreatePlacementMatrix(W(parameters,0x10),T(work,4),H(parameters,0x1E),(void **)A(work,8)); angles(A(resource,0x28),A(parameters,0x2C));
        F(work,0xC)=(H(work,0)>=H(parameters,0x18) && H(parameters,0x1A)!=0)?bEffectNegativeOne+bEffectOne/(f32)H(parameters,0x1A):bEffectNegativeOne;
        vecCopy(A(parameters,0x164),A(resource,0x34)); H(work,0x18)=H(parameters,0x162); H(work,0x1A)=H(parameters,0x17E);
        mldGetRecordMotion(P(P(resource,0x10),8),A(resource,0xC),0,H(resource,0x16)); P(work,0x2C)=P(resource,0xC); F(work,0x40)=F(parameters,0x184);
        if (H(parameters,0x180)!=0 || H(parameters,0x182)!=0) { nodeFindLastModelNode(P(resource,0),A(work,0x28)); modelSetTextureWrapFlags(P(resource,0),0); }
        vecCopy(A(parameters,0x20),A(work,0x1C)); if (H(parameters,0x18E)>=H(parameters,0x190)) H(parameters,0x190)=H(parameters,0x16);
        STATE(task)=3; break;
    case 3:
        vecCopy(A(work,0x1C),A(work,0x54));
        if (((W(parameters,0x10)&0x4000000) || P(resource,0)==0) && P(resource,0xC)!=0) {
            if ((u8)trackAdvanceVec3Keyframes(A(work,0x2C))==1 && !(W(parameters,0x10)&0x8000000)) { F(work,0x44)=bEffectZero; W(work,0x38)=0; }
            vecCopy(A(work,0x48),A(work,0x1C)); vecAddAssign(A(work,0x54),A(work,0x1C));
        }
        if (H(work,0)>=H(parameters,0x18) && F(work,0xC)<bEffectZero && H(work,0)<H(parameters,0x16)) fade_in(work,0xC,H(parameters,0x1A));
        if (H(work,0)>=H(parameters,0x16) && H(parameters,0x14)<H(parameters,0x16)) fade_out(task,work,0xC,H(parameters,0x1C));
        position(A(work,0x1C),A(resource,0x1C),T(work,4),W(parameters,0x10),P(work,8));
        vecCopy(A(work,0x54),A(work,0x1C));
        if ((W(parameters,0x10)&15)!=3 && H(work,0)>=H(parameters,0x18E) && H(work,0)<H(parameters,0x190)) add3(A(work,0x1C),A(parameters,0x13C));
        if (H(parameters,0x188)==H(parameters,0x18A) || (H(parameters,0x18A)>H(work,0) && H(parameters,0x188)<=H(work,0))) rotate(resource,A(parameters,0x148));
        if (H(work,0x18)>0 && H(work,0)>=H(parameters,0x160)) { add3(A(resource,0x34),A(parameters,0x154)); H(work,0x18)--; }
        if (H(work,0x1A)>0 && H(work,0)>=H(parameters,0x17C)) { add3(A(resource,0x34),A(parameters,0x170)); H(work,0x1A)--; }
        clamp_scale(resource);
        H(work,0x10)=animLookupFrameIndex(H(work,2),(bEffectFrameDuration *)A(parameters,0x38),H(parameters,0x138),H(parameters,0x13A));
        if (P(resource,0xC)!=0) {
            if (!(W(P(resource,0x10),0x3C)&0x40000000)) {
                f32 lastMotionFrame;
                F(work,0x14)+=F(parameters,0x184); lastMotionFrame=(f32)W(P(resource,0xC),4)-bEffectOne;
                if (F(work,0x14)>=lastMotionFrame) F(work,0x14)=(W(parameters,0x10)&0x8000000)?lastMotionFrame:bEffectZero;
            }
        }
        if (H(parameters,0x180)!=0 || H(parameters,0x182)!=0) {
            if (I(work,0x64)!=0 || !(W(P(resource,0x10),0x3C)&0x80000000)) {
                if (I(work,0x64)==0 && (W(parameters,0x10)&0x20)) { I(work,0x64)=1; W(P(resource,0x10),0x3C)|=0x80000000; }
                uvStep[0]=H(parameters,0x180); uvStep[1]=H(parameters,0x182); modelScrollStripUv(P(work,0x28),uvStep,0);
            }
        }
        bEffectOverrideResourceObjectFlags(1,task);
        if ((W(parameters,0x10)&0x4000000) || P(resource,0)==0) {
            if (H(work,0x10)<0) H(work,0x10)=0;
            spriteDrawObjectQuad((W(parameters,0x10)&0x20000000)!=0,resource,H(work,0x10),P(work,8),H(parameters,0x18C),mode(W(parameters,0x10)),F(work,0xC));
        } else {
            drawStateInitDefault(drawState); savedDrawMode=B(resource,0x44); bEffectApplyDrawState(drawState,W(parameters,0x10),A(resource,0x44),F(work,0xC));
            resourceId=I(task->unk24,0x50);
            switch (resourceId) {
            case 0x175130: case 0x17520A: case 0x1755DE:
            case 0x1D01C9: case 0x1D01CA: case 0x1D01CB: case 0x1D2CC1: case 0x1D2CC2:
                B(resource,0x44)=0; break;
            }
            if (drawStatePush(drawState)) {
                texSetTextureListIfNotEmpty(P(resource,8)); shapeMotion=0; mldGetRecordMotion(P(P(resource,0x10),8),&shapeMotion,1,H(resource,0x16));
                drawTransformedObjectFacing(resource,H(work,0x10),P(work,8),P(resource,0xC),shapeMotion,(W(parameters,0x10)&0x2000)!=0,F(work,0x14)); drawStatePop(0);
            }
            B(resource,0x44)=savedDrawMode;
        }
        bEffectOverrideResourceObjectFlags(0,task); H(work,2)++; break;
    case 249: case 250:
        if (I(work,0x64)!=0) W(P(resource,0x10),0x3C)&=~0x80000000;
        bFreeMldFileId(I(parameters,8)); bEffectFreePlacementMatrix(W(parameters,0x10),T(work,4),H(parameters,0x1E),(void **)A(work,8));
        memFree(work); finish(task); return;
    }
    tick(task,work,0,parameters);
}

