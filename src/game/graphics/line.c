#include "game/graphics/line.h"

#pragma dont_inline on

extern s32 rand(void);
extern f64 __fabs(f64);
extern void *fn_801E1C7C(u32),*fn_801E1A74(s32,u32);
extern void memFree(void *);
extern void *memCopy(void *,const void *,u32);
extern UnkTask *fldCreateObjectTask(UnkTask *,UnkTaskCallback);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern void animPathBakeAlphaKeys(lineSequence *,lineValueKey *,s32);
extern void animPathBakeScaleKeys(lineSequence *,lineValueKey *,s32);
extern void animPathComputeFrameOffsets(lineSequence *,f32);
extern void animPathDrawFrames(lineWork *,lineSequence *);
extern void vecForwardFromAngles(lineVector *,lineAngles *);
extern lineParameterBlock *fldFindParameterBlock(lineParameterBlock *,s16),*fldGetNextParameterBlock(lineParameterBlock *,s16);
extern lineSequence *animPathCreateSequence(linePathKeys *,s32);
extern void calcForwardOffsetFromAngles(lineVector *,lineAngles *,f32);
extern void animPathSampleFrameLerp(lineVector *,lineVector *,void *,lineSequence *,f32);
extern void actorDrawStaticModel(lineWork *);
extern s32 fldEnvUpdateActorVisibility(lineWork *),scptTskConsumeActorTaskRequest(lineWork *);
extern void texLoadTexList(lineTextureList *),texListRelease(lineTextureList *,s32);

/* NON_MATCHING: lineStepAlphaKeyBlend - interpolation header pointers and timer conversion scheduling differ */
s32 lineStepAlphaKeyBlend(lineWork *work)
{
    s32 result=0;
    if (work->blendFramesRemaining>0) {
        s32 time=work->blendFramesRemaining; f32 frames=time;
        lineValueKey *current,*target;
        lineValueKeyList *buffer=work->alphaKeys;
        s32 count; current=buffer->keys; target=work->alphaTarget->keys;
        work->blendFramesRemaining=time-1;
        if (--time>0) {
            result=1; count=buffer->keyCount;
            do { count--; current->time+=(target->time-current->time)/frames; current->value+=(target->value-current->value)/frames; target++; current++; } while (count>0);
        } else {
            count=buffer->keyCount;
            do { count--; current->time=target->time; current->value=target->value; target++; current++; } while (count>0);
        }
        animPathBakeAlphaKeys(work->sequence,buffer->keys,buffer->keyCount);
    }
    return result;
}
void lineEmitChildren(UnkTask *task,lineWork *work)
{
    if (work->lineFlags&0x10) {
        work->spawnTimer--;
        if (work->spawnTimer<=0) {
            s32 count,available; available=work->spawnCount; count=available; count=(s32)(count+work->spawnCountRange*(0.000030517578f*rand()));
            available=work->activeChildCount; available=work->maxChildCount-available;
            while (count-->0 && available-->0) {
                UnkTask *child=fldCreateObjectTask(task,lineUpdateChild);
                if (child!=0) { memCopy(child->unk24,work,sizeof(*work)); work->activeChildCount++; }
            }
            work->spawnTimer=work->spawnInterval;
            if (work->spawnIntervalRange!=0) { f32 random=0.000030517578f*rand(); work->spawnTimer=(s32)(work->spawnTimer+work->spawnIntervalRange*random); }
        }
    }
}
void lineUpdateAndDraw(lineWork *work)
{
    lineSequence *curve;
    u32 flags=work->lineFlags;
    if (!(flags&1)) {
        curve=work->sequence;
        if (flags&4) {
            animPathComputeFrameOffsets(curve,work->frameTime); work->frameTime+=work->frameStep;
            if (0.0f>work->frameStep) { if (-1.0f>=work->frameTime) work->frameTime=1.0f+work->frameStep; }
            else if (1.0f<=work->frameTime) work->frameTime=-1.0f+work->frameStep;
        }
        if ((flags&8) && lineStepAlphaKeyBlend(work)==0) work->lineFlags^=8;
        if (flags&2) {
            lineTextureList *saved=work->textureList,temporary;
            work->textureList=&temporary; temporary.count=saved->count; temporary.entries=work->lineTextures->entries;
            animPathDrawFrames(work,curve); work->textureList=saved;
        }
    }
}
s32 lineApplyEmitterParameters(lineWork *work,lineEmitterParameters *data,s16 payloadWords)
{
    lineAngles angles;
    work->lineFlags&=~0x11;
    if ((u32)payloadWords==7) {
        work->lineFlags|=0x10; if (data->textureOffsetAndFlags<0) work->lineFlags|=1;
        work->childTextureOffset=data->textureOffsetAndFlags&0x7F;
        if (work->childTextureOffset!=0 && work->lineTextures->count<work->childTextureOffset+work->textureList->count) work->childTextureOffset=0;
        work->spawnCount=data->spawnCount; work->spawnCountRange=data->spawnCountRange; work->maxChildCount=data->maxChildCount;
        work->spawnTimer=(work->spawnInterval=data->spawnInterval); work->spawnIntervalRange=data->spawnIntervalRange;
        work->childSpeedOrOffset.x=data->childSpeed; work->childSpeedRange=data->childSpeedRange;
        angles.x=data->offsetPitch; angles.y=data->offsetYaw; angles.z=0; vecForwardFromAngles(&work->offsetDirection,&angles);
        work->offsetDistance=data->offsetDistance; work->offsetDistanceRange=data->offsetDistanceRange; return 1;
    }
    return 0;
}

#define FIND_COMMAND(out,work,id) do { out=0; if ((work)->resource!=0) { lineParameters *parameters=(work)->resource->parameters; if (parameters->wordCount>8) out=fldFindParameterBlock(&parameters->blocks,id); } } while (0)
#define SET_TARGET(out,work,command) do { out=0; if (command!=0) { \
    u32 expected=((u32)((command)->payload.target.keyCount*8+4))/4; s32 payloadWords=(command)->payloadWords; \
    (work)->blendFramesRemaining=0; (work)->alphaTarget=0; \
    if ((u32)payloadWords==expected && (work)->alphaKeys!=0 && (work)->alphaKeys->keyCount==(command)->payload.target.keyCount) { \
        (work)->blendFramesRemaining=(command)->payload.target.blendFrames; (work)->alphaTarget=&(command)->payload.target; out=1; } \
} } while (0)
/* NON_MATCHING: lineBeginTaskOffBlend - target-header validation temporaries and pointer registers differ */
void lineBeginTaskOffBlend(UnkTask *task,lineWork *work)
{
    s32 valid;
    lineParameterBlock *command;
    FIND_COMMAND(command,work,3); SET_TARGET(valid,work,command);
    if (valid) {
        if (task->unk19[0]==0) { work->blendFramesRemaining=1; lineStepAlphaKeyBlend(work); task->unk19[0]=2; }
        else { work->lineFlags|=8; work->stateAfterBlend=2; task->unk19[0]=3; }
    } else task->unk19[0]=2;
}
/* NON_MATCHING: lineBeginTaskOnBlend - target-header validation and follow-up command registers differ */
void lineBeginTaskOnBlend(UnkTask *task,lineWork *work)
{
    lineParameterBlock *next,*command;
    s32 valid;
    FIND_COMMAND(command,work,2); SET_TARGET(valid,work,command); FIND_COMMAND(next,work,5);
    if (valid && next!=0) {
        memCopy(work->alphaKeys->keys,work->alphaTarget->keys,work->alphaKeys->keyCount*8); work->alphaTarget=&next->payload.target;
        if (task->unk19[0]==0) { work->blendFramesRemaining=1; lineStepAlphaKeyBlend(work); task->unk19[0]=1; }
        else { work->lineFlags|=8; work->stateAfterBlend=1; task->unk19[0]=3; }
    } else task->unk19[0]=1;
}
/* NON_MATCHING: lineApplyParameterBlock - payload byte-count temporaries and allocation register allocation differ */
s32 lineApplyParameterBlock(lineWork *work,s16 kind,s16 payloadWords,lineParameterPayload *data)
{
    switch (kind) {
    /* [V] Kind 1 reaches the epilogue with the incoming work pointer in r3. */
    case 1: return (s32)work;
    case 4:
        if (((data->path.keyCount-1)*20+24)/4!=payloadWords) return 0;
        if (work->sequence!=0) { memFree(work->sequence); work->sequence=0; }
        work->sequence=animPathCreateSequence(&data->path,1); return 1;
    case 5: {
        u32 bytes=data->points.keyCount*8+4; s32 result=0;
        if ((u32)payloadWords==bytes/4 && work->sequence!=0) {
            lineValueKeyList *buffer;
            animPathBakeAlphaKeys(work->sequence,data->points.keys,data->points.keyCount); result=1; buffer=fn_801E1C7C(bytes);
            if (buffer!=0) { if (work->alphaKeys!=0) memFree(work->alphaKeys); work->alphaKeys=buffer; memCopy(buffer,&data->points,bytes); }
        }
        return result;
    }
    case 6: { s32 expected=(data->points.keyCount*8+4)/4;
        if (expected==payloadWords) { if (work->sequence!=0) animPathBakeScaleKeys(work->sequence,data->points.keys,data->points.keyCount); }
        return 0; }
    case 7:
        if (payloadWords>=1) { work->frameStep=data->speed; work->lineFlags|=4; return 1; } return 0;
    case 8: return lineApplyEmitterParameters(work,&data->emitter,payloadWords);
    default: return 0;
    }
}
s32 lineApplyParameters(lineWork *work)
{
    s32 remainingWords; lineParameterBlock *command; s32 result=0;
    if (work->resource!=0) {
        lineParameters *parameters=work->resource->parameters;
        if (parameters->wordCount>8) {
            remainingWords=parameters->wordCount-8; command=&parameters->blocks;
            do {
                s16 payloadWords,kind=command->kind;
                if (kind==0) break;
                payloadWords=command->payloadWords;
                if (kind!=2 && kind!=3) result=lineApplyParameterBlock(work,kind,payloadWords,&command->payload);
                command=fldGetNextParameterBlock(command,(s16)remainingWords); remainingWords-=payloadWords+1;
            } while (remainingWords>0 && result!=0);
        }
    }
    return result;
}
void lineCreateDefaultSequence(lineWork *work)
{
    linePathKeys *path=fn_801E1A74(1,sizeof(*path));
    if (path!=0) {
        lineVector direction; linePathKey *key; s32 keyIndex;
        calcForwardOffsetFromAngles(&direction,&work->angles,10.0f); path->frameCount=5; path->keyCount=3;
        key=path->keys; keyIndex=0; do { key->position.x=direction.x*keyIndex; key->position.y=direction.y*keyIndex; key->position.z=direction.z*keyIndex; key->scale=1.0f; key->alpha=0.0f; key++; keyIndex++; } while (keyIndex<3);
        if (((path->keyCount-1)*20+24)/4==16) {
            if (work->sequence!=0) { memFree(work->sequence); work->sequence=0; }
            work->sequence=animPathCreateSequence(path,1);
        }
        memFree(path);
    }
}
void lineUpdateChild(UnkTask *task)
{
    lineWork *work=task->unk24,*parentWork;
    lineSequence *curve;
    UnkTask *parent=task->unk8;
    if (!(parent->unk18&0x40)) { parentWork=parent->unk24; curve=parentWork->sequence; }
    else task->unk19[0]=255;
    switch (task->unk19[0]) {
    case 0: {
        f32 speed;
        if (work->childSpeedRange!=0.0f) work->childSpeedOrOffset.x+=work->childSpeedRange*(0.000030517578f*rand());
        speed=work->childSpeedOrOffset.x; if (0.001f>(f32)__fabs(speed)) speed=0.1f;
        work->frameStep=speed;
        work->frameTime=0.0f>work->frameStep ? (f32)curve->frameCount-1.0f : 0.0f;
        if (work->offsetDistance!=0.0f || work->offsetDistanceRange!=0.0f) {
            work->offsetDistance+=work->offsetDistanceRange*(0.000030517578f*rand());
            if (4.0f>8.0f*(0.000030517578f*rand())) work->offsetDistance=-work->offsetDistance;
            work->childSpeedOrOffset.x=work->offsetDirection.x*work->offsetDistance; work->childSpeedOrOffset.y=work->offsetDirection.y*work->offsetDistance; work->childSpeedOrOffset.z=work->offsetDirection.z*work->offsetDistance;
        } else { work->childSpeedOrOffset.z=0; work->childSpeedOrOffset.y=0; work->childSpeedOrOffset.x=0; }
        task->unk20=-200.0f; task->unk19[0]=1; break;
    }
    case 1:
        if (parentWork->lineFlags&2) {
            lineTextureList *saved,temporary;
            animPathSampleFrameLerp(&work->pivot,&work->scale,work->colorStorage,curve,work->frameTime);
            work->pivot.x+=work->childSpeedOrOffset.x; work->pivot.y+=work->childSpeedOrOffset.y; work->pivot.z+=work->childSpeedOrOffset.z;
            saved=work->textureList; work->textureList=&temporary; temporary.count=saved->count; temporary.entries=work->lineTextures->entries+work->childTextureOffset;
            actorDrawStaticModel(work); work->textureList=saved;
        }
        work->frameTime+=work->frameStep;
        if (0.0f>work->frameStep) { if (0.0f>work->frameTime) task->unk19[0]=2; }
        else if ((f32)curve->frameCount-1.0f<work->frameTime) task->unk19[0]=2;
        break;
    case 2: parentWork->activeChildCount--;
    default:
        work->textureList=0; work->motion=0; work->secondaryMotion=0; work->resource=0; work->sequence=0; mapReleaseTaskRecordAndCollider(task); break;
    case 254: break;
    }
}

#define CHANGE_TARGET() do { switch (scptTskConsumeActorTaskRequest(work)) { case 1: lineBeginTaskOnBlend(task,work); break; case 2: lineBeginTaskOffBlend(task,work); break; } } while (0)
void linePut(UnkTask *task)
{
    lineWork *work=task->unk24;
    if (fldEnvUpdateActorVisibility(work)!=0) work->lineFlags|=2; else work->lineFlags&=~2;
    switch (task->unk19[0]) {
    case 0: {
        lineTextureList *render=work->resource->textureList;
        if (render!=0) { if (render->count==0U) render=work->textureList; } else render=work->textureList;
        work->lineTextures=render; if (render!=0) texLoadTexList(render);
        work->usePivotTransform=1; work->billboard=1; work->frameStep=0; work->childSpeedRange=0; work->frameTime=0; work->sequence=0; work->alphaKeys=0;
        lineApplyParameters(work);
        switch (scptTskConsumeActorTaskRequest(work)) { case 0: break; case 1: lineBeginTaskOnBlend(task,work); break; case 2: lineBeginTaskOffBlend(task,work); break; }
        if (task->unk19[0]==0) {
            if (work->sequence!=0) task->unk19[0]=1;
            else { u8 next; lineCreateDefaultSequence(work); next=5; if (work->sequence!=0) next=1; task->unk19[0]=next; }
        }
        task->unk20=-200.0f; work->resource->parameters->flags|=1; break;
    }
    case 1:
        lineUpdateAndDraw(work); lineEmitChildren(task,work);
        switch (scptTskConsumeActorTaskRequest(work)) { case 0: break; case 1: lineBeginTaskOnBlend(task,work); break; case 2: lineBeginTaskOffBlend(task,work); break; }
        break;
    case 2:
        switch (scptTskConsumeActorTaskRequest(work)) { case 0: break; case 1: lineBeginTaskOnBlend(task,work); break; case 2: lineBeginTaskOffBlend(task,work); break; }
        work->lineFlags&=~2; break;
    case 3: task->unk19[0]=4;
    case 4:
        lineUpdateAndDraw(work); if (!(work->lineFlags&8)) task->unk19[0]=work->stateAfterBlend;
        if (task->unk19[0]!=2) lineEmitChildren(task,work); break;
    case 5: case 254: break;
    default:
        if (work->lineTextures!=0) texListRelease(work->lineTextures,0);
        if (work->sequence!=0) memFree(work->sequence);
        if (work->alphaKeys!=0) memFree(work->alphaKeys);
        mapReleaseTaskRecordAndCollider(task); break;
    }
}
