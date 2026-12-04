#include "game/field/fld_motion_tasks.h"

#pragma dont_inline on

typedef fldMotionTaskWork Work;
typedef motloopSequence Route;
typedef motloopSequenceStep Step;
typedef fldMotionTaskParameters Parameters;
typedef fldMotionTaskMotionTable Motions;
typedef motloopSavedState Saved;

extern u32 lbl_80310B3C[];
extern void fldActorReleaseTaskResources(UnkTask *);
extern void fldActorLoadTextures(Work *);
extern s32 fldEnvUpdateActorVisibility(Work *);
extern Saved *mapFindOrAllocPersistentData(u16,s32);
extern s32 scptTskConsumeActorTaskRequest(Work *);
extern void debugPrintf(char *,...);
extern s32 idmemWasNewAllocation(Saved *);
extern void actorDrawMotion(Work *);
extern void actorRecordModelWithCurrentState(Work *);
extern void actorSetMotionByIndex(s32,Work *,f32);
extern void motionSampleTranslationRotationAtFrame(fldMotionTaskMotion *,fldMotionTaskVector *,fldMotionTaskAngles *,f32);
extern void modelClearTextureClamp(void *);
extern void modelOffsetUv(void *,s16,s16,s16);
extern __declspec(section ".sdata2") const f32 modlightPercentSpeedScale[2];

const char motloopBadOptionsMessage[]="Bat Option Or motion:%d";
const char onemotionBadFlagMessage[]="BadSetFlag onemotion %d";
const char onemotionBadTaskDataMessage[]="BadTaskData onemotion %d";
__declspec(section ".rodata") const u32 lbl_802B24AC=0;

#define RESET_ROUTE(w,routeValue) do { \
    (w)->stepIndexOrCompletionFlag=0; (w)->stepDelayFrames=(routeValue)->steps[0].delayFrames; \
    actorSetMotionByIndex((routeValue)->steps[0].motionIndex,w,(f32)(routeValue)->steps[0].speedPercent/100.0f); \
    (w)->playbackSpeed=(w)->motionSpeed; (w)->motionSpeed=0.0f; (w)->repeatsRemaining=(routeValue)->steps[0].repeatCount; \
} while (0)
#define APPLY_WORK(w) do { \
    if ((w)->uvOffsetMode>=0) modelOffsetUv((w)->model,(w)->uOffset,(w)->vOffset,(w)->uvOffsetMode); \
    actorDrawMotion(w); \
} while (0)
#define COMMAND(w,out) do { \
    switch (scptTskConsumeActorTaskRequest(w)) { \
    case 1: actorSetMotionByIndex(0,w,(w)->playbackSpeed); (out)=2; break; \
    case 2: actorSetMotionByIndex(0,w,-(w)->playbackSpeed); (w)->motionSpeed=0.0f; (out)=3; break; \
    default: (out)=-1; break; \
    } \
} while (0)

s32 motloopAdvanceSequence(Work *work)
{
    s32 running=1;
    if (work->stepDelayFrames<=0) {
        work->motionSpeed=work->playbackSpeed;
        if (work->motionWrapped==1) {
            if (work->repeatsRemaining>0) {
                work->motionFrame=0.0f; --work->repeatsRemaining;
                if (work->repeatsRemaining==0) {
                    Route *route=work->motionSequence;
                    Step *step=route->steps;
                    ++work->stepIndexOrCompletionFlag;
                    if (route->stepCount>work->stepIndexOrCompletionFlag) {
                        step+=work->stepIndexOrCompletionFlag;
                        actorSetMotionByIndex(step->motionIndex,work,(f32)step->speedPercent/100.0f);
                        work->playbackSpeed=work->motionSpeed;
                        if (step->delayFrames>0) work->motionSpeed=0.0f;
                        work->stepDelayFrames=step->delayFrames; work->repeatsRemaining=step->repeatCount;
                    } else {
                        running=0; work->motionFrame=(f32)work->motion->frameCount-1.0f;
                        work->motionSpeed=0.0f; work->playbackSpeed=0.0f;
                    }
                }
            } else work->motionWrapped=0;
        }
    } else --work->stepDelayFrames;
    return running;
}

#pragma dont_inline off

static inline void resetRoute(Work *work)
{
    Route *route=work->motionSequence;
    RESET_ROUTE(work,route);
}

s32 motloopApplyTaskRequest(UnkTask *task)
{
    Work *work;
    switch (scptTskConsumeActorTaskRequest(task->unk24)) {
    case 1: {
        work=task->unk24;
        if (task->unk19[0]!=1) {
            resetRoute(work);
        }
        work->motionSpeed=work->playbackSpeed; work->savedTaskState=3; task->unk19[0]=3; return 1;
    }
    case 2: {
        work=task->unk24;
        resetRoute(work);
        work->savedTaskState=4; task->unk19[0]=4; return 1;
    }
    }
    return 0;
}

#pragma dont_inline on

/* NON_MATCHING: motloopInit - entry-index load precedes the positive-count branch after permuter and three source-shape probes; validation and initialization reviewed. */
void motloopInit(UnkTask *task)
{
    Work *work;
    Parameters *params;
    Motions *motions;
    Route *route;
    s32 optionCount,index,available,remaining;
    void **entries;
    fldMotionTaskResource *resource;
    task->unk19[0]=5; work=task->unk24; fldActorLoadTextures(work);
    resource=work->resource;
    if (!resource) return;
    params=resource->parameters; if (!params) return;
    motions=resource->motions; if (!motions) return;
    optionCount=params->optionCount;
    if (optionCount<15) return;
    route=&params->callbackOptions; remaining=route->stepCount;
    if (optionCount!=15+4*(remaining-1)) return;
    index=route->steps[0].motionIndex;
    if (remaining<=0) return;
    available=motions->count; entries=motions->entries;
    /* [V] The reference does not advance index or the entry pointer in this loop. */
    do {
        if (available<=index || !entries[index]) break;
        --remaining;
    } while (remaining>0);
    if (remaining!=0) return;
    work->motionSequence=route;
    if (route->unk0!=0 || route->unk4!=0) {
        modelClearTextureClamp(work->model);
        if (route->unk0!=0 && route->unk4==0) work->uvOffsetMode=0;
        else if (route->unk0==0 && route->unk4!=0) work->uvOffsetMode=1;
        else work->uvOffsetMode=2;
        work->uOffset=route->unk0; work->vOffset=route->unk4;
    } else work->uvOffsetMode=-1;
    route=work->motionSequence; RESET_ROUTE(work,route);
    work->savedTaskState=0; task->unk19[0]=1;
    work=task->unk24;
    {
        Saved *saved=mapFindOrAllocPersistentData(work->resource->id,4);
        if (!idmemWasNewAllocation(saved)) {
            if (saved->taskState==4) task->unk19[0]=4;
            else if (saved->taskState==3) {
                Step *last=work->motionSequence->steps;
                work->stepIndexOrCompletionFlag=work->motionSequence->stepCount-1;
                last+=work->stepIndexOrCompletionFlag; work->stepDelayFrames=0;
                actorSetMotionByIndex(last->motionIndex,work,(f32)last->speedPercent/100.0f);
                work->motionFrame=(u32)(work->motion->frameCount-1);
                if (last->repeatCount>0) work->repeatsRemaining=0; else work->repeatsRemaining=-1;
                task->unk19[0]=3;
            }
        }
    }
    motloopApplyTaskRequest(task);
}

void motloop(UnkTask *task)
{
    Work *work=task->unk24;
    switch (task->unk19[0]) {
    case 0: case 254: motloopInit(task); break;
    case 1:
        fldEnvUpdateActorVisibility(work);
        if (motloopApplyTaskRequest(task)) {
            if (task->unk19[0]==4) break;
        } else { APPLY_WORK(work); break; }
        /* fall through */
    case 2:
        APPLY_WORK(work);
        if (!motloopAdvanceSequence(work)) task->unk19[0]=1;
        break;
    case 3:
        fldEnvUpdateActorVisibility(work);
        if (motloopApplyTaskRequest(task) && task->unk19[0]==4) break;
        APPLY_WORK(work);
        if (!motloopAdvanceSequence(work)) task->unk19[0]=1;
        break;
    case 4: motloopApplyTaskRequest(task); break;
    case 5: debugPrintf((char *)motloopBadOptionsMessage,work->objectId); break;
    default: {
        Saved *saved=mapFindOrAllocPersistentData(work->resource->id,4);
        if (saved) saved->taskState=work->savedTaskState;
        fldActorReleaseTaskResources(task); break;
    }
    }
}

s8 onemotionInitFromTaskData(Work *work)
{
    Parameters *params;
    s32 optionCount;
    s8 state=4;
    fldActorLoadTextures(work);
    if (work->resource && (params=work->resource->parameters) && (optionCount=params->optionCount)>8) {
        s32 flag=params->callbackOptions.unk0;
        if (flag==-1 || (flag>=0x600 && flag<=0x77F)) { work->stepIndexOrCompletionFlag=flag; state=1; }
        else debugPrintf((char *)onemotionBadFlagMessage,flag);
        work->playbackSpeed=(f32)(optionCount>9 ? params->callbackOptions.unk4:100)/100.0f;
    }
    if (state!=4) {
        s32 command;
        COMMAND(work,command);
        command=(s8)command;
        if (command>0) state=command;
        else { work->motionFrame=0.0f; work->motionSpeed=0.0f; }
    } else debugPrintf((char *)onemotionBadTaskDataMessage,work->objectId);
    return state;
}

void onemotion(UnkTask *task)
{
    Work *work=task->unk24;
    fldEnvUpdateActorVisibility(work);
    if (task->unk19[0]>=1 && task->unk19[0]<=3) {
        s8 command;
        COMMAND(work,command);
        if (command>0) task->unk19[0]=command;
    }
    switch (task->unk19[0]) {
    case 0: case 254: task->unk19[0]=onemotionInitFromTaskData(work); break;
    case 1: actorDrawMotion(work); break;
    case 2:
        actorDrawMotion(work);
        if (work->motionWrapped==1) {
            s32 flag=work->stepIndexOrCompletionFlag;
            if (flag>=0x600) lbl_80310B3C[(u32)flag>>5]|=1U<<(flag&31);
            actorSetMotionByIndex(0,work,-work->playbackSpeed); work->motionSpeed=0.0f; task->unk19[0]=3;
        }
        break;
    case 3: actorDrawMotion(work); break;
    default: fldActorReleaseTaskResources(task); break;
    }
}

void modlight(UnkTask *task)
{
    Work *work=task->unk24;
    fldEnvUpdateActorVisibility(work);
    switch (task->unk19[0]) {
    case 0: case 254:
        if (work->motion) {
            s32 speed;
            work->usePivotTransform=1;
            work->pivotTranslation.z=0.0f; work->pivotTranslation.y=0.0f; work->pivotTranslation.x=0.0f; work->motionFrame=0.0f;
            motionSampleTranslationRotationAtFrame(work->motion,&work->pivotTranslation,&work->pivotRotation,0.0f);
            speed=work->resource->parameters->optionCount>8 ? work->resource->parameters->callbackOptions.unk0:0;
            if (speed<=0) speed=100;
            work->motionSpeed=modlightPercentSpeedScale[0]*speed; task->unk19[0]=2;
        } else task->unk19[0]=1;
        work->unk4=0; break;
    case 1: actorRecordModelWithCurrentState(work); break;
    case 2:
        actorRecordModelWithCurrentState(work); work->motionFrame+=work->motionSpeed;
        if (work->motionFrame>(f32)(u32)(work->motion->frameCount-1)) work->motionFrame=0.0f;
        motionSampleTranslationRotationAtFrame(work->motion,&work->pivotTranslation,&work->pivotRotation,work->motionFrame); break;
    default: fldActorReleaseTaskResources(task); break;
    }
}

__declspec(section ".sdata2") const f32 modlightPercentSpeedScale[2]={0.01f,0.0f};
