#include "game/effect/eff_lens_flare.h"
#include "game/memory.h"
#include "game/effect/eff_screen_edges.h"

#ifdef PORT_GUEST
/* The glare is a quad over the whole screen, drawn in perspective at its depth. The port's picture is wider than the
 * console's 640 pixels (the 3DS's top screen, 400 pixels across, shows -80 to 720 of them), so the quad reaches past
 * both edges; its colour and depth are the same at every corner, so what lies inside the 640 is drawn as before. */
#define GLARE_LEFT (-160.0f)
#define GLARE_RIGHT 800.0f
#else
#define GLARE_LEFT 0.0f
#define GLARE_RIGHT 640.0f
#endif

#pragma dont_inline on

typedef effLensFlareVertex Vertex;
typedef effLensFlareColorVertex Compact;
typedef effLensFlareQuad Quad;
typedef effLensFlareQueuedQuad Queued;
typedef effLensFlareState Effect;
typedef effLensFlareParameters Parameters;
typedef effLensFlareActorWork Work;
typedef effLensFlareColor Color;
typedef effLensFlarePoint Point;
typedef effLensFlareVector Vec;

extern void *memcpy(void *,const void *,u32),*memset(void *,s32,u32);
extern void *__OSCurrHeap;
extern void *OSAllocFromHeapClear(void *,u32);
extern void OSFreeToHeap(void *,void *);
extern void unprojectScreenPointAtDepth(Vec *,f32,f32,f32);
extern void njColorBlendingMode(s32,s32),fn_80296EEC(s32,s32,s32);
extern void njPushMatrixEx(void),fn_80286EE8(void),fn_8028B498(void),njPopMatrixEx(void);
extern void njUnitMatrix(void *),fn_80297DC8(u32);
extern void fn_8028A8C0(Vertex *,s32,s32),fn_8028A418(Compact *,s32,s32);
extern s32 scptStartActorAttach(s32,s32,s32,Vec *,Vec *);
extern void scptStartActorDetach(s32,u16),scptTskInit(UnkTask *);
extern void scptTskSetActorCallback(Work *,s32,s32 (*)(Work *)),scptTskReleaseActor(Work *);
extern s32 scptTskUpdateActor(Work *);
extern f64 __fabs(f64),__frsqrte(f64),__fnmsub(f64,f64,f64),atan2(f64,f64);
extern void fn_802974E0(void *);
extern Work *scptTskGetControlledActor(Work *);
extern void fn_80291C44(f32 [3][4]),njCalcVector(f32 [3][4],Vec *,Vec *);
extern void njGetTranslation(f32 [3][4],Vec *),njProjectScreen(void *,Vec *,Point *);
extern f32 njSin(s32),njCos(s32);
extern void drawStateInitDefault(effFadeWipeRenderState *),drawStatePush(effFadeWipeRenderState *);
extern void drawStatePop(s32);

Compact effLensFlareUntexturedVertices[4];
struct { Queued quad; u32 padding; } effLensFlareQuadSwapScratch;
Queued *effLensFlareQuadQueue=0;
s32 effLensFlareQuadQueueCount=0;

/* NON_MATCHING: effLensFlareFlushQuadQueue - Sort-loop counter GPRs differ after a three-worker permuter run and bounded counter probes; projection, signed bounds, depth comparisons, swaps and draw paths reviewed. */
void effLensFlareFlushQuadQueue(void)
{
    s32 queueIndex,sortIndex,vertexIndex;
    Vec unprojected;
    Queued *record,*comparisonRecord;
    if (effLensFlareQuadQueueCount==0 || effLensFlareQuadQueue==0) return;
    record=effLensFlareQuadQueue;
    for (queueIndex=0;queueIndex<effLensFlareQuadQueueCount;record++,queueIndex++) {
        for (sortIndex=0;sortIndex<4;sortIndex++) {
            Vertex *vertex=&record->quad.v[sortIndex];
            unprojectScreenPointAtDepth(&unprojected,vertex->x,vertex->y,vertex->z);
            vertex->x=unprojected.x; vertex->y=unprojected.y; vertex->z=unprojected.z;
        }
    }
    if (effLensFlareQuadQueueCount>=2) {
        for (sortIndex=0;sortIndex<effLensFlareQuadQueueCount-1;sortIndex++) {
            for (queueIndex=effLensFlareQuadQueueCount-1;queueIndex>=sortIndex+1;queueIndex--) if (sortIndex!=queueIndex) {
                record=&effLensFlareQuadQueue[sortIndex]; comparisonRecord=&effLensFlareQuadQueue[queueIndex];
                if (record->quad.v[0].z>comparisonRecord->quad.v[0].z) {
                    memcpy(&effLensFlareQuadSwapScratch,record,100); memcpy(record,comparisonRecord,100); memcpy(comparisonRecord,&effLensFlareQuadSwapScratch,100);
                }
            }
        }
    }
    njColorBlendingMode(0,8); njColorBlendingMode(1,6); fn_80296EEC(0,7,1);
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0);
    record=effLensFlareQuadQueue;
    for (queueIndex=0;queueIndex<effLensFlareQuadQueueCount;record++,queueIndex++) {
        if (record->texture) {
            fn_80297DC8(record->texture); fn_8028A8C0(record->quad.v,4,1);
        } else {
            for (vertexIndex=0;vertexIndex<4;vertexIndex++) {
                effLensFlareUntexturedVertices[vertexIndex].x=record->quad.v[vertexIndex].x;
                effLensFlareUntexturedVertices[vertexIndex].y=record->quad.v[vertexIndex].y;
                effLensFlareUntexturedVertices[vertexIndex].z=record->quad.v[vertexIndex].z;
                effLensFlareUntexturedVertices[vertexIndex].color=record->quad.v[vertexIndex].color;
            }
            fn_8028A418(effLensFlareUntexturedVertices,4,1);
        }
    }
    njPopMatrixEx(); fn_80296EEC(1,3,1); effLensFlareQuadQueueCount=0;
}

void effLensFlareQueueQuad(void *input,u32 texture)
{
    Queued *record;
    s32 vertexIndex;
    if (effLensFlareQuadQueueCount>=20) return;
    record=&effLensFlareQuadQueue[effLensFlareQuadQueueCount];
    if (texture) {
        Vertex *vertices=input;
        for (vertexIndex=0;vertexIndex<4;vertexIndex++) {
            record->quad.v[vertexIndex].x=vertices[vertexIndex].x; record->quad.v[vertexIndex].y=vertices[vertexIndex].y;
            record->quad.v[vertexIndex].z=vertices[vertexIndex].z; record->quad.v[vertexIndex].u=vertices[vertexIndex].u;
            record->quad.v[vertexIndex].v=vertices[vertexIndex].v; record->quad.v[vertexIndex].color=vertices[vertexIndex].color;
        }
    } else {
        Compact *compact=input;
        f32 firstX=compact[0].x;
        f32 zero=0.0f;
        record->quad.v[0].x=firstX; record->quad.v[0].y=compact[0].y;
        record->quad.v[0].z=compact[0].z; record->quad.v[0].u=zero;
        record->quad.v[0].v=zero; record->quad.v[0].color=compact[0].color;
        for (vertexIndex=1;vertexIndex<4;vertexIndex++) {
            record->quad.v[vertexIndex].x=compact[vertexIndex].x; record->quad.v[vertexIndex].y=compact[vertexIndex].y;
            record->quad.v[vertexIndex].z=compact[vertexIndex].z; record->quad.v[vertexIndex].u=zero;
            record->quad.v[vertexIndex].v=zero; record->quad.v[vertexIndex].color=compact[vertexIndex].color;
        }
    }
    record->texture=texture; effLensFlareQuadQueueCount++;
}

s32 effLensFlareLoadParameters(Work *work,Effect *effect,s32 refreshOnly)
{
    Parameters *parameters=work->resource->parameters;
    Quad *quads;
    Vec *attachmentVectors;
    effLensFlareTextureNode *texture;
    union { u32 word; u8 bytes[4]; } color;
    u32 red,green,blue,alpha;
    if (refreshOnly==0) {
        effect->flags=0;
        attachmentVectors=parameters->attachment.positions;
        scptStartActorAttach(parameters->attachmentMode,parameters->attachmentNodeId,work->actorId+work->attachmentActorIdOffset,attachmentVectors,attachmentVectors+1);
        effect->firstGroupCount=parameters->attachment.views.second.counts.firstGroupCount; effect->secondGroupCount=parameters->attachment.views.second.counts.secondGroupCount;
        effect->quadCount=effect->firstGroupCount+effect->secondGroupCount;
        quads=memCallocField(1,effect->quadCount*96);
        if (quads==0) return 0;
        effect->quads=quads;
    } else effect->flags&=~0x1FFF;
    effect->startSize=parameters->startSize;
    effect->startColor.r=parameters->startRed; effect->startColor.g=parameters->startGreen; effect->startColor.b=parameters->startBlue; effect->startColor.a=parameters->startAlpha;
    effect->middleSize=parameters->middleSize;
    effect->middleColor.r=parameters->middleRed; effect->middleColor.g=parameters->middleGreen; effect->middleColor.b=parameters->middleBlue; effect->middleColor.a=parameters->middleAlpha;
    effect->endSize=parameters->endSize;
    effect->endColor.r=parameters->endRed; effect->endColor.g=parameters->endGreen; effect->endColor.b=parameters->endBlue; effect->endColor.a=parameters->endAlpha;
    effect->secondGroupStart=parameters->secondGroupStart; effect->secondGroupSpacing=parameters->secondGroupSpacing;
    effect->firstGroupPositionScale=1.0f/(1.0f+effect->secondGroupStart);
    effect->depthParameter=-1.0f/parameters->depthDivisor; effect->sizeScale=parameters->sizeScale;
    effect->positionCurve[0].x=0.0f; effect->positionCurve[0].y=0.0f; effect->positionCurve[1].x=30.0f;
    effect->positionCurve[1].y=(f32)parameters->curveControlY1; effect->positionCurve[2].x=50.0f;
    effect->positionCurve[2].y=(f32)parameters->curveControlY2; effect->positionCurve[3].x=100.0f; effect->positionCurve[3].y=100.0f;
    effect->sourceBlend=parameters->sourceBlend; effect->destinationBlend=parameters->destinationBlend;
    effect->innerFadeRadius=parameters->innerFadeRadius; effect->outerFadeRadius=parameters->outerFadeRadius; effect->singleQuadFraction=parameters->singleQuadFraction;
    effect->center.x=320.0f; effect->center.y=240.0f;
    switch (parameters->centerMode) {
    case 1: effect->flags|=2; break;
    case 2: effect->flags|=4; break;
    case 3: effect->flags|=8; break;
    }
    if (parameters->clipOffscreen) effect->flags|=0x10;
    if (parameters->enableDistanceFade) effect->flags|=0x20;
    if (parameters->rotateAlongAxis) effect->flags|=0x40;
    if (parameters->reverseRotation) effect->flags|=0x80;
    if (parameters->refreshParameters) effect->flags|=0x1000000;
    if (parameters->overrideBlend) effect->flags|=1;
    if (parameters->enableGlare) effect->flags|=0x100;
    if (parameters->enableOuterGlare) effect->flags|=0x200;
    if (parameters->usePositionCurve) effect->flags|=0x400;
    if (parameters->curveAffectsSize) effect->flags|=0x800;
    if (parameters->unkEC) effect->flags|=0x1000;
    if (work->resource->textures) texture=work->resource->textures->root->node;
    else texture=0;
    effect->texture=texture->textureEntry->texture;
    effect->glareDepth=parameters->glareDepth;
    effect->glareVertices[0].y=effect->glareVertices[2].y=0.0f;
    effect->glareVertices[0].x=effect->glareVertices[1].x=GLARE_LEFT;
    effect->glareVertices[2].x=effect->glareVertices[3].x=GLARE_RIGHT;
    effect->glareVertices[1].y=effect->glareVertices[3].y=480.0f;
    effect->glareVertices[0].z=effect->glareVertices[1].z=effect->glareVertices[2].z=effect->glareVertices[3].z=effect->glareDepth;
    red=parameters->glareRed; green=parameters->glareGreen; blue=parameters->glareBlue; alpha=parameters->glareAlpha;
    color.bytes[2]=red; color.bytes[1]=green; color.bytes[0]=blue; color.bytes[3]=effect->glareCenterAlpha=alpha;
    effect->glareVertices[0].color=effect->glareVertices[1].color=effect->glareVertices[2].color=effect->glareVertices[3].color=color.word;
    if (effect->flags&0x200) effect->glareInnerRadiusAlpha=(u8)parameters->glareInnerRadiusAlpha;
    else effect->glareInnerRadiusAlpha=0;
    return 1;
}

/* NON_MATCHING: Eff_ShamLensFx - Explicit dispatch after a three-worker permuter run and three bounded probes leaves one redundant high-range branch absent; all byte states and cleanup paths reviewed. */
void Eff_ShamLensFx(UnkTask *task)
{
    Work *work=task->unk24;
    Effect *effect=work->effect;
    s32 state;
    if (task->unk18&0x20) task->unk19[0]=255;
    state=task->unk19[0];
    if (state==4) goto state4;
    if (state>=4) goto upperState;
    if (state==1) goto state1;
    if (state>=1) goto middleState;
    if (state>=0) goto state0;
    goto done;
middleState:
    if (state>=3) goto done;
    goto state2;
upperState:
    if (state==255) goto state255;
    goto done;
state0:
    if (effLensFlareQuadQueue==0) {
        effLensFlareQuadQueue=OSAllocFromHeapClear(__OSCurrHeap,2000); effLensFlareQuadQueueCount=0;
    }
    task->unk1B=250; work->isEffectActor=1;
    if (work->resource->parameters->parameterCount<61) { task->unk19[0]=4; goto done; }
    effect=memCallocField(1,216); memset(effect,0,216); work->effect=effect;
    work->initializeEffect=0; scptTskInit(task);
    scptTskSetActorCallback(work,0,effLensFlareUpdate); scptTskSetActorCallback(work,13,effLensFlareCleanupNoop);
    work->scriptContext->drawSuppressed=0; task->unk19[0]=1; goto done;
state1:
    scptTskUpdateActor(work);
    if (work->resetEffect==1) {
        if (effect->quads) { memFreeField(effect->quads); effect->quads=0; }
        memset(effect,0,216);
        scptStartActorDetach(work->resource->parameters->attachmentMode,work->actorId); work->resetEffect=0;
    }
    goto done;
state2:
    if (work->initializeEffect==1) {
        if (!effLensFlareLoadParameters(work,effect,0)) goto done;
        work->initializeEffect=0;
    }
    if (effect->flags&0x1000000) effLensFlareLoadParameters(work,effect,1);
    scptTskUpdateActor(work); goto done;
state4:
    if (work && work->resource->parameters->parameterCount>=61) task->unk19[0]=0;
    goto done;
state255:
    if (effLensFlareQuadQueue) {
        OSFreeToHeap(__OSCurrHeap,effLensFlareQuadQueue); effLensFlareQuadQueue=0;
    }
    if (effect && effect->quads) { memFreeField(effect->quads); effect->quads=0; }
    if (work->effect) { memFreeField(work->effect); work->effect=0; }
    scptTskReleaseActor(work); task->unk18|=0x40; goto done;
done:
    task->unk20=-1.5f;
}

s32 effLensFlareCleanupNoop(Work *work) { return 1; }

f32 effLensFlareApplyDistanceFade(Effect *effect,f32 x,f32 y)
{
    f32 dx,dy,length;
    f64 squared;
    f32 distance,fadeFactor,innerRadius,outerRadius;
    u32 rgb;
    s32 alpha;
    dy=y-effect->center.y; dx=x-effect->center.x;
    squared=__fabs(dx*dx+dy*dy); length=(f32)squared;
    if (length>0.0f) {
        f64 estimate=__frsqrte(length);
        volatile f32 rounded;
        estimate=(0.5*estimate)*__fnmsub(length,estimate*estimate,3.0);
        estimate=(0.5*estimate)*__fnmsub(length,estimate*estimate,3.0);
        estimate=(0.5*estimate)*__fnmsub(length,estimate*estimate,3.0);
        rounded=length*estimate; length=rounded;
    }
    distance=length; innerRadius=effect->innerFadeRadius; outerRadius=effect->outerFadeRadius;
    if (length<0.025f) distance=0.0f;
    if (distance>=outerRadius) return 0.0f;
    if (distance<=innerRadius) {
        fadeFactor=distance/innerRadius;
        if (effect->flags&0x100) {
            rgb=effect->glareVertices[0].color&0xFFFFFF;
            if (effect->flags&0x200) {
                alpha=effect->glareInnerRadiusAlpha+(s32)((1.0f-fadeFactor)*(f32)(effect->glareCenterAlpha-effect->glareInnerRadiusAlpha));
                rgb|=(u32)alpha<<24;
            } else {
                alpha=(s32)((f32)effect->glareCenterAlpha*(1.0f-fadeFactor));
                rgb|=(u32)alpha<<24;
            }
            effect->glareVertices[0].color=effect->glareVertices[1].color=effect->glareVertices[2].color=effect->glareVertices[3].color=rgb;
            effect->flags|=0x20000;
        }
    } else {
        fadeFactor=1.0f-(distance-innerRadius)/(outerRadius-innerRadius);
        if (effect->flags&0x200) {
            rgb=(effect->glareVertices[0].color&0xFFFFFF)|((u32)(s32)((f32)effect->glareInnerRadiusAlpha*fadeFactor)<<24);
            effect->glareVertices[0].color=effect->glareVertices[1].color=effect->glareVertices[2].color=effect->glareVertices[3].color=rgb;
            effect->flags|=0x20000;
        }
    }
    return fadeFactor;
}

/* [V] Startup at 801DC664/801DC688 selects unscaled unsigned-byte GQR2
 * and signed-short GQR5, as used by the existing repository conversion helpers.
 * This single hardware conversion primitive preserves saturation/NaN behavior;
 * interpolation, channel selection and packing remain ordinary C. */
#define QUANTIZE_BYTE(out,value) do { \
    u8 quantizedBuffer[4]; register u8 *quantizedOut=quantizedBuffer; \
    asm { psq_st value, 0(quantizedOut), 1, 2 } \
    (out)=quantizedBuffer[0]; \
} while (0)

#define LOAD_SHORT(out,source) do { \
    register s16 *quantizedIn=&(source); \
    asm { psq_l out, 0(quantizedIn), 1, 5 } \
} while (0)

#define SET_COLOR(quad,from,to,t,fade) do { \
    u8 channels[4]; u32 packed; \
    alpha=(fade)*((t)*(f32)((s32)(to).a-(s32)(from).a)+(f32)(from).a); \
    red=(t)*(f32)((s32)(to).r-(s32)(from).r)+(f32)(from).r; \
    green=(t)*(f32)((s32)(to).g-(s32)(from).g)+(f32)(from).g; \
    blue=(t)*(f32)((s32)(to).b-(s32)(from).b)+(f32)(from).b; \
    QUANTIZE_BYTE(channels[3],alpha); QUANTIZE_BYTE(channels[2],red); QUANTIZE_BYTE(channels[1],green); QUANTIZE_BYTE(channels[0],blue); \
    packed=((u32)channels[3]<<24)|((u32)channels[2]<<16)|((u32)channels[1]<<8)|channels[0]; \
    (quad)->v[0].color=packed; \
    packed=(quad)->v[0].color; (quad)->v[1].color=packed; \
    (quad)->v[2].color=packed; (quad)->v[3].color=packed; \
} while (0)

/* NON_MATCHING: effLensFlarePrepareQuads - Shared channel/FPR lifetimes, conversion scratch and packed-color load scheduling differ; both full interpolation ranges and GQR conversions are preserved. */
s32 effLensFlarePrepareQuads(Effect *effect,f32 depth,f32 x,f32 y)
{
    Quad *quad=effect->quads,*current;
    register f32 alpha,red,green,blue;
    s16 depthIntervalCount=(s16)(effect->quadCount-1);
    register f32 denominator;
    f32 step;
    f32 z,fadeFactor,gradientFraction;
    s32 quadIndex;
    LOAD_SHORT(denominator,depthIntervalCount); step=-1.0f/denominator;
    for (quadIndex=0;quadIndex<effect->quadCount;quadIndex++,quad++) {
        z=(effect->depthParameter-depth)*((f32)quadIndex*step)+depth;
        quad->v[0].z=quad->v[1].z=quad->v[2].z=quad->v[3].z=z;
        quad->v[0].u=quad->v[0].v=quad->v[1].u=quad->v[2].v=0.0f;
        quad->v[1].v=quad->v[2].u=quad->v[3].u=quad->v[3].v=1.0f;
    }
    quad=effect->quads;
    if (effect->flags&0x20) {
        fadeFactor=effLensFlareApplyDistanceFade(effect,x,y); if (fadeFactor==0.0f) return 0;
    } else fadeFactor=1.0f;
    for (quadIndex=0;quadIndex<effect->firstGroupCount;quadIndex++) {
        if (effect->firstGroupCount==1) gradientFraction=effect->singleQuadFraction;
        else gradientFraction=(f32)quadIndex/(f32)(effect->firstGroupCount-1);
        current=quad++; fn_802974E0(&current->v[0].color);
        SET_COLOR(current,effect->startColor,effect->middleColor,gradientFraction,fadeFactor);
    }
    for (quadIndex=0;quadIndex<effect->secondGroupCount;quadIndex++) {
        if (effect->secondGroupCount==1) gradientFraction=1.0f-effect->singleQuadFraction;
        else gradientFraction=(f32)quadIndex/(f32)(effect->secondGroupCount-1);
        current=quad++; fn_802974E0(&current->v[0].color);
        SET_COLOR(current,effect->middleColor,effect->endColor,gradientFraction,fadeFactor);
    }
    return 1;
}

#define ROTATE_VERTEX(vertex,dx,dy,cx,cy,angle) do { \
    s32 rotation=(angle); f32 sine=njSin(rotation); f32 cosine=njCos(rotation); \
    f32 sy=(dy)*sine,ccy=(dy)*cosine; \
    (vertex).x=(cx)+((dx)*cosine-sy); (vertex).y=(cy)+((dx)*sine+ccy); \
} while (0)

/* NON_MATCHING: effLensFlareUpdate - Effect/quad GPRs, matrix scratch, FP lifetimes and rotation scheduling differ; projection, NaN clipping, both curve paths and cached queue arguments reviewed. */
s32 effLensFlareUpdate(Work *work)
{
    Effect *effect=work->effect;
    Point *center=&effect->center;
    Quad *quad=effect->quads,*current;
    f32 scale=0.5f*effect->sizeScale;
    Work *actor=scptTskGetControlledActor(work);
    Vec world,translation,transformed;
    Point screen;
    f32 matrix[3][4];
    effFadeWipeRenderState drawState;
    f32 depth,x,y,positionFraction,halfSize,quadCenterX,quadCenterY,left,top,bottom,right,dx,dy;
    s32 quadIndex,secondGroupIndex;
    if (actor->scriptContext->task->unk19[0]!=2) return 0;
    if (!(effect->flags&0x10000)) { effect->flags|=0x10000; return 0; }
    world.x=actor->position.x+actor->positionOffset.x;
    world.y=actor->position.y+actor->positionOffset.y;
    world.z=actor->position.z+actor->positionOffset.z;
    fn_80291C44(matrix); njCalcVector(matrix,&world,&transformed); njGetTranslation(matrix,&translation);
    depth=transformed.z+translation.z-1.0f;
    if (!(depth<=0.0f)) return 0;
    njProjectScreen(0,&world,&screen); x=screen.x; y=screen.y;
    if ((effect->flags&0x10) && (effScreenPlace(x)<0.0f || effScreenPlace(x)>640.0f || y<0.0f || !(y<=480.0f))) return 0;
    fn_802974E0(center);
    if (effect->flags&2) { center->x=640.0f-x; center->y=480.0f-y; }
    else if (effect->flags&4) {
        center->x=(f32)(320+((320-(s32)x)>>1)); center->y=(f32)(240+((240-(s32)y)>>1));
    } else if (effect->flags&8) {
        center->x=(f32)(320+((320-(s32)x)>>2)); center->y=(f32)(240+((240-(s32)y)>>2));
    }
    if (!effLensFlarePrepareQuads(effect,depth,x,y)) return 0;
    if (effect->flags&0x40) {
        f32 angle=(f32)atan2(y-center->y,x-center->x);
        effect->rotation=(s32)(10430.381f*angle);
        if (effect->flags&0x80) effect->rotation=65536-effect->rotation;
    }
    for (quadIndex=0;quadIndex<effect->firstGroupCount+effect->secondGroupCount;quadIndex++) {
        current=quad++;
        if (quadIndex<effect->firstGroupCount) {
            if (effect->firstGroupCount==1) positionFraction=effect->singleQuadFraction;
            else positionFraction=(f32)quadIndex/(f32)(effect->firstGroupCount-1);
            if (!(effect->flags&0x400) || !(effect->flags&0x800))
                halfSize=scale*(positionFraction*((f32)effect->middleSize-(f32)effect->startSize)+(f32)effect->startSize);
            if (effect->flags&0x400) {
                bsplineEvalPoint2D(effect->positionCurve,4,3,&effect->curvePoint,positionFraction); positionFraction=0.01f*effect->curvePoint.y;
            }
            if (effect->flags&0x800)
                halfSize=scale*(positionFraction*((f32)effect->middleSize-(f32)effect->startSize)+(f32)effect->startSize);
            positionFraction*=effect->firstGroupPositionScale;
            quadCenterX=(center->x-x)*positionFraction+x; quadCenterY=(center->y-y)*positionFraction+y;
        } else {
            secondGroupIndex=quadIndex-effect->firstGroupCount;
            if (effect->secondGroupCount==1) positionFraction=1.0f-effect->singleQuadFraction;
            else positionFraction=(f32)secondGroupIndex/(f32)(effect->secondGroupCount-1);
            if (!(effect->flags&0x400) || !(effect->flags&0x800))
                halfSize=scale*(positionFraction*((f32)effect->endSize-(f32)effect->middleSize)+(f32)effect->middleSize);
            if (effect->flags&0x400) {
                bsplineEvalPoint2D(effect->positionCurve,4,3,&effect->curvePoint,1.0f-positionFraction); positionFraction=1.0f-0.01f*effect->curvePoint.y;
                if (effect->flags&0x800)
                    halfSize=scale*(positionFraction*((f32)effect->endSize-(f32)effect->middleSize)+(f32)effect->middleSize);
                quadCenterX=(center->x-x)*(effect->secondGroupStart+positionFraction)+x; quadCenterY=(center->y-y)*(effect->secondGroupStart+positionFraction)+y;
            } else {
                positionFraction=(1.0f+effect->secondGroupSpacing)*(f32)secondGroupIndex+effect->secondGroupStart;
                quadCenterX=(center->x-x)*positionFraction+x; quadCenterY=(center->y-y)*positionFraction+y;
            }
        }
        left=quadCenterX-halfSize; top=quadCenterY-halfSize; bottom=quadCenterY+halfSize; right=quadCenterX+halfSize;
        if (effect->flags&0x40) {
            fn_802974E0(&current->v[0]);
            dx=left-quadCenterX; dy=top-quadCenterY;
            ROTATE_VERTEX(current->v[0],dx,dy,quadCenterX,quadCenterY,effect->rotation);
            dy=bottom-quadCenterY;
            ROTATE_VERTEX(current->v[1],dx,dy,quadCenterX,quadCenterY,effect->rotation);
            fn_802974E0(&current->v[2]);
            dx=right-quadCenterX; dy=top-quadCenterY;
            ROTATE_VERTEX(current->v[2],dx,dy,quadCenterX,quadCenterY,effect->rotation);
            dy=bottom-quadCenterY;
            ROTATE_VERTEX(current->v[3],dx,dy,quadCenterX,quadCenterY,effect->rotation);
        } else {
            current->v[0].x=current->v[1].x=left; current->v[2].x=current->v[3].x=right;
            current->v[0].y=current->v[2].y=top; current->v[1].y=current->v[3].y=bottom;
        }
    }
    if (work->scriptContext->drawSuppressed==0) {
        if ((effect->flags&0x20100)==0x20100) effLensFlareQueueQuad(effect->glareVertices,0);
        if (effect->flags&1) {
            drawStateInitDefault(&drawState); drawState.sourceBlend=effect->sourceBlend; drawState.destinationBlend=effect->destinationBlend; drawStatePush(&drawState);
        }
        {
            u32 texture=effect->texture;
            Quad *queued=effect->quads;
            for (quadIndex=0;quadIndex<effect->quadCount;quadIndex++,queued++) effLensFlareQueueQuad(queued,texture);
        }
        if (effect->flags&1) drawStatePop(0);
    }
    effect->flags&=~0x20000;
    return 1;
}

__declspec(section ".sdata2") const f32 lbl_8034A02C=0.0f;
