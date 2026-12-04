#include "game/field/fld_water_effects.h"

#pragma dont_inline on

typedef fldWaterVector3 Vec;
typedef fldWaterEffectWork Work;
typedef fldWaterEffectOptions Options;
typedef fldWaveWork Wave;
typedef fldRippleWork Ripple;
typedef fldTouch2Trail Trail;
typedef fldTouch2Mesh Mesh;
typedef fldWaterTexturedVertex Vertex;
typedef fldWaveDrawState Render;

const char fldWaveOptionCountError[]="fldWave Option Num Error";
const char fldRippleOptionCountError[]="fldRipple Option Num Error";
f32 fldTouch2WidthLimits[24]={0,0.05f,3.3f,5,6.6f,8.3f,9.9f,11.6f,13.3f,15,15,15,15,15,15,15,15,15,15,15,15,15,10,5};
f32 fldTouch2ForwardOffset=20.0f,fldTouch2MovementWidthScale=5.0f;
struct { f32 movementDistance; u32 unk4; } fldTouch2MovementState;

extern fldWaterPlayerView *lbl_80347450;
extern Render lbl_802DFEF0;
extern void *__OSCurrHeap;
extern s32 rand(void);
extern f32 fn_80291A5C(f32),njCos(s32),njSin(s32);
extern void texLoadTexList(void *),texListRelease(void *,s32),debugPrintf(const char *,...);
extern void collisionSnapPointToSurface(Vec *,fldWaterSurfaceContactView *);
extern void *memcpy(void *,const void *,u32),*mldGetChunkPayload(void *);
extern void njMemCopy(void *,const void *,s32);
extern void mapReleaseTaskRecordAndCollider(UnkTask *),sndStopHandle(u32),drawStatePush(Render *),drawStatePop(s32);
extern u32 sndPlaySequence(s32,s32,s32);
extern void drawObjectWithTransform(Wave *),gfxInitQuad(Ripple *),gfxDrawTransformedQuad(s32,Ripple *);
extern void *memAllocField(u32),*OSAllocFromHeapClear(void *,u32);
extern void memFreeField(void *),OSFreeToHeap(void *,void *);
extern void fn_80296E4C(s32),fn_80296DC8(s32),fn_80299040(void *),fn_80298FE4(s32);
extern void fn_8028A888(s32),fn_8028A6F8(Vertex *,s32),fn_8028A6F4(void);
#define G lbl_80347450

void fldWave(UnkTask *task)
{
    Vec point;
    Options *options;
    Work *work=task->unk24;
    f32 distance,dx,dz,minimum,otherMinimum,spread,scale;
    u32 material;
    s32 materialIndex;
    options=work->record->options;
    if(G==0) return;
    switch(task->unk19[0]) {
    case 0:
        if(work->textureList!=0) texLoadTexList(work->textureList);
        if(work->record->options->count<12) debugPrintf(fldWaveOptionCountError);
        task->unk19[0]++;
    case 1:
        dx=G->position.x-G->previousPosition.x; dz=G->position.z-G->previousPosition.z;
        distance=fn_80291A5C(dx*dx+dz*dz);
        material=G->surfaceContact->surfaceFlags;
        materialIndex=(s32)(material&0x7F00)>>8;
        if(((material>>8)&255)!=0 && materialIndex==options->surfaceType) {
            minimum=options->minSpawnSpread;
            spread=(1.0f-minimum)*(0.000030517578125f*(f32)rand())+minimum;
            otherMinimum=options->minSizeFactor;
            scale=(1.0f-otherMinimum)*(0.000030517578125f*(f32)rand())+otherMinimum;
            memcpy(&point,&G->position,sizeof(Vec));
            collisionSnapPointToSurface(&point,G->surfaceContact);
            /* Strict height rejection preserves the original unordered path. */
            if(!(G->position.y<point.y) && !(G->position.y>point.y+options->maxSurfaceHeightOffset) && distance>options->minMovementDistance) {
                if(0.000030517578125f*(f32)rand()<options->spawnThreshold) {
                    {
                        Wave *wave;
                        UnkTask *child=taskCreateAfterParentWithWork(task,fldWaveTaskUpdate,sizeof(Wave));
                        if(child!=0) {
                            wave=child->unk24=(Wave *)(child+1);
                            wave->rotationY=G->heading;
                            wave->velocity.x=options->outwardSpeed*(-njCos(G->heading));
                            wave->velocity.z=options->outwardSpeed*njSin(G->heading);
                            wave->turnSpeed=options->turnSpeed;
                            wave->position.x=spread*(wave->velocity.x*options->spawnOffsetScale)+G->position.x;
                            wave->position.y=point.y;
                            wave->position.z=spread*(wave->velocity.z*options->spawnOffsetScale)+G->position.z;
                            wave->textureList=work->textureList; wave->object=mldGetChunkPayload(work->model);
                            wave->remainingFrames=options->lifetimeFrames;
                            wave->size=scale*(distance*options->movementSizeScale);
                            wave->ownerSoundActivity=&work->soundActivity; wave->positiveWidth=1; wave->widthScale=options->widthScale;
                            child->unk20=-64.0f;
                        }
                    }
                    {
                        Wave *wave;
                        UnkTask *child=taskCreateAfterParentWithWork(task,fldWaveTaskUpdate,sizeof(Wave));
                        if(child!=0) {
                            wave=child->unk24=(Wave *)(child+1);
                            wave->rotationY=G->heading;
                            wave->velocity.x=options->outwardSpeed*njCos(G->heading);
                            wave->velocity.z=options->outwardSpeed*(-njSin(G->heading));
                            wave->turnSpeed=-options->turnSpeed;
                            wave->position.x=spread*(wave->velocity.x*options->spawnOffsetScale)+G->position.x;
                            wave->position.y=point.y;
                            wave->position.z=spread*(wave->velocity.z*options->spawnOffsetScale)+G->position.z;
                            wave->textureList=work->textureList; wave->object=mldGetChunkPayload(work->model);
                            wave->remainingFrames=options->lifetimeFrames;
                            wave->size=scale*(distance*options->movementSizeScale);
                            wave->ownerSoundActivity=&work->soundActivity; wave->positiveWidth=0; wave->widthScale=options->widthScale;
                            child->unk20=-64.0f;
                        }
                    }
                }
            }
        }
        break;
    case 255:
        if(work->textureList!=0) texListRelease(work->textureList,0);
        if(work->soundHandle!=0) { sndStopHandle(work->soundHandle); work->soundHandle=0; }
        mapReleaseTaskRecordAndCollider(task); return;
    }
    if(work->soundActivity!=0) {
        if(work->soundHandle==0) work->soundHandle=sndPlaySequence(8,5,16);
        work->soundActivity=0;
    } else if(work->soundHandle!=0) { sndStopHandle(work->soundHandle); work->soundHandle=0; }
}

void fldWaveTaskUpdate(UnkTask *task)
{
    Render render;
    Wave *wave=task->unk24;
    if(task->unk8->unk18&0x40) { task->unk18|=0x40; return; }
    switch(task->unk19[0]) {
    case 0: wave->lifetimeFrames=wave->remainingFrames; task->unk19[0]++;
    case 1:
        {
            f32 extent=wave->size*wave->widthScale;
            wave->scale.x=wave->scale.z=extent;
        }
        if(wave->positiveWidth==0) wave->scale.x=-wave->scale.x;
        wave->scale.y=wave->size*njSin((s32)((u32)wave->remainingFrames<<14)/wave->lifetimeFrames);
        wave->position.x+=wave->velocity.x; wave->position.z+=wave->velocity.z; wave->rotationY+=wave->turnSpeed;
        njMemCopy(&render,&lbl_802DFEF0,10);
        {
            s32 remaining=wave->remainingFrames;
            f32 denominator=(f32)wave->lifetimeFrames;
            f32 numerator=-(f32)(wave->lifetimeFrames-remaining);
            render.materialAlpha=numerator/denominator;
            render.attributeOrMask|=0x100;
        }
        drawStatePush(&render); drawObjectWithTransform(wave); drawStatePop(0);
        *wave->ownerSoundActivity=1;
        wave->remainingFrames--;
        if(wave->remainingFrames<=0) task->unk19[0]=255;
        break;
    case 255: task->unk18|=0x40; break;
    }
}

/* NON_MATCHING: fldRipple - task/options registers still differ after a timed permuter run and three manual allocation probes; behavior reviewed against the full reference */
void fldRipple(UnkTask *inputTask)
{
    Vec point;
    Ripple *ripple;
    Work *work=inputTask->unk24;
    Options *options=work->record->options;
    UnkTask *task=inputTask;
    f32 distance,dx,dz;
    UnkTask *child;
    if(G==0) return;
    switch(task->unk19[0]) {
    case 0:
        if(work->record->textureList!=0) texLoadTexList(work->record->textureList);
        if(work->record->options->count<4) debugPrintf(fldRippleOptionCountError);
        task->unk19[0]++;
    case 1:
        dx=G->position.x-G->previousPosition.x; dz=G->position.z-G->previousPosition.z;
        distance=fn_80291A5C(dx*dx+dz*dz);
        memcpy(&point,&G->position,sizeof(Vec)); collisionSnapPointToSurface(&point,G->surfaceContact);
        if(distance>options->minMovementDistance && 0.000030517578125f*(f32)rand()>options->spawnThreshold) {
            child=taskCreateAfterParentWithWork(task,fldRippleUpdate,sizeof(Ripple));
            if(child!=0) {
                work->rippleSpawned=1; ripple=(Ripple *)(child+1); child->unk24=ripple;
                gfxInitQuad(ripple);
                memcpy(&ripple->position,&G->position,sizeof(Vec));
                ripple->rotationY=0x4000;
                ripple->scale.z=0.0f; ripple->scale.y=0.0f; ripple->scale.x=0.0f;
                ripple->textureList=work->record->textureList; ripple->remainingFrames=60;
            }
        }
        break;
    case 255:
        if(work->record->textureList!=0) texListRelease(work->record->textureList,0);
        if(work->soundActivity!=0) { work->soundActivity=0; sndStopHandle(work->soundHandle); }
        mapReleaseTaskRecordAndCollider(task); return;
    }
    if(work->rippleSpawned!=0) {
        work->rippleSpawned=0;
        if(work->soundActivity==0) { work->soundActivity=1; work->soundHandle=sndPlaySequence(8,5,16); }
    } else if(work->soundActivity!=0) { work->soundActivity=0; sndStopHandle(work->soundHandle); }
}

void fldRippleUpdate(UnkTask *task)
{
    Ripple *ripple=task->unk24;
    if(task->unk8->unk18&0x40) { task->unk18|=0x40; return; }
    switch(task->unk19[0]) {
    case 0:
        ripple->scale.x+=0.05;
        ripple->scale.y+=0.05;
        ripple->scale.z+=0.05;
        gfxDrawTransformedQuad(1,ripple);
        ripple->remainingFrames--;
        if(ripple->remainingFrames<=0) task->unk19[0]=255;
        break;
    case 255: task->unk18|=0x40; break;
    }
}

#define ADVANCE(trail) do { if((trail)->historyIndex>0) (trail)->historyIndex--; else (trail)->historyIndex=24; } while(0)
#define HISTORY_POSITION(trail) do { \
    f32 position=G->position.x+offsetX; \
    (trail)->historyX[(trail)->historyIndex]=position; \
    (trail)->historyX[(trail)->historyIndex+25]=position; \
    position=G->position.z+offsetZ; \
    (trail)->historyZ[(trail)->historyIndex]=position; \
    (trail)->historyZ[(trail)->historyIndex+25]=position; \
} while(0)

void fldTouch2(UnkTask *task)
{
    Work *work=task->unk24;
    Trail *trail;
    f32 offsetX,offsetZ,dz,dx,distance,width;
    s32 wasInactive,index;
    if(G==0) return;
    switch(task->unk19[0]) {
    case 0:
        texLoadTexList(work->record->textureList);
        trail=memAllocField(sizeof(Trail)); work->trail=trail;
        trail->mesh.positions=trail->positions; trail->mesh.colors=trail->colors;
        trail->mesh.uvs=trail->uvs; trail->mesh.vertexCount=48;
        for(index=0;index<48;index++) { trail->mesh.positions[index].y=13.0-0.1*(f64)index; trail->mesh.colors[index]=0xFFFFFFFF; }
        trail->historyIndex=24; task->unk19[0]++;
    case 1:
        offsetX=fldTouch2ForwardOffset*njSin(G->heading);
        offsetZ=fldTouch2ForwardOffset*njCos(G->heading);
        dx=G->position.x-G->previousPosition.x; dz=G->position.z-G->previousPosition.z;
        if(fldTouch2MovementState.movementDistance>1.0f) wasInactive=0; else wasInactive=1;
        fldTouch2MovementState.movementDistance=fn_80291A5C(dx*dx+dz*dz);
        distance=fldTouch2MovementState.movementDistance;
        trail=work->trail;
        if(distance>1.0f) {
            ADVANCE(trail);
            if(wasInactive) {
                trail->halfWidths[trail->historyIndex]=0.0f; trail->halfWidths[trail->historyIndex+25]=0.0f;
            } else {
                width=(fldTouch2MovementState.movementDistance-1.0f)*fldTouch2MovementWidthScale;
                trail->halfWidths[trail->historyIndex]=width; trail->halfWidths[trail->historyIndex+25]=width;
            }
            HISTORY_POSITION(trail);
        } else if(!wasInactive) {
            ADVANCE(trail);
            trail->halfWidths[trail->historyIndex]=0.0f; trail->halfWidths[trail->historyIndex+25]=0.0f;
            HISTORY_POSITION(trail);
        }
        fn_80296E4C(0); fn_80296DC8(0); fn_80299040(work->record->textureList); fn_80298FE4(0);
        fldTouch2DrawRibbon(&trail->mesh,&trail->historyX[trail->historyIndex],&trail->historyZ[trail->historyIndex],&trail->halfWidths[trail->historyIndex]);
        break;
    case 255:
        if(work->record->textureList!=0) texListRelease(work->record->textureList,0);
        memFreeField(work->trail); mapReleaseTaskRecordAndCollider(task); break;
    }
}

void fldTouch2DrawRibbon(Mesh *mesh,f32 *x,f32 *z,f32 *widths)
{
    f32 limit,dx,dz,scale;
    f32 height=13.0f;
    s32 index;
    Mesh *stream;
    Vertex *vertices,*vertex;
    for(index=0;index<24;index++) {
        mesh->positions[2*index+1].y=height; mesh->positions[2*index].y=height;
        if(widths[index]>0.0f) height-=0.1f;
    }
    for(index=0;index<24;index++) {
        dx=x[index]-x[index+1]; dz=z[index]-z[index+1];
        limit=fldTouch2WidthLimits[index]<widths[index]?fldTouch2WidthLimits[index]:widths[index];
        scale=limit/fn_80291A5C(dx*dx+dz*dz);
        dz*=scale; dx*=scale;
        mesh->positions[2*index].x=dz+x[index]; mesh->positions[2*index].z=z[index]-dx;
        mesh->positions[2*index+1].x=x[index]-dz; mesh->positions[2*index+1].z=dx+z[index];
    }
    if(fldTouch2MovementState.movementDistance>1.0f) {
        for(index=23;index>0;index--) {
            mesh->uvs[2*index].u=0;
            mesh->uvs[2*index].v=mesh->uvs[2*index-2].v;
            mesh->uvs[2*index+1].u=256;
            mesh->uvs[2*index+1].v=mesh->uvs[2*index-1].v;
        }
        mesh->uvs[0].u=0;
        mesh->uvs[0].v=(s16)(10.0f*fldTouch2MovementState.movementDistance+(f32)mesh->uvs[2].v);
        mesh->uvs[1].u=256; mesh->uvs[1].v=mesh->uvs[0].v;
    }
    vertices=OSAllocFromHeapClear(__OSCurrHeap,48*sizeof(Vertex));
    if(vertices!=0) {
        vertex=vertices; stream=mesh;
        /* Preserve the reference's distinct 0x10 header and vertex strides. */
        for(index=0;index<48;index++,stream++,vertex++) {
            vertex->x=stream->positions[index].x; vertex->y=stream->positions[index].y; vertex->z=stream->positions[index].z;
            vertex->u=0.00392156862745098f*(f32)stream->uvs[index].u;
            vertex->v=0.00392156862745098f*(f32)stream->uvs[index].v;
            vertex->color=stream->colors[index];
        }
        vertex=vertices;
        fn_8028A888(1);
        for(index=0;index<46;index++,vertex++) fn_8028A6F8(vertex,3);
        fn_8028A6F4(); OSFreeToHeap(__OSCurrHeap,vertices);
    }
}

#pragma dont_inline reset
