#include "game/field/fld_sound_filter.h"

#pragma dont_inline on

extern UnkTask *lbl_8034759C;
extern fldSfilterPlayerView *lbl_80347450;
extern struct { fldSfilterVector position,direction; } lbl_803119E0;
extern struct { u8 unk0[0x1618]; u32 soundEmitterIds[256]; } lbl_8030CEA0;
extern f32 lbl_80347510;
extern s32 lbl_80346D94;
extern u32 lbl_80346C34;
extern UnkTask *taskCreateAfterParent(UnkTask *,UnkTaskCallback);
extern void taskRequestDestroy(UnkTask *);
extern void *fn_801E1C7C(u32),*fn_801E1A74(s32,u32),*memCallocField(s32,u32);
extern void *memset(void *,s32,u32),*memcpy(void *,const void *,u32);
extern void memFreeField(void *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *),scptTskInit(UnkTask *);
extern void scptTskReleaseActor(fldSfilterActorWork *);
extern s32 rand(void),mapIsSkyTravelScene(void);
extern s32 sndIsHandleActive(u32);
extern void sndStopHandle(u32),sndSetHandleVolume(u32,s32),sndUpdatePanTableStub(u8 *);
extern u32 sndPlaySequence(s32,s32,s32);
extern void *taskGetWorkById(u32),*scptTskGetControlledActor(void *);
extern void effGetNodeTransformWithOffset(void *,s32,fldSfilterVector *,s32,fldSfilterVector *,s32,s32);
extern f32 njScalor(fldSfilterVector *),fn_80291A5C(f32),njSin(s32),njCos(s32);
extern f64 atan2(f64,f64),pow(f64,f64),__fabs(f64);
extern f32 priorityToDepth(f32);
extern void texLoadTexList(fldSfilterTextureListView *),texListRelease(fldSfilterTextureListView *,s32);
extern void collisionSnapPointToSurface(fldSfilterVector *,fldSfilterGroundContactView *);
extern void fn_80296E4C(s32),fn_80296DC8(s32),fn_80296EEC(s32,s32,s32),fn_80297DC8(u32);
extern void fn_80291064(fldSfilterVertex *,s32,s32);
extern s32 scptTskConsumeActorTaskRequest(fldSfilterActorWork *);
typedef struct fldSfilterDrawStateView { u8 unk0[0x1C]; s32 sourceBlend,destinationBlend; } fldSfilterDrawStateView;
extern void drawStateInitDefault(fldSfilterDrawStateView *),drawStatePush(fldSfilterDrawStateView *),drawStatePop(s32);

sndEmitterRequest sndEmitterRequests[3];
u8 sndPreviousEmitterPan[8],sndEmitterPan[8];
u32 sndEmitterSerialCounter;
UnkTask *sndEmitterTaskHead;

#define AUDIO(task) ((sndEmitterWork *)(task)->unk24)
#define CLEAR_QUEUE() do { sndEmitterRequests[0].task=0; sndEmitterRequests[0].request=0; sndEmitterRequests[1].task=0; sndEmitterRequests[1].request=0; sndEmitterRequests[2].task=0; sndEmitterRequests[2].request=0; } while (0)
#define SERIAL(work) do { if (++sndEmitterSerialCounter==0) sndEmitterSerialCounter=1; (work)->serialId=sndEmitterSerialCounter; } while (0)
#define LINK(task) do { AUDIO(task)->previousTask=0; AUDIO(task)->nextTask=sndEmitterTaskHead; if (sndEmitterTaskHead!=0) AUDIO(sndEmitterTaskHead)->previousTask=task; sndEmitterTaskHead=task; } while (0)
#define UNLINK(task) do { if (AUDIO(task)->previousTask==0) sndEmitterTaskHead=AUDIO(task)->nextTask; else AUDIO(AUDIO(task)->previousTask)->nextTask=AUDIO(task)->nextTask; if (AUDIO(task)->nextTask!=0) AUDIO(AUDIO(task)->nextTask)->previousTask=AUDIO(task)->previousTask; } while (0)
#define REMOVE_QUEUE(task) do { s32 j; for (j=0;j<3;j++) if (sndEmitterRequests[j].task==task) { sndEmitterRequests[j].task=0; sndEmitterRequests[j].request=0; break; } } while (0)
#define OBJECT_POSITION(work,out,input) do { \
    void *object; if ((work)->ownerTask!=0) object=(work)->ownerTask->unk24; else object=taskGetWorkById((work)->packedSourceParameters>>16); \
    if (object==0 && mapIsSkyTravelScene()!=0) return -127; \
    object=scptTskGetControlledActor(object); input.x=(work)->sourceOffset.x; input.y=(work)->sourceOffset.y; input.z=(work)->sourceOffset.z; \
    effGetNodeTransformWithOffset(object,3,&out,0,&input,0,1); \
} while (0)

void sndAttachPositionalHandle(u32 handle,u32 volume,s8 panChannel,UnkTask *ownerTask,f32 x,f32 y,f32 z,f32 radius)
{
    UnkTask *task=taskCreateAfterParent(lbl_8034759C,sndUpdateAttachedHandleTask);
    task->unk24=fn_801E1C7C(sizeof(sndEmitterWork));
    AUDIO(task)->soundHandle=handle; AUDIO(task)->unk8=0; AUDIO(task)->bank=0; AUDIO(task)->sequence=0; AUDIO(task)->packedSourceParameters=volume;
    AUDIO(task)->panChannel=panChannel; AUDIO(task)->stopIfInaudible=0; AUDIO(task)->sourceOffset.x=x; AUDIO(task)->sourceOffset.y=y; AUDIO(task)->sourceOffset.z=z; AUDIO(task)->radius=radius;
    AUDIO(task)->targetVolume=0.0f; AUDIO(task)->currentVolume=0.0f; AUDIO(task)->volumeStep=0.0f; AUDIO(task)->ownerTask=ownerTask; LINK(task);
    AUDIO(task)->fadeFramesRemaining=0.0f; AUDIO(task)->updateCounter=0;
    AUDIO(task)->targetVolume=sndCalcAttachedHandleVolume(AUDIO(task)); AUDIO(task)->currentVolume=AUDIO(task)->targetVolume; AUDIO(task)->volumeStep=0.0f;
    sndSetHandleVolume(AUDIO(task)->soundHandle,(s32)(AUDIO(task)->currentVolume-128.0));
}
/* NON_MATCHING: sndUpdateAttachedHandleTask - instructions match after the zero temporary probe; 1.0f and 12.0f pool slots remain reversed */
void sndUpdateAttachedHandleTask(UnkTask *task)
{
    sndEmitterWork *work=AUDIO(task);
    f32 zero;
    if ((task->unk18&0x20) || (work->ownerTask->unk18&0x40)) task->unk19[0]=255;
    zero=0.0f;
    switch (task->unk19[0]) {
    case 0: case 254: SERIAL(work); task->unk19[0]=10;
    case 10: {
        f32 fade,remaining,duration=12.0f;
        if (sndIsHandleActive(work->soundHandle)==0) { task->unk19[0]=255; break; }
        fade=1.0f;
        remaining=AUDIO(task)->fadeFramesRemaining;
        if (remaining!=zero) { AUDIO(task)->fadeFramesRemaining=remaining-1.0f; if (AUDIO(task)->fadeFramesRemaining==zero) task->unk19[0]=255; fade=AUDIO(task)->fadeFramesRemaining/duration; }
        if (!(AUDIO(task)->updateCounter&3)) {
            f32 target=sndCalcAttachedHandleVolume(work);
            if (target!=work->targetVolume) { work->targetVolume=target; work->volumeStep=(work->targetVolume-work->currentVolume)/duration; }
            if (work->volumeStep!=zero) { work->currentVolume+=work->volumeStep; if (work->currentVolume<=0.5+work->targetVolume && work->currentVolume>=work->targetVolume-0.5) { work->currentVolume=work->targetVolume; work->volumeStep=0.0f; } }
            if (work->volumeStep!=zero || 1.0!=fade) sndSetHandleVolume(work->soundHandle,(s32)(work->currentVolume*fade-127.0));
        }
        AUDIO(task)->updateCounter++; break;
    }
    case 255:
        if (sndIsHandleActive(work->soundHandle)==1) sndStopHandle(work->soundHandle);
        UNLINK(task); task->unk18|=0x40; break;
    }
}
s32 sndCalcAttachedHandleVolume(sndEmitterWork *work)
{
    extern const f32 lbl_8034AB24;
    fldSfilterVector sourcePosition,sourceOffset,listenerOffset;
    f32 distance;
    s32 baseVolume=work->packedSourceParameters+127;
    OBJECT_POSITION(work,sourcePosition,sourceOffset);
    listenerOffset.x=lbl_803119E0.position.x-sourcePosition.x; listenerOffset.y=lbl_803119E0.position.y-sourcePosition.y; listenerOffset.z=lbl_803119E0.position.z-sourcePosition.z;
    distance=njScalor(&listenerOffset);
    if (work->panChannel>=0) {
        f32 bearing=atan2(sourcePosition.x-lbl_803119E0.position.x,sourcePosition.z-lbl_803119E0.position.z);
        f32 facing=atan2(lbl_803119E0.direction.x,lbl_803119E0.direction.z);
        s32 pan=(s32)(127.0f*(0.5f*(lbl_8034AB24-njSin((s32)(10430.381f*facing)-(s32)(10430.381f*bearing)))));
        if (work->panChannel<2) {
            sndPreviousEmitterPan[work->panChannel]=sndEmitterPan[work->panChannel]; sndEmitterPan[work->panChannel]=(pan^127)+128;
            if (sndPreviousEmitterPan[work->panChannel]!=sndEmitterPan[work->panChannel]) sndUpdatePanTableStub(sndEmitterPan);
        }
    }
    if (distance>=0.0f && work->radius>=0.0f) {
        f32 range=2.0f*work->radius;
        s32 scaled=(s32)(((f32)baseVolume*(range-distance))/range);
        s32 volume=(s32)((f32)scaled*(lbl_8034AB24-lbl_80347510));
        s32 lower=volume>20 ? volume : 20;
        return lower<255 ? lower : 255;
    }
    return 0;
}
/* NON_MATCHING: sndCalcPlayerEmitterVolume - an extra move follows the initial volume sign extension after the permuter and three narrowing probes */
s32 sndCalcPlayerEmitterVolume(sndEmitterWork *work)
{
    extern const f32 lbl_8034AB24;
    fldSfilterVector sourcePosition,sourceOffset;
    u8 packedVolume;
    f32 distanceSquaredY,distanceSquaredX,distanceSquaredZ,distanceSquared;
    s32 volume;
    if (lbl_80347450!=0) {
        void *object=taskGetWorkById(work->packedSourceParameters>>16);
        if (object==0 && mapIsSkyTravelScene()!=0) return -127;
        object=scptTskGetControlledActor(object); sourceOffset.x=work->sourceOffset.x; sourceOffset.y=work->sourceOffset.y; sourceOffset.z=work->sourceOffset.z;
        effGetNodeTransformWithOffset(object,3,&sourcePosition,0,&sourceOffset,0,1);
        distanceSquaredY=pow(lbl_80347450->position.y-sourcePosition.y,2.0); distanceSquaredX=pow(lbl_80347450->position.x-sourcePosition.x,2.0); distanceSquaredZ=pow(lbl_80347450->position.z-sourcePosition.z,2.0);
        distanceSquared=distanceSquaredZ+(distanceSquaredX+distanceSquaredY);
    } else distanceSquared=-1.0f;
    packedVolume=work->packedSourceParameters; volume=(s8)packedVolume;
    if (distanceSquared>=0.0f && work->radius>=0.0f) {
        if (distanceSquared>(f32)pow(work->radius,2.0)) volume=-127;
        else { f32 radius=work->radius; volume=(s8)((lbl_8034AB24+(volume+126)*((radius-fn_80291A5C(distanceSquared))/radius))-127.0f); }
    }
    return volume;
}

#define REGISTER_ID(work) do { u32 index=((work)->packedSourceParameters>>8)&255; if (index!=0) lbl_8030CEA0.soundEmitterIds[index]=(work)->serialId; } while (0)
void sndUpdatePlayerEmitterTask(UnkTask *task)
{
    sndEmitterWork *work;
    s32 isLastTask=0;
    if (task->unk18&0x20) task->unk19[0]=255;
    work=AUDIO(task); if (work->previousTask==0) CLEAR_QUEUE(); if (work->nextTask==0) isLastTask=1;
    switch (task->unk19[0]) {
    case 0: case 254: {
        u8 idSlot;
        SERIAL(work); idSlot=(work->packedSourceParameters>>8)&255;
        if (idSlot!=0) lbl_8030CEA0.soundEmitterIds[idSlot]=work->serialId;
        task->unk19[0]=5;
    }
    case 5: {
        s32 volume=sndCalcPlayerEmitterVolume(work);
        if ((s8)volume>-127 && (work->soundHandle==0 || (s8)volume!=work->lastVolume)) { work->lastVolume=volume; sndRequestEmitterSlot(task,1); }
        break;
    }
    case 10: {
        s32 volume;
        if (sndIsHandleActive(work->soundHandle)==0) { work->soundHandle=0; task->unk19[0]=5; break; }
        volume=sndCalcPlayerEmitterVolume(work);
        if ((s8)volume==-127) { sndStopHandle(work->soundHandle); work->soundHandle=0; task->unk19[0]=5; break; }
        if (__fabs((f64)((s8)volume-work->lastVolume))>=2.0) { work->lastVolume=volume; sndRequestEmitterSlot(task,2); } else sndRequestEmitterSlot(task,3);
        break;
    }
    case 255:
        if (work->soundHandle>=2 && sndIsHandleActive(work->soundHandle)==1) { sndStopHandle(work->soundHandle); work->soundHandle=0; }
        REMOVE_QUEUE(task); UNLINK(task); task->unk18|=0x40; break;
    }
    if (isLastTask) sndFlushEmitterRequests();
}

void sndCreatePlayerEmitterTask(s32 group,u8 bank,u8 sequence,u8 volume,u32 objectId,u8 idSlot,f32 x,f32 y,f32 z,f32 radius)
{
    UnkTask *task=taskCreateAfterParent(lbl_8034759C,sndUpdatePlayerEmitterTask);
    task->unk24=fn_801E1A74(1,sizeof(sndEmitterWork));
    AUDIO(task)->soundHandle=0; AUDIO(task)->unk8=group; AUDIO(task)->bank=bank; AUDIO(task)->sequence=sequence; AUDIO(task)->panChannel=-1; AUDIO(task)->stopIfInaudible=0;
    AUDIO(task)->packedSourceParameters=volume; AUDIO(task)->packedSourceParameters|=(u32)idSlot<<8; AUDIO(task)->packedSourceParameters|=objectId<<16;
    AUDIO(task)->sourceOffset.x=x; AUDIO(task)->sourceOffset.y=y; AUDIO(task)->sourceOffset.z=z; AUDIO(task)->radius=radius; AUDIO(task)->lastVolume=-127; AUDIO(task)->ownerTask=0; LINK(task);
}
void sndUpdateOwnerEmitterTask(UnkTask *task)
{
    sndEmitterWork *work=AUDIO(task);
    s32 isLastTask=0;
    if ((task->unk18&0x20) || (work->ownerTask->unk18&0x40)) task->unk19[0]=255;
    if (work->previousTask==0) CLEAR_QUEUE(); if (work->nextTask==0) isLastTask=1;
    switch (task->unk19[0]) {
    case 0: case 254: SERIAL(work); task->unk19[0]=5;
    case 5: {
        s32 volume=sndCalcCameraEmitterVolume(work);
        if ((s8)volume>-127 && (s8)volume!=work->lastVolume) {
            work->soundHandle=sndPlaySequence(15,work->bank,work->sequence); sndSetHandleVolume(work->soundHandle,volume); work->lastVolume=volume;
            work->unk12=(s32)(2.0f*(0.000030517578f*rand()))+1; task->unk19[0]=10;
        } else if (work->stopIfInaudible!=0) task->unk19[0]=255;
        break;
    }
    case 10: {
        s32 volume;
        if (sndIsHandleActive(work->soundHandle)==0) { task->unk19[0]=255; break; }
        volume=sndCalcCameraEmitterVolume(work);
        if (__fabs((f64)((s8)volume-work->lastVolume))>=2.0) { sndSetHandleVolume(work->soundHandle,volume); work->lastVolume=volume; }
        if (work->panChannel!=-1) sndUpdatePanTableStub(sndEmitterPan);
        if ((s8)volume==-127) { sndStopHandle(work->soundHandle); work->soundHandle=0; task->unk19[0]=5; }
        break;
    }
    case 255:
        if (work->soundHandle>=2 && sndIsHandleActive(work->soundHandle)==1) sndStopHandle(work->soundHandle);
        UNLINK(task); task->unk18|=0x40; break;
    }
    if (isLastTask) sndFlushEmitterRequests();
}
void sndCreateOwnerEmitterTask(s32 group,u8 bank,u8 sequence,s8 volume,UnkTask *ownerTask,f32 x,f32 y,f32 z,f32 radius)
{
    UnkTask *task=taskCreateAfterParent(lbl_8034759C,sndUpdateOwnerEmitterTask);
    task->unk24=fn_801E1A74(1,sizeof(sndEmitterWork));
    AUDIO(task)->soundHandle=0; AUDIO(task)->unk8=group; AUDIO(task)->bank=bank; AUDIO(task)->sequence=sequence; AUDIO(task)->packedSourceParameters=volume;
    AUDIO(task)->panChannel=-1; AUDIO(task)->stopIfInaudible=1; AUDIO(task)->sourceOffset.x=x; AUDIO(task)->sourceOffset.y=y; AUDIO(task)->sourceOffset.z=z;
    AUDIO(task)->radius=radius; AUDIO(task)->lastVolume=-127; AUDIO(task)->ownerTask=ownerTask; LINK(task);
}
/* NON_MATCHING: sndFlushEmitterRequests - request-switch branches and volume argument load scheduling differ */
void sndFlushEmitterRequests(void)
{
    s32 slotIndex;
    for (slotIndex=0;slotIndex<3;slotIndex++) {
        sndEmitterRequest *entry=&sndEmitterRequests[slotIndex];
        if (entry->task!=0) {
            sndEmitterWork *work;
            if (entry->task->unk18&0x40) { entry->task=0; entry->request=0; continue; }
            work=AUDIO(entry->task);
            switch (entry->request) {
            case 1:
                if (sndIsHandleActive(work->soundHandle)==0 || work->soundHandle<=2) { work->soundHandle=sndPlaySequence(-1,work->bank,work->sequence); entry->task->unk19[0]=10; }
                sndSetHandleVolume(work->soundHandle,(u8)work->lastVolume); entry->request=2; break;
            case 2: sndSetHandleVolume(work->soundHandle,(u8)work->lastVolume); break;
            }
        }
    }
}
s32 sndRequestEmitterSlot(UnkTask *task,s32 request)
{
    s32 slotIndex;
    for (slotIndex=0;slotIndex<3;slotIndex++) if (sndEmitterRequests[slotIndex].task==0) { sndEmitterRequests[slotIndex].task=task; sndEmitterRequests[slotIndex].request=request; return 1; }
    for (slotIndex=0;slotIndex<3;slotIndex++) if (AUDIO(sndEmitterRequests[slotIndex].task)->lastVolume<AUDIO(task)->lastVolume) {
        if (sndEmitterRequests[slotIndex].request==2 || sndEmitterRequests[slotIndex].request==3) {
            if (sndIsHandleActive(AUDIO(sndEmitterRequests[slotIndex].task)->soundHandle)!=0) sndStopHandle(AUDIO(sndEmitterRequests[slotIndex].task)->soundHandle);
            sndEmitterRequests[slotIndex].task->unk19[0]=5; AUDIO(sndEmitterRequests[slotIndex].task)->soundHandle=0;
        }
        sndEmitterRequests[slotIndex].task=task; sndEmitterRequests[slotIndex].request=request; return 1;
    }
    if (AUDIO(task)->soundHandle>2 && request!=1 && sndIsHandleActive(AUDIO(task)->soundHandle)!=0) sndStopHandle(AUDIO(task)->soundHandle);
    task->unk19[0]=5; return 0;
}
void sndStopEmitterBySerialId(u32 serialId)
{
    UnkTask *nextTask,*task;
    if (serialId!=0) for (task=sndEmitterTaskHead;task!=0;) {
        sndEmitterWork *work=AUDIO(task); nextTask=work->nextTask;
        if (work->serialId==serialId) { taskRequestDestroy(task); break; } task=nextTask;
    }
}
/* NON_MATCHING: sndCalcCameraEmitterVolume - A redundant signed-byte extension remains at return; volume is already narrowed before returning. */
s32 sndCalcCameraEmitterVolume(sndEmitterWork *work)
{
    extern const f32 lbl_8034AB24;
    fldSfilterVector sourcePosition,sourceOffset;
    u8 packedVolume;
    f32 distanceSquaredY,distanceSquaredX,distanceSquaredZ,distanceSquared;
    s8 volume;
    OBJECT_POSITION(work,sourcePosition,sourceOffset);
    distanceSquaredY=pow(lbl_803119E0.position.y-sourcePosition.y,2.0); distanceSquaredX=pow(lbl_803119E0.position.x-sourcePosition.x,2.0); distanceSquaredZ=pow(lbl_803119E0.position.z-sourcePosition.z,2.0); distanceSquared=distanceSquaredZ+(distanceSquaredX+distanceSquaredY);
    if (work->panChannel>=0) {
        f32 bearing=atan2(sourcePosition.x-lbl_803119E0.position.x,sourcePosition.z-lbl_803119E0.position.z);
        f32 facing=atan2(lbl_803119E0.direction.x,lbl_803119E0.direction.z);
        s32 pan=(s32)(127.0f*(0.5f*(lbl_8034AB24-njSin((s32)(10430.381f*facing)-(s32)(10430.381f*bearing)))));
        if (work->panChannel<2) sndEmitterPan[work->panChannel]=pan;
    }
    packedVolume=work->packedSourceParameters; volume=packedVolume;
    if (distanceSquared>=0.0f && work->radius>=0.0f) {
        if (distanceSquared>(f32)pow(work->radius,2.0)) volume=-127;
        else { f32 radius=work->radius; volume=(s32)((lbl_8034AB24+(volume+126)*((radius-fn_80291A5C(distanceSquared))/radius))-127.0f); }
    }
    return volume;
}
void sndUpdateCameraEmitterTask(UnkTask *task)
{
    sndEmitterWork *work;
    s32 isLastTask=0;
    if (task->unk18&0x20) task->unk19[0]=255;
    work=AUDIO(task); if (work->previousTask==0) CLEAR_QUEUE(); if (work->nextTask==0) isLastTask=1;
    switch (task->unk19[0]) {
    case 0: case 254: {
        u8 idSlot;
        SERIAL(work); idSlot=(work->packedSourceParameters>>8)&255;
        if (idSlot!=0) lbl_8030CEA0.soundEmitterIds[idSlot]=work->serialId;
        task->unk19[0]=5;
    }
    case 5: {
        s32 volume=sndCalcCameraEmitterVolume(work);
        if ((s8)volume>-127 && (s8)volume!=work->lastVolume) { work->lastVolume=volume; sndRequestEmitterSlot(task,1); }
        break;
    }
    case 10: {
        s32 volume;
        if (sndIsHandleActive(work->soundHandle)==0) { work->soundHandle=0; task->unk19[0]=5; break; }
        volume=sndCalcCameraEmitterVolume(work);
        if ((s8)volume==-127) { sndStopHandle(work->soundHandle); work->soundHandle=0; task->unk19[0]=5; break; }
        if (__fabs((f64)((s8)volume-work->lastVolume))>=2.0) { work->lastVolume=volume; sndRequestEmitterSlot(task,2); } else sndRequestEmitterSlot(task,3);
        break;
    }
    case 255:
        if (work->soundHandle>=2 && sndIsHandleActive(work->soundHandle)==1) sndStopHandle(work->soundHandle);
        REMOVE_QUEUE(task); UNLINK(task); task->unk18|=0x40; break;
    }
    if (isLastTask) { sndFlushEmitterRequests(); CLEAR_QUEUE(); }
}
void sndCreateCameraEmitterTask(s32 group,u8 bank,u8 sequence,s8 volume,u32 objectId,u8 idSlot,f32 x,f32 y,f32 z,f32 radius)
{
    UnkTask *task=taskCreateAfterParent(lbl_8034759C,sndUpdateCameraEmitterTask);
    task->unk24=fn_801E1A74(1,sizeof(sndEmitterWork));
    AUDIO(task)->soundHandle=0; AUDIO(task)->unk8=group; AUDIO(task)->bank=bank; AUDIO(task)->sequence=sequence;
    AUDIO(task)->packedSourceParameters=volume; AUDIO(task)->packedSourceParameters|=(u32)idSlot<<8; AUDIO(task)->packedSourceParameters|=objectId<<16;
    AUDIO(task)->panChannel=-1; AUDIO(task)->stopIfInaudible=0; AUDIO(task)->sourceOffset.x=x; AUDIO(task)->sourceOffset.y=y; AUDIO(task)->sourceOffset.z=z;
    AUDIO(task)->radius=radius; AUDIO(task)->lastVolume=-127; AUDIO(task)->ownerTask=0; LINK(task);
}
void sndDestroyAllEmitterTasks(void)
{
    UnkTask *task=sndEmitterTaskHead;
    while (task!=0) { UnkTask *nextTask=AUDIO(task)->nextTask; taskRequestDestroy(task); task=nextTask; }
    memset(sndEmitterPan,0x40,8); memset(sndPreviousEmitterPan,0x40,8);
}
void sndInitEmitterTasks(void)
{
    sndEmitterTaskHead=0; sndEmitterSerialCounter=0; sndEmitterRequests[0].request=0; sndEmitterRequests[0].task=0;
    sndEmitterRequests[1].request=0; sndEmitterRequests[1].task=0; sndEmitterRequests[2].request=0; sndEmitterRequests[2].task=0;
    memset(sndEmitterPan,0x40,8); memset(sndPreviousEmitterPan,0x40,8);
}
void sndUpdateSequenceTask(UnkTask *task)
{
    s32 isLastTask=0;
    sndEmitterWork *work;
    if (task->unk18&0x20) task->unk19[0]=255;
    work=AUDIO(task); if (work->previousTask==0) CLEAR_QUEUE(); if (work->nextTask==0) isLastTask=1;
    switch (task->unk19[0]) {
    case 0: case 254: work->soundHandle=sndPlaySequence(-1,work->bank,work->sequence); work->serialId=0; task->unk19[0]=10; break;
    case 10: if (sndIsHandleActive(work->soundHandle)==0) task->unk19[0]=255; break;
    case 255: if (sndIsHandleActive(work->soundHandle)==1) sndStopHandle(work->soundHandle); UNLINK(task); task->unk18|=0x40; break;
    }
    if (isLastTask) { sndFlushEmitterRequests(); CLEAR_QUEUE(); }
}
void sndCreateSequenceTask(s32 group,u8 bank,u8 sequence,u32 volume,f32 x,f32 y,f32 z)
{
    UnkTask *task=taskCreateAfterParent(lbl_8034759C,sndUpdateSequenceTask);
    task->unk24=fn_801E1A74(1,sizeof(sndEmitterWork));
    AUDIO(task)->soundHandle=0; AUDIO(task)->unk8=group; AUDIO(task)->bank=bank; AUDIO(task)->sequence=sequence; AUDIO(task)->packedSourceParameters=volume;
    AUDIO(task)->panChannel=-1; AUDIO(task)->stopIfInaudible=0; AUDIO(task)->sourceOffset.x=x; AUDIO(task)->sourceOffset.y=y; AUDIO(task)->sourceOffset.z=z; AUDIO(task)->ownerTask=0; LINK(task);
}

#define FADE_SINGLE() do { \
    if (buffer->fadeFramesRemaining<1) buffer->fadeFramesRemaining=1; \
    if (buffer->hidden!=0) buffer->firstEdgeAlpha=(u32)((f32)buffer->firstEdgeAlpha+(-(f32)buffer->firstEdgeAlpha)/(f32)buffer->fadeFramesRemaining); \
    else buffer->firstEdgeAlpha=(u32)((f32)buffer->firstEdgeAlpha+((f32)parameters->alpha-(f32)buffer->firstEdgeAlpha)/(f32)buffer->fadeFramesRemaining); \
    buffer->fadeFramesRemaining--; if (buffer->fadeFramesRemaining==0) { task->unk19[0]++; buffer->state=task->unk19[0]; } \
    for (i=0;i<482;i++) buffer->vertices[i].color=(buffer->firstEdgeAlpha<<24)|0xFFFFFF; \
} while (0)
#define START_FADE() do { buffer->fadeFramesRemaining=10; task->unk19[0]=1; buffer->state=1; } while (0)
#define HEIGHT_STRICT(out) do { \
    fldSfilterParameterBlock *bounds=work->resource->parameters; \
    if (lbl_80347450==0) out=0; \
    else if (lbl_80347450->position.y>bounds->filter.activeBandMinimumHeight && lbl_80347450->position.y<bounds->filter.activeBandMaximumHeight) out=1; else out=0; \
} while (0)
#define FREEZE_QUERY() do { switch (scptTskConsumeActorTaskRequest(work)) { case 1: buffer->animationFrozen=0; break; case 2: buffer->animationFrozen=1; break; } } while (0)

/* NON_MATCHING: fldSfilter - register allocation, probe stack placement and duplicate literal pools remain after the permuter and three manual probes */
void fldSfilter(UnkTask *task)
{
    fldSfilterActorWork *work=task->unk24;
    fldSfilterParameters *parameters=&work->resource->parameters->filter;
    fldSfilterBuffer *buffer=work->filterBuffer;
    s32 vertexIndex,yawDelta,filterEnabled;
    f32 textureScale;
    if (lbl_80347450==0) return;
    switch (task->unk19[0]) {
    case 0: {
        fldSfilterVertex *vertex;
        s32 coordinate;
        work->initialized=1; scptTskInit(task); texLoadTexList(work->resource->textures);
        work->textureId=*work->resource->textures->entries->textureReference->storage;
        work->filterBuffer=memCallocField(1,sizeof(*buffer)); buffer=work->filterBuffer;
        if (parameters->verticalStrips!=0) {
            vertex=buffer->vertices; vertexIndex=0; coordinate=0;
            do {
                f32 texture;
                vertex[0].position.x=coordinate; vertex[0].position.y=0.0f;
                vertex[0].position.z=priorityToDepth(-2.34f+-0.00083333254f*parameters->mode); vertex[0].u=0.0f;
                texture=0.004149378f*vertexIndex; vertex[0].v=texture*parameters->textureScale; vertex[0].color=0;
                vertex[1].position.x=coordinate; vertex[1].position.y=480.0f;
                vertex[1].position.z=priorityToDepth(-2.34f+-0.00083333254f*parameters->mode);
                vertex[1].u=parameters->textureScale; vertex[1].v=texture*parameters->textureScale; vertex[1].color=0;
                vertexIndex+=2; coordinate+=4; vertex+=2;
            } while (vertexIndex<482);
        } else {
            vertex=buffer->vertices; vertexIndex=0; coordinate=0;
            do {
                vertex[0].position.x=0.0f; vertex[0].position.y=coordinate;
                vertex[0].position.z=priorityToDepth(-2.34f+-0.00083333254f*parameters->mode);
                textureScale=0.004149378f*vertexIndex; vertex[0].u=0.0f;
                vertex[0].v=textureScale*parameters->textureScale; vertex[0].color=0;
                vertex[1].position.x=640.0f; vertex[1].position.y=coordinate;
                vertex[1].position.z=priorityToDepth(-2.34f+-0.00083333254f*parameters->mode);
                vertex[1].u=parameters->textureScale; vertex[1].v=textureScale*parameters->textureScale; vertex[1].color=0;
                vertexIndex+=2; coordinate+=4; vertex+=2;
            } while (vertexIndex<482);
        }
        work->previousPlayerYaw=lbl_80347450->yaw; buffer->hidden=1;
        task->unk20=-18.34f+-0.00083333254f*parameters->mode; task->unk19[0]=2; buffer->state=2; break;
    }
    case 1:
        switch (parameters->mode) {
        case 100: case 101: {
            u32 tint=0xFFFFFF;
            if (parameters->mode==100) tint=lbl_80346C34;
            for (vertexIndex=0;vertexIndex<482;vertexIndex++) {
                u32 target=fldSfilterCalcHeightAlpha(vertexIndex/4,parameters->alpha,parameters);
                u32 previous=buffer->vertices[vertexIndex].color>>24;
                u32 next=(u32)((f32)previous+((f32)target-(f32)previous)/3.0f);
                buffer->vertices[vertexIndex].color=(next<<24)|tint;
            }
            break;
        }
        case 102: {
            if (buffer->fadeFramesRemaining<1) buffer->fadeFramesRemaining=1;
            if (buffer->hidden!=0) buffer->firstEdgeAlpha=(u32)((f32)buffer->firstEdgeAlpha+(-(f32)buffer->firstEdgeAlpha)/(f32)buffer->fadeFramesRemaining);
            else buffer->firstEdgeAlpha=(u32)((f32)buffer->firstEdgeAlpha+((f32)parameters->alpha-(f32)buffer->firstEdgeAlpha)/(f32)buffer->fadeFramesRemaining);
            buffer->fadeFramesRemaining--; if (buffer->fadeFramesRemaining==0) { buffer->state=++task->unk19[0]; }
            for (vertexIndex=0;vertexIndex<482;vertexIndex++) buffer->vertices[vertexIndex].color=(buffer->firstEdgeAlpha<<24)|0xFFFFFF;
            break;
        }
        default:
            if (parameters->verticalStrips!=0) {
                if (buffer->fadeFramesRemaining<1) buffer->fadeFramesRemaining=1;
                if (buffer->hidden!=0) buffer->firstEdgeAlpha=(u32)((f32)buffer->firstEdgeAlpha+(-(f32)buffer->firstEdgeAlpha)/(f32)buffer->fadeFramesRemaining);
                else buffer->firstEdgeAlpha=(u32)((f32)buffer->firstEdgeAlpha+((f32)parameters->alpha-(f32)buffer->firstEdgeAlpha)/(f32)buffer->fadeFramesRemaining);
                buffer->fadeFramesRemaining--; if (buffer->fadeFramesRemaining==0) { buffer->state=++task->unk19[0]; }
                for (vertexIndex=0;vertexIndex<482;vertexIndex++) buffer->vertices[vertexIndex].color=(buffer->firstEdgeAlpha<<24)|0xFFFFFF;
            } else {
                if (buffer->fadeFramesRemaining<1) buffer->fadeFramesRemaining=1;
                if (buffer->hidden!=0) {
                    buffer->firstEdgeAlpha=(u32)((f32)buffer->firstEdgeAlpha+(-(f32)buffer->firstEdgeAlpha)/(f32)buffer->fadeFramesRemaining);
                    buffer->secondEdgeAlpha=(u32)((f32)buffer->secondEdgeAlpha+(-(f32)buffer->secondEdgeAlpha)/(f32)buffer->fadeFramesRemaining);
                } else {
                    buffer->firstEdgeAlpha=(u32)((f32)buffer->firstEdgeAlpha+((f32)buffer->firstEdgeTargetAlpha-(f32)buffer->firstEdgeAlpha)/(f32)buffer->fadeFramesRemaining);
                    buffer->secondEdgeAlpha=(u32)((f32)buffer->secondEdgeAlpha+((f32)buffer->secondEdgeTargetAlpha-(f32)buffer->secondEdgeAlpha)/(f32)buffer->fadeFramesRemaining);
                }
                buffer->fadeFramesRemaining--; if (buffer->fadeFramesRemaining==0) { buffer->state=++task->unk19[0]; }
                for (vertexIndex=0;vertexIndex<482;vertexIndex++) {
                    if (vertexIndex&1) buffer->vertices[vertexIndex].color=(buffer->secondEdgeAlpha<<24)|0xFFFFFF;
                    else buffer->vertices[vertexIndex].color=(buffer->firstEdgeAlpha<<24)|0xFFFFFF;
                }
            }
            break;
        }
    case 2:
        yawDelta=lbl_80347450->yaw-work->previousPlayerYaw;
        if (yawDelta>0) { while (yawDelta>=32768) yawDelta-=65536; } else while (yawDelta<-32768) yawDelta+=65536;
        if (buffer->animationFrozen!=0) break;
        if ((parameters->mode==100 || parameters->mode==101) && (lbl_80346D94==0 || lbl_80346D94==4)) break;
        if (task->unk19[0]==2 && buffer->hidden!=0) break;
        switch (parameters->mode) {
        case 0: case 1: case 2: case 3:
            if (parameters->verticalStrips==0) {
                fldSfilterGroundContactView probe;
                fldSfilterVector position;
                u32 type,flags;
                memcpy(&probe,lbl_80347450->groundContact,sizeof(probe)); memcpy(&position,&lbl_80347450->position,sizeof(position));
                position.x+=80.0f*njCos(lbl_80347450->yaw); position.z-=80.0f*njSin(lbl_80347450->yaw);
                collisionSnapPointToSurface(&position,&probe); flags=probe.surfaceFlags; type=(flags>>8)&0x7F;
                if (((flags>>8)&255)!=0 && type<4) {
                    if (buffer->firstEdgeTargetAlpha==0) START_FADE(); buffer->firstEdgeTargetAlpha=parameters->alpha;
                } else { if (buffer->firstEdgeTargetAlpha!=0) START_FADE(); buffer->firstEdgeTargetAlpha=0; }
                memcpy(&probe,lbl_80347450->groundContact,sizeof(probe)); memcpy(&position,&lbl_80347450->position,sizeof(position));
                position.x-=80.0f*njCos(lbl_80347450->yaw); position.z+=80.0f*njSin(lbl_80347450->yaw);
                collisionSnapPointToSurface(&position,&probe); flags=probe.surfaceFlags; type=(flags>>8)&0x7F;
                if (((flags>>8)&255)!=0 && type<4) {
                    if (buffer->secondEdgeTargetAlpha==0) START_FADE(); buffer->secondEdgeTargetAlpha=parameters->alpha;
                } else { if (buffer->secondEdgeTargetAlpha!=0) START_FADE(); buffer->secondEdgeTargetAlpha=0; }
            }
            break;
        case 100: case 101: case 102: break;
        default:
            if (buffer->firstEdgeTargetAlpha==0) START_FADE(); buffer->firstEdgeTargetAlpha=parameters->alpha;
            if (buffer->secondEdgeTargetAlpha==0) START_FADE(); buffer->secondEdgeTargetAlpha=parameters->alpha;
            break;
        }
        fn_80296E4C(0); fn_80296DC8(0);
        { fldSfilterVertex *vertex=buffer->vertices;
        for (vertexIndex=0;vertexIndex<482;vertexIndex+=2,vertex+=2) {
            f32 wave=parameters->waveAmplitude*njSin(work->wavePhase+parameters->waveFrequency*(s32)(182.04445f*vertexIndex));
            f32 factor=1.0f-((482.0f-vertexIndex)*parameters->waveTaper)/482.0f;
            f32 texture=0.004149378f*vertexIndex;
            vertex[0].u=work->textureOffsetU+factor*wave;
            vertex[1].u=parameters->textureScale+vertex[0].u;
            vertex[1].v=vertex[0].v=texture*parameters->textureScale+work->textureOffsetV;
        }
        }
        work->wavePhase+=parameters->wavePhaseStep;
        if (parameters->verticalStrips!=0) { work->textureOffsetU+=parameters->scrollU; work->textureOffsetV+=parameters->scrollV-yawDelta*parameters->turnScrollScale; }
        else { work->textureOffsetU+=parameters->scrollU-yawDelta*parameters->turnScrollScale; work->textureOffsetV+=parameters->scrollV; }
        work->textureOffsetU-=(s32)work->textureOffsetU; work->textureOffsetV-=(s32)work->textureOffsetV;
        {
            fldSfilterDrawStateView state; drawStateInitDefault(&state);
            if (parameters->alternateBlend!=0) { state.sourceBlend=8; state.destinationBlend=10; }
            drawStatePush(&state);
        }
        fn_80296EEC(0,3,0); fn_80297DC8(work->textureId); fn_80291064(buffer->vertices,482,1);
        fn_80296EEC(1,3,1); drawStatePop(0); work->previousPlayerYaw=lbl_80347450->yaw; break;
    case 255:
        if (work->initialized!=0) { memFreeField(work->filterBuffer); if (work->resource->textures!=0) texListRelease(work->resource->textures,0); scptTskReleaseActor(work); }
        mapReleaseTaskRecordAndCollider(task); return;
    }
    switch (parameters->mode) {
    case 100:
        HEIGHT_STRICT(filterEnabled);
        if (filterEnabled) { buffer->hidden=0; task->unk19[0]=1; buffer->state=1; }
        else { task->unk19[0]=2; buffer->state=2; buffer->hidden=1; }
        FREEZE_QUERY(); break;
    case 101:
        HEIGHT_STRICT(filterEnabled);
        if (filterEnabled) { buffer->hidden=0; task->unk19[0]=1; buffer->state=1; }
        else { task->unk19[0]=2; buffer->state=2; buffer->hidden=1; }
        FREEZE_QUERY(); break;
    case 102:
        switch (scptTskConsumeActorTaskRequest(work)) {
        case 1: buffer->hidden=0; buffer->fadeFramesRemaining=parameters->fadeFrames; task->unk19[0]=1; buffer->state=1; break;
        case 2: buffer->hidden=1; buffer->fadeFramesRemaining=parameters->fadeFrames; task->unk19[0]=1; buffer->state=1; break;
        }
        break;
    default: {
        fldSfilterParameterBlock *bounds=work->resource->parameters;
        if (lbl_80347450==0) filterEnabled=0;
        else if (lbl_80347450->position.y<bounds->filter.minimumHeight || lbl_80347450->position.y>bounds->filter.maximumHeight) filterEnabled=0;
        else {
            u32 flags=lbl_80347450->groundContact->surfaceFlags;
            u32 type=(flags>>8)&0x7F;
            if (((flags>>8)&255)==0) filterEnabled=0; else if ((s32)type==parameters->mode) filterEnabled=1; else filterEnabled=0;
        }
        if (filterEnabled) {
            if (buffer->hidden!=0) { buffer->hidden=0; buffer->fadeFramesRemaining=parameters->fadeFrames; task->unk19[0]=1; buffer->state=1; }
        } else if (buffer->hidden==0) { buffer->hidden=1; buffer->fadeFramesRemaining=parameters->fadeFrames; task->unk19[0]=1; buffer->state=1; }
        FREEZE_QUERY(); break;
    }
    }
}

const f32 fldSfilterHeightConstants[2]={60.0f,0.0f};
/* NON_MATCHING: fldSfilterCalcHeightAlpha - scalar-pool associations differ after bound and ratio temporary probes */
u32 fldSfilterCalcHeightAlpha(s32 sliceIndex,u32 alpha,fldSfilterParameters *parameters)
{
    f32 sampleHeight;
    if (lbl_80347450==0) return 0;
    sampleHeight=fldSfilterHeightConstants[0]+(lbl_80347450->position.y-sliceIndex);
    if (sampleHeight<parameters->alphaBandMinimumHeight) return 0;
    if (sampleHeight>parameters->alphaBandMaximumHeight) return 0;
    if (sampleHeight<parameters->lowerFadeEndHeight) return (u32)((f32)alpha*((sampleHeight-parameters->alphaBandMinimumHeight)/(parameters->lowerFadeEndHeight-parameters->alphaBandMinimumHeight)));
    if (sampleHeight>parameters->upperFadeStartHeight) return (u32)((f32)alpha*((sampleHeight-parameters->alphaBandMaximumHeight)/(parameters->upperFadeStartHeight-parameters->alphaBandMaximumHeight)));
    return alpha;
}
