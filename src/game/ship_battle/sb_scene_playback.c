#include "game/ship_battle/sb_scene_playback.h"
#include "game/memory.h"
#include "game/sound/sound.h"

typedef sbRumbleInputRow sbRumbleInput;
typedef sbRumblePeriodPair sbRumblePeriod;
typedef sbRumblePackedSegment sbRumbleSegment;
typedef sbRumbleSequenceWork sbRumbleTaskWork;
typedef sbScenePlaybackActor sbPlaybackActor;
typedef sbScenePlaybackRecord sbPlaybackSceneRecord;
typedef sbTrajectories sbTrajectoryBuffer;

extern void *memset(void *,s32,u32),*memcpy(void *,const void *,u32);
extern char *strcpy(char *,const char *);
extern s32 printf(const char *,...);
extern s32 scptGetRumbleChannel(void),padHasRumbleMotor(s32),padRumbleStop(s32);
extern s32 padRumbleUpdate(s32,sbRumbleMotorRequest *);
extern f32 scptAnarize(u32 **);
extern void sbSetShipOrCameraPath(u16,u32),sbSetCameraRootTasks(u32,u32);
extern void sbFreeEntryNodeRoots(void),sbInitEntryNodeRoots(void),sbFreeCameraSystem(void),sbAllocateCameraSystem(void);
extern void sbClearActorLayoutFrameFlags(sbShipActorLayout *),sbFindGunAimSegments(sbActorWeaponCounters *);
extern void sbResetCameraScenePhase(void),fn_801539C8(void),fn_801539CC(void),sbFreeHitPointSelection(void),sbInitHitPointSelection(void);
extern s32 sbUpdateEnemyHitPointSelection(void);
extern void sbUpdateShipHitCenter(s32),sbClearHitPointTargets(void),mldFreeEntryIdIndex(void),mldBuildEntryIdIndex(void);
extern UnkTask *lbl_80347588;
extern s16 *lbl_80346FAC;
extern sbCameraGroupContext *lbl_80346FB0;
extern sbCameraDefinition *lbl_80346FB4;
extern u32 lbl_80346FBC;
extern s32 lbl_80346FC0,lbl_80346FC4;
extern sbPlaybackActor *lbl_80346FC8[2];
extern sbSceneAimMask *lbl_80346FD0;
extern sbTrajectoryBuffer *lbl_80346FD4;
extern char *lbl_80347008;
extern s32 lbl_8034700C,lbl_80347010,lbl_80347024;
extern sbActorWork *lbl_80347014[2],*lbl_8034701C[2];
extern s32 lbl_803472C0,lbl_803472D0;
extern f32 lbl_803472E0;
extern sbScenePlaybackBank lbl_80306B14[32],lbl_80308F98[32],*lbl_803472A8;
extern struct { u8 unk0[0x82C]; s32 unk82C; } lbl_8030CEA0;
extern struct { u8 unk0[0x88]; u32 optionFlags; } lbl_80310B3C;
extern const struct {
    sbRumbleInput rows[44]; s8 rowIndices[72][3],periodRows[24][3],periodIndices[72][2];
} lbl_802E6B30;
typedef void (*sbScriptHookCallback)(s32,f32 *,void *);
extern sbScriptHookCallback lbl_802E6EF0[4];
typedef union sbSequenceBankPath { u32 words[5]; char bytes[20]; } sbSequenceBankPath;
typedef union sbStreamFilePath { struct { u32 words[5]; u8 lastByte; } fields; char bytes[21]; } sbStreamFilePath;
extern const sbSequenceBankPath lbl_802B3E58;
extern const sbStreamFilePath lbl_802B3E6C;
extern const char lbl_802B3E84[],lbl_802B3EA4[],lbl_802B3EBC[],lbl_802B3EDC[];

/* [V] Shared state and private FD8 stay external after blocker isolation. */
extern sbTrajectoryBuffer *lbl_80346FD8[2];
extern sbRumbleState *lbl_80346FE0[2];
/* [V] Only .sbss 80346FE8-80347008 is owned, including spare words. */
sbSceneRoute *sbSceneRouteTables[2];
s32 sbStreamCacheReadIndex,sbStreamCacheWriteIndex;
sbStreamCacheEntry sbStreamCacheEntries[1];
sbSequenceBankState *sbSequenceBankStates[2];

#define STATE (lbl_80346FE0[0])
#define ROUTES (sbSceneRouteTables[0])
#define STREAM (sbSequenceBankStates[0])
#define SEGMENTS (STATE->timeline.words)
#define PERIODS (STATE->timeline.data.periods)

#pragma dont_inline on


/* NON_MATCHING: sbStartRumbleSequence - pass 1: typed segment/period copy scheduling and register allocation differ. */
void sbStartRumbleSequence(sbRumbleInput *rumbleInputs,sbRumblePeriod *inputPeriods)
{
    sbRumbleSegment *sharedSegment=SEGMENTS;
    sbRumblePeriod *sharedPeriod=PERIODS;
    s32 segmentIndex;
    if (lbl_80310B3C.optionFlags&0x10) {
        sbRumbleTaskWork *work=sbCreateRumbleSequenceTask(scptGetRumbleChannel(),rumbleInputs,inputPeriods)->unk24;
        sbRumbleSegment *taskSegment=work->timeline.words;
        sbRumblePeriod *taskPeriod=work->timeline.data.periods;
        for (segmentIndex=0;segmentIndex<31;segmentIndex++,sharedSegment++,sharedPeriod++,taskSegment++,taskPeriod++) {
            sharedSegment->fields.strength=taskSegment->fields.strength;
            sharedSegment->fields.unk1=taskSegment->fields.unk1;
            sharedSegment->fields.durationFrames=taskSegment->fields.durationFrames;
            *sharedPeriod=*taskPeriod;
            if (sharedSegment->fields.durationFrames==0) return;
        }
    } else {
        for (segmentIndex=0;segmentIndex<31;segmentIndex++,sharedSegment++,sharedPeriod++) {
            sharedSegment->fields.strength=0; sharedSegment->fields.unk1=0; sharedSegment->fields.durationFrames=0;
            sharedPeriod->strengthFlipPeriod=0; sharedPeriod->motorUpdatePeriod=0;
        }
        STATE->sequenceActive=0;
    }
}

/* NON_MATCHING: sbCreateRumbleSequenceTask - pass 1: typed word copies and loop cursor allocation differ; all allocation failure paths retained. */
UnkTask *sbCreateRumbleSequenceTask(s32 channel,sbRumbleInput *rumbleInputs,sbRumblePeriod *inputPeriods)
{
    UnkTask *task;
    sbRumbleTaskWork *work;
    sbRumbleSegment *segment;
    sbRumblePeriod *outPeriod;
    s32 segmentIndex;
    if (padHasRumbleMotor(channel)==0) return 0;
    task=taskCreateAfterParentWithWork(lbl_80347588,padRumbleSequenceTaskUpdate,0x28);
    if (task==0) return 0;
    task->unk24=memCallocField(1,0x198);
    if (task->unk24==0) { task->unk18|=0x40; return 0; }
    work=task->unk24;
    work->channel=channel; work->segmentIndex=0; work->repeatsCompleted=0; work->segmentFrame=0;
    segment=work->timeline.words; outPeriod=work->timeline.data.periods;
    for (segmentIndex=0;segmentIndex<31;segmentIndex++,segment++,rumbleInputs++,outPeriod++,inputPeriods++) {
        segment->fields.strength=(s8)rumbleInputs->strength;
        segment->fields.unk1=(s8)rumbleInputs->unk4;
        segment->fields.durationFrames=(u16)rumbleInputs->durationFrames;
        *outPeriod=*inputPeriods;
        if (segment->fields.durationFrames==0) {
            work->repeatLimit=(s32)segment->fields.unk1; work->segmentCount=(u16)(segmentIndex+1); break;
        }
    }
    if (segmentIndex>=31) {
        segment[-1].fields.durationFrames=0; work->segmentCount=31;
        work->repeatLimit=(s32)segment[-1].fields.unk1;
    }
    work->motorRequest.unk0=1; work->motorRequest.modeFlags=0; work->motorRequest.unk4=0;
    work->motorRequest.strength=work->timeline.words[0].fields.strength;
    work->motorRequest.unk3=work->timeline.words[0].fields.unk1;
    return task;
}

void padRumbleSequenceTaskUpdate(UnkTask *task)
{
    s32 segmentIndex;
    u32 segmentFrame;
    sbRumbleTaskWork *work=task->unk24;
    sbRumbleSegment *sharedSegment;
    sbRumblePeriod *sharedPeriod;
    s32 clearIndex;
    sbSyncRumbleSequenceWork(work);
    work->strengthFlipPeriod=work->timeline.data.periods[work->segmentIndex].strengthFlipPeriod;
    work->motorUpdatePeriod=work->timeline.data.periods[work->segmentIndex].motorUpdatePeriod;
    work->segmentFrame++;
    segmentIndex=work->segmentIndex;
    segmentFrame=work->segmentFrame;
    /* [V] The halfword duration plus one is 1..65536. The other two
     * unsigned divisors are explicitly tested for zero before remainder. */
    if (segmentFrame%((u32)work->timeline.words[segmentIndex].fields.durationFrames+1)!=0) {
        if (work->strengthFlipPeriod!=0 && segmentFrame%work->strengthFlipPeriod!=0)
            work->timeline.words[segmentIndex].fields.strength*=-1;
        if (work->motorUpdatePeriod==0 || work->segmentFrame%work->motorUpdatePeriod>=work->motorUpdatePeriod>>1)
            padRumbleUpdate(work->channel,&work->motorRequest);
    } else {
        work->segmentIndex=(u16)(segmentIndex+1);
        if (work->timeline.words[work->segmentIndex].fields.durationFrames==0) {
            work->repeatsCompleted++;
            if (work->repeatsCompleted>=work->repeatLimit) {
                padRumbleStop(work->channel);
                if (task->unk24!=0) { memFreeField(task->unk24); task->unk24=0; }
                task->unk18|=0x40;
                sharedSegment=SEGMENTS; sharedPeriod=PERIODS;
                for (clearIndex=0;clearIndex<31;clearIndex++,sharedSegment++,sharedPeriod++) {
                    sharedSegment->fields.strength=0; sharedSegment->fields.unk1=0; sharedSegment->fields.durationFrames=0;
                    sharedPeriod->strengthFlipPeriod=0; sharedPeriod->motorUpdatePeriod=0;
                }
                STATE->sequenceActive=0;
                return;
            }
            work->segmentIndex=0;
        }
        padRumbleUpdate(work->channel,&work->motorRequest);
        work->segmentFrame=0;
        work->motorRequest.strength=work->timeline.words[work->segmentIndex].fields.strength;
        work->motorRequest.unk3=work->timeline.words[work->segmentIndex].fields.unk1;
    }
}

void sbSyncRumbleSequenceWork(sbRumbleTaskWork *work)
{
    s32 segmentIndex;
    sbRumbleSegment *sharedSegment,*taskSegment;
    s32 clearIndex;
    STATE->segmentFrame=work->segmentFrame;
    STATE->segmentIndex=work->segmentIndex;
    STATE->segmentDurationFrames=work->timeline.words[work->segmentIndex].fields.durationFrames;
    if (STATE->pendingMergeCount!=0) {
        sharedSegment=SEGMENTS; taskSegment=work->timeline.words;
        for (segmentIndex=0;segmentIndex<31;segmentIndex++,taskSegment++,sharedSegment++) {
            taskSegment->word=sharedSegment->word;
            if (sharedSegment->fields.durationFrames>180) sharedSegment->fields.durationFrames=0;
            if (sharedSegment->fields.durationFrames==0) break;
        }
        /* [V] 801556E8-8015576C never advances r7: only this destination
         * is cleared, repeatedly. Do not clear the following records. */
        for (clearIndex=0;clearIndex<31-segmentIndex;clearIndex++) {
            taskSegment->fields.strength=0; taskSegment->fields.unk1=0; taskSegment->fields.durationFrames=0;
        }
        work->segmentFrame=0; STATE->segmentFrame=0; work->segmentIndex=0; STATE->segmentIndex=0;
        work->motorRequest.strength=work->timeline.words[0].fields.strength;
        work->motorRequest.unk3=work->timeline.words[0].fields.unk1;
        STATE->pendingMergeCount=0;
    }
}

/* NON_MATCHING: sbCopySceneRecordAndAimMasks - The shared callee declaration narrows the converted arguments to signed bytes. */
void sbCopySceneRecordAndAimMasks(s32 sceneBank,s32 sceneIndex)
{
    sbPlaybackSceneRecord *record;
    sbCopySceneRecordToWorkingBank(sceneBank,sceneIndex);
    record=&lbl_80308F98[sceneBank].records[sceneIndex];
    sbSetSceneAimMasks(sceneBank,sceneIndex,(s32)record->side0Facing0,(s32)record->side0Facing1,
               (s32)record->side1Facing0,(s32)record->side1Facing1);
}

void sbApplySceneRoute(s32 sceneIndex)
{
    sbSceneRoute *route=&ROUTES[sceneIndex];
    if (route->sceneIndexOrActive!=0) {
        sbSetShipOrCameraPath(0,route->shipZeroPathId);
        sbSetShipOrCameraPath((u16)route->shipOrCameraId,route->pathId);
        sbSetCameraRootTasks(0x7FFFFFFF,route->cameraRootId);
    }
}

void sbSetSceneRoute(sbSceneRoute *command)
{
    sbSceneRoute *route=&ROUTES[command->sceneIndexOrActive];
    route->shipZeroPathId=command->shipZeroPathId; route->pathId=command->pathId;
    route->cameraRootId=command->cameraRootId; route->shipOrCameraId=command->shipOrCameraId; route->sceneIndexOrActive=1;
}

void sbFreeSceneRoutes(void) { memFree(ROUTES); }

void sbInitSceneRoutes(void)
{
    sbSceneRoute *route=fn_801E1C7C(0x280);
    sbSceneRouteTables[0]=route; memset(route,0,0x280);
}

void sbSetCameraPhaseTable(s32 *command) { sbWriteCameraPhaseTable(lbl_80346FAC,command); }

void sbSetCameraGroup(s32 *command) { sbRegisterCameraGroup(lbl_80346FB0,command); }

void sbDefineCamera(sbCameraDefinitionCommand *command) { sbApplyCameraDefinition(lbl_80346FB4,command); }

/* NON_MATCHING: scptExecShipBattleHook - Callback count decrement and argument-pointer setup remain scheduled in opposite order. */
void scptExecShipBattleHook(u32 *scriptCursor)
{
    struct sbScriptHookArguments { f32 entries[128]; };
    extern const struct sbScriptHookArguments lbl_802B3C58;
    struct sbScriptHookArguments values=lbl_802B3C58;
    s32 argumentIndex;
    s32 argumentCount=(s32)*scriptCursor++;
    for (argumentIndex=0;argumentIndex<argumentCount;argumentIndex++) values.entries[argumentIndex]=scptAnarize(&scriptCursor);
    lbl_802E6EF0[(s32)values.entries[0]]
        ((s32)((u32)argumentCount-1),values.entries+1,lbl_802E6EF0);
}

void fn_80155A88(s32 count,f32 *values,void *table) {}

void fn_80155A8C(void *state) { memset(state,0,0x14); }

/* NON_MATCHING: sbStartCachedStream - pass 1: the unused handle load before the readiness call uses a different register. */
u32 sbStartCachedStream(s32 streamId)
{
    sbStreamCacheEntry *cache=&sbStreamCacheEntries[sbStreamCacheReadIndex];
    if (cache->streamId!=streamId) { setFirstErrorMessage(lbl_802B3E84,(u32)streamId); return 0; }
    if (cache->soundHandle!=0) {
        if (fn_80215F8C()==0) {
            sndStopHandle(cache->soundHandle); setFirstErrorMessage(lbl_802B3EA4,(u32)streamId); return 0;
        }
        sndStartPreparedStream(cache->soundHandle);
    }
    sbStreamCacheReadIndex=(s32)((u32)sbStreamCacheReadIndex+1);
    if (sbStreamCacheReadIndex>=1) sbStreamCacheReadIndex=0;
    return cache->soundHandle;
}

/* NON_MATCHING: sbPrepareCachedStream - pass 1: explicit external template word copies retain different scheduling. */
s32 sbPrepareCachedStream(s32 streamId)
{
    sbStreamFilePath path;
    sbStreamCacheEntry *cache=&sbStreamCacheEntries[sbStreamCacheWriteIndex];
    path.fields.words[0]=lbl_802B3E6C.fields.words[0];
    path.fields.words[1]=lbl_802B3E6C.fields.words[1];
    path.fields.words[2]=lbl_802B3E6C.fields.words[2];
    path.fields.words[3]=lbl_802B3E6C.fields.words[3];
    path.fields.words[4]=lbl_802B3E6C.fields.words[4];
    path.fields.lastByte=lbl_802B3E6C.fields.lastByte;
    if (cache->soundHandle!=0) { sndStopHandle(cache->soundHandle); cache->soundHandle=0; }
    cache->streamId=streamId;
    /* [V] Signed divisions by positive 100/10 cannot overflow. */
    path.bytes[13]=(char)((streamId%100)/10+0x30); path.bytes[14]=(char)(streamId%10+0x30);
    cache->soundHandle=sndPrepareDspStream(2,0x5622,2,0,0,0,path.bytes);
    if (cache->soundHandle==0) { printf(lbl_802B3EBC,path.bytes); return 0; }
    sbStreamCacheWriteIndex=(s32)((u32)sbStreamCacheWriteIndex+1);
    if (sbStreamCacheWriteIndex>=1) sbStreamCacheWriteIndex=0;
    return 1;
}

/* NON_MATCHING: sbStopCachedStream - pass 1: handle is loaded into the argument register without the original move. */
void sbStopCachedStream(void)
{
    sbStreamCacheEntry *cache=&sbStreamCacheEntries[sbStreamCacheWriteIndex];
    if (cache->soundHandle!=0) { sndStopHandle(cache->soundHandle); cache->soundHandle=0; }
}

void fn_80155D28(void) {}

/* NON_MATCHING: sbInitStreamCache - pass 1: zero and cache base use different scratch registers. */
void sbInitStreamCache(void)
{
    memset(sbStreamCacheEntries,0,8); sbStreamCacheWriteIndex=0; sbStreamCacheReadIndex=0;
    sbStreamCacheEntries[0].streamId=-1; sbStreamCacheEntries[0].soundHandle=0;
}

void sbStopBankSequence(void)
{
    sbSequenceBankState *bankState=STREAM;
    if (bankState->soundHandle!=0) { sndStopHandle(bankState->soundHandle); bankState->soundHandle=0; }
}

/* NON_MATCHING: sbPlayLoadedBankSequence - pass 1: the proven no-argument readiness callee omits an unused incoming path pointer. */
u32 sbPlayLoadedBankSequence(s32 bankId,s32 sequenceIndex)
{
    sbSequenceBankState *bankState=STREAM;
    if (bankState->bankId!=bankId) { sbRecordFirstErrorTwoValues(lbl_802B3EDC,(u32)bankId,(u32)sequenceIndex); return 0; }
    if (bankState->loadPending!=0) {
        if (sndIsBankLoaderIdle()!=0) bankState->loadPending=0;
        else return 0;
    }
    bankState->soundHandle=sndPlaySequenceDefaultPriority((s8)bankId,(s8)sequenceIndex);
    return bankState->soundHandle;
}

/* NON_MATCHING: sbLoadSequenceBank - pass 1: external template aggregate copy scheduling differs. */
void sbLoadSequenceBank(s32 bankId,s32 resourceId)
{
    sbSequenceBankPath path=lbl_802B3E58;
    sbSequenceBankState *bankState=STREAM;
    if (bankState->bankId!=bankId || bankState->resourceId!=resourceId) {
        bankState->bankId=bankId; bankState->resourceId=resourceId;
        path.bytes[8]=(char)((u32)bankId+0x30);
        path.bytes[13]=(char)((resourceId%100)/10+0x30); path.bytes[14]=(char)(resourceId%10+0x30);
        sndLoadBankAsync(path.bytes); strcpy(bankState->path,path.bytes); bankState->loadPending=1;
    }
}

void sbFreeSequenceBankState(void) { memFree(STREAM); }

void sbInitSequenceBankState(void)
{
    sbSequenceBankState *bankState=fn_801E1A74(1,0x90);
    sbSequenceBankStates[0]=bankState; memset(bankState,0,0x90);
    bankState=STREAM;
    bankState->resourceId=-1; bankState->bankId=-1; bankState->loadPending=0;
}

void sbStopSound(u32 handle) { sndStopSound(handle); }

u32 sbPlaySoundSequence(s32 bankId,s32 sequenceIndex,s32 priority) { return sndPlaySequence(priority,(s8)bankId,(s8)sequenceIndex); }

/* NON_MATCHING: sbFreeScenePlayback - pass 1: two empty/wrapper callees and typed cleanup loop retain different scheduling. */
void sbFreeScenePlayback(void)
{
    sbScenePlaybackBank *sceneBank=lbl_80306B14;
    s32 entryIndex;
    for (entryIndex=0;entryIndex<32;entryIndex++,sceneBank++) {
        if (sceneBank->records!=0) memFree(sceneBank->records);
        sceneBank->records=0;
    }
    fn_801539C0(); fn_80155D28(); sbFreeSequenceBankState(); lbl_80347024=50000;
    memFree(lbl_80346FD8[0]); memFree(lbl_80346FD8[1]);
    for (entryIndex=0;entryIndex<2;entryIndex++) memFree(lbl_80346FC8[entryIndex]);
    sbFreePresentationEffectGroup(); sbFreeSceneRoutes(); sbFreeCameraSystem(); sbFreeRumbleState(); sbFreeHitPointSelection();
    memFree(lbl_80346FD0); sbFreeEntryNodeRoots(); mldFreeEntryIdIndex();
}

/* NON_MATCHING: sbInitScenePlayback - pass 1: typed actor/root allocation loops and no-inline call boundaries differ. */
void sbInitScenePlayback(void)
{
    sbTrajectoryBuffer *trajectoryBuffer;
    sbScenePlaybackBank *sceneBank;
    s32 entryIndex;
    sbAdvancePresentationSoundHistory(); sbAdvancePresentationSoundHistory(); mldBuildEntryIdIndex(); sbInitEntryNodeRoots();
    lbl_80346FD0=fn_801E1A74(1,0x200);
    sbInitHitPointSelection(); sbInitRumbleState(); sbAllocateCameraSystem(); sbInitSceneRoutes(); sbInitPresentationEffectGroup();
    for (entryIndex=0;entryIndex<2;entryIndex++) lbl_80346FC8[entryIndex]=fn_801E1A74(1,0x62C);
    lbl_80347008=0; lbl_80347024=50000; lbl_8034700C=0;
    sbInitSequenceBankState(); sbInitStreamCache(); fn_801539CC();
    lbl_8034701C[0]=0; lbl_8034701C[1]=0; lbl_80347014[0]=0; lbl_80347014[1]=0;
    trajectoryBuffer=fn_801E1A74(1,0x4234C); memset(trajectoryBuffer,0,0x4234C); lbl_80346FD8[0]=trajectoryBuffer;
    trajectoryBuffer=fn_801E1A74(1,0x4234C); memset(trajectoryBuffer,0,0x4234C); lbl_80346FD8[1]=trajectoryBuffer;
    lbl_80347010=0; lbl_80346FD4=lbl_80346FD8[0];
    sceneBank=lbl_80306B14;
    for (entryIndex=0;entryIndex<32;entryIndex++,sceneBank++) sceneBank->records=fn_801E1A74(1,0x160);
}

void sbUpdateScenePlayback(void)
{
    lbl_80346FBC++;
    sbAdvancePresentationSoundHistory(); sbUpdatePendingShipSound(&lbl_80346FC8[0]->shipSound); sbUpdatePendingShipSound(&lbl_80346FC8[1]->shipSound);
    sbUpdateRumbleRequests(); fn_801539C4(); sbPollPresentationEffectGroup();
}

void scptCmdSbSetShipSound(s32 argumentCount,f32 *arguments,void *hookTable)
{
    sbSetShipSoundEnabled(&lbl_80346FC8[(s32)arguments[0]]->shipSound,
        (s32)arguments[1],(s32)arguments[2],(s32)arguments[3],(s32)arguments[4]);
}

void sbResetShipLayoutEvents(void)
{
    sbClearActorLayoutFrameFlags(lbl_80346FC8[0]->layout); sbClearActorLayoutFrameFlags(lbl_80346FC8[1]->layout);
}

/* NON_MATCHING: sbApplyPendingShipPaths - pass 1: typed trajectory record iteration changes register allocation and scheduling. */
void sbApplyPendingShipPaths(void)
{
    sbPlaybackSceneRecord *record;
    s32 trackIndex,trackCount;
    if (lbl_8034701C[0]!=0) {
        lbl_80347014[0]=lbl_8034701C[0];
        if (lbl_803472A8!=0) {
            trackCount=lbl_803472A8->trackCount; record=lbl_803472A8->records;
            for (trackIndex=0;trackIndex<trackCount;trackIndex++,record++) sbBuildShipTrajectory(lbl_80346FD4,0,trackIndex,lbl_80347014[0],record->unk8,record->frameCount);
            lbl_80346FD4->sides[0].trackCount=trackCount;
        }
        sbFindGunAimSegments(&lbl_80346FC8[0]->layout->weapons[0]);
        sbFindGunAimSegments(&lbl_80346FC8[0]->layout->weapons[1]);
        lbl_8034701C[0]=0; lbl_80347010=1;
    }
    if (lbl_8034701C[1]!=0) {
        lbl_80347014[1]=lbl_8034701C[1];
        if (lbl_803472A8!=0) {
            trackCount=lbl_803472A8->trackCount; record=lbl_803472A8->records;
            for (trackIndex=0;trackIndex<trackCount;trackIndex++,record++) sbBuildShipTrajectory(lbl_80346FD4,1,trackIndex,lbl_80347014[1],record->unk8,record->frameCount);
            lbl_80346FD4->sides[1].trackCount=trackCount;
        }
        lbl_8034701C[1]=0;
        sbFindGunAimSegments(&lbl_80346FC8[1]->layout->weapons[0]);
        sbFindGunAimSegments(&lbl_80346FC8[1]->layout->weapons[1]);
        lbl_80347010=1;
    }
    if (lbl_80347010!=0 && lbl_8034701C[0]==0 && lbl_8034701C[1]==0) {
        sbUpdateEnemyHitPointSelection(); sbUpdateShipHitCenter(0); sbUpdateShipHitCenter(1);
        if (lbl_803472A8!=0) {
            trackCount=lbl_803472A8->trackCount;
            for (trackIndex=0;trackIndex<trackCount;trackIndex++) sbBuildTrackRelativeAimAngles(lbl_80346FD4,0,1,trackIndex);
        }
        if (lbl_803472A8!=0) {
            trackCount=lbl_803472A8->trackCount;
            for (trackIndex=0;trackIndex<trackCount;trackIndex++) sbBuildTrackRelativeAimAngles(lbl_80346FD4,1,0,trackIndex);
        }
        sbUpdateTrajectoryAimLimitFlags(0); sbUpdateTrajectoryAimLimitFlags(1); sbWriteSceneAimFlags(0); sbWriteSceneAimFlags(1); lbl_80347010=0;
    }
}

void fn_80156584(void) {}

/* NON_MATCHING: sbBeginScenePhase - The proven zero-divisor net remainder adds a branch. */
void sbBeginScenePhase(void)
{
    s32 trackIndex,trackCount;
    if (sbUpdateEnemyHitPointSelection()==1) {
        sbUpdateShipHitCenter(0); sbUpdateShipHitCenter(1);
        if (lbl_803472A8!=0) {
            trackCount=lbl_803472A8->trackCount;
            for (trackIndex=0;trackIndex<trackCount;trackIndex++) sbBuildTrackRelativeAimAngles(lbl_80346FD4,0,1,trackIndex);
        }
        if (lbl_803472A8!=0) {
            trackCount=lbl_803472A8->trackCount;
            for (trackIndex=0;trackIndex<trackCount;trackIndex++) sbBuildTrackRelativeAimAngles(lbl_80346FD4,1,0,trackIndex);
        }
    }
    lbl_80346FC4=(s32)lbl_803472E0;
    /* [V] 8012A6CC-8012A77C is the only writer of D0: zero followed
     * by six conditional increments, so D0 is 0..6 (no INT_MIN/-1).
     * For zero, divw's unspecified quotient is multiplied by zero:
     * the original net remainder is the unchanged dividend. */
    if (lbl_803472D0==0) lbl_80346FC0=lbl_803472C0;
    else lbl_80346FC0=lbl_803472C0%lbl_803472D0;
    if (lbl_80346FC8[0]->scenePhaseCallback!=0) lbl_80346FC8[0]->scenePhaseCallback(lbl_80346FC8[0]->actorWork);
    if (lbl_80346FC8[1]->scenePhaseCallback!=0) lbl_80346FC8[1]->scenePhaseCallback(lbl_80346FC8[1]->actorWork);
    sbResetCameraScenePhase(); sbClearHitPointTargets(); fn_801539C8();
}

void sbSetShipMatrixPair(s32 side,sbActorMatrix *modelMatrix,sbActorMatrix *worldMatrix)
{
    sbPlaybackActor *actor=lbl_80346FC8[side];
    if (actor->modelMatrix!=0) {
        memcpy(&actor->previousModelMatrix,actor->modelMatrix,0x40);
        actor=lbl_80346FC8[side]; memcpy(&actor->previousWorldMatrix,actor->worldMatrix,0x40);
    } else {
        memcpy(&actor->previousModelMatrix,modelMatrix,0x40);
        memcpy(&lbl_80346FC8[side]->previousWorldMatrix,worldMatrix,0x40);
    }
    lbl_80346FC8[side]->modelMatrix=modelMatrix; lbl_80346FC8[side]->worldMatrix=worldMatrix;
}
