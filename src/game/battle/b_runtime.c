#include "game/battle/b_runtime.h"
#include "game/battle/b_scripted_input.h"
#include "game/battle/b_capture_blend.h"
#include "game/system/game_util.h"
#include "game/battle/b_actor_model_id.h"

extern bRuntimeContextView lbl_8030A10C;
extern bScriptedInputPadView padButtonRepeatStates[];
extern bCaptureBlendState lbl_80302B10;
extern bPersistentFlagsView lbl_80310B3C;
extern UnkTask *lbl_80309700[], *lbl_80309E24[], *lbl_80347394, *lbl_803475A8;
extern bResourceRequestView *lbl_80347398;
extern u8 lbl_80309EC8[0x244], lbl_80309E5C[0x2C];
extern s16 lbl_803097F0[];
extern u32 lbl_80309118[20];
extern gameVec3 lbl_80309168;
extern s32 lbl_803472EC, lbl_803472F0, lbl_803472F4, lbl_803472F8;
extern s32 lbl_8034733C, lbl_8034757C, lbl_8034737C;

extern void *memset(void *, s32, u32);
extern char *strcpy(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern void debugPrintf(const char *, ...);
extern void fn_80017320(void), bStatusPanelRetireRemainingSide(void), bResetResourceRequests(void);
extern void bTryStartStdCacheLoad(void), bTryStartResourceRequestLoad(void), bInitMldResourceStorage(void);
extern void bStdReloadSharedEntriesFromAram(void), bRequestPartyMlkLoad(void);
extern void bDestroyMldResource(void *, s32);
extern s32 bAreResourceRequestsLoaded(void), bIsPresentationWorkIdle(void);
extern u8 bParseResourceFileName(char *, s32 *);
extern s32 bStdQueueMissingResource(void *, s32, s32);
extern s8 bActorQueueItemModelResources(void *, char *, s32, s8, s32);
extern void bAddUniqueNamedFileRequest(void *, char *, s32);
extern s16 bFinaWeaponQueueModelAndStdLoads(UnkTask *, s16), bFinaWeaponGetModelId(s16);
extern s32 bFinaWeaponMatchesResourceId(s32);
extern void bFinaWeaponBuildModelFileName(char *), bGetResourceDirectoryForName(char *, char *);
extern void bActorLoadStdFromCache(char *, char *), bFinaWeaponLoadStdFromCache(char *, char *);
extern void bTryStartActorMlkLoad(s8, s8);
extern void memFree(void *);
extern void drawQueueRenderAll(s32), gpCheckWaitDrawSyncOrAbortFrame(void), gfxClearDepthBuffer(void);
extern void fadeStartIn(f32);
extern void gfxCaptureFrameToTexture(void), texReleaseScreenCapture(void);
extern s32 texEnsureScreenCapture(s32);
/* [V] The wrapper forwards r3 unchanged to fn_802979B8. */
extern void texResetTextureStorage(s32);

/* [V] Registry addresses, order and terminal null checked at 802DBF38.
 * [I] Callback carrier types omit unused return-register contents. */
extern void bTaskNoOpSlot0(UnkTask *), bStageDrawFadedModelTask(UnkTask *), bStageDrawCameraFadedModelTask(UnkTask *);
extern void bEffectLoopModelMotionTask(UnkTask *), bStageDeformModelWaveTask(UnkTask *), bStageScrollModelUvTask(UnkTask *);
extern void bTaskNoOpSlot6(UnkTask *), bActorBattleTask(UnkTask *), bActorExecuteActionTask(UnkTask *);
extern void bActorAppearTask(UnkTask *), bActorHitReactionTask(UnkTask *), fn_80019E44(UnkTask *);
extern void fn_80019D7C(UnkTask *), bActorRemovalActionTask(UnkTask *), bActorTurnAndCycleMotionsTask(UnkTask *);
extern void bActorRetireTask(UnkTask *), bActorCommandTripletTask(UnkTask *), bActorStationaryActionTask(UnkTask *);
extern void bActorLoopMotionAtOriginTask(UnkTask *), bTaskNoOpLast(UnkTask *);
extern s32 bActorPreviewTask(UnkTask *);

const bRuntimeConstantPool bRuntimeConstants = {
    {{{2, 2, 1, 1, 8, 4, 8, 4, 2, 1},
      {8, 1, 8, 2, 4, 4, 8, 4, 1, 2},
      {8, 8, 4, 4, 2, 1, 2, 1, 4, 8}}},
    "MA%03d.MLD", "incorrect load chara No[%d]", "MB%03d.MLD", "MG%03d.MLD",
    "E1800000.MLD"
};
const char bPartySpecialMlkNameFormat[] = "D05000%02X.MLK";
const char bOpponentMlkNameFormat[] = "F05000%02X.MLK";
UnkTaskCallback bActorTaskCallbacks[22] = {
    bTaskNoOpSlot0, bStageDrawFadedModelTask, bStageDrawCameraFadedModelTask, bEffectLoopModelMotionTask, bStageDeformModelWaveTask,
    bStageScrollModelUvTask, bTaskNoOpSlot6, bActorBattleTask, bActorExecuteActionTask, bActorAppearTask,
    bActorHitReactionTask, fn_80019E44, fn_80019D7C, bActorRemovalActionTask, bActorTurnAndCycleMotionsTask,
    bActorRetireTask, bActorCommandTripletTask, (UnkTaskCallback)bActorPreviewTask, bActorStationaryActionTask,
    bActorLoopMotionAtOriginTask, bTaskNoOpLast, 0
};
bLoaderDelayCounter bLoaderCompletionDelay;
__declspec(section ".sdata2") const char bActorZeroStdNameFormat[] = "%s0.STD";
__declspec(section ".sdata2") const char bActorStdNameFormat[] = "%s.STD";
typedef struct LoaderDelay { f32 value; u8 padding[4]; } LoaderDelay;
extern const f32 lbl_80348560, bInitialVectorZero;
extern const LoaderDelay bLoaderFadeInDuration;

static inline void format_name(const bRuntimeConstantPool *pool, char *name, s32 id, s16 slotId)
{
    if (slotId < 4) sprintf(name, pool->partyModelNameFormat, (s16)id);
    else {
        if ((s16)id < 0) debugPrintf(pool->invalidModelIdMessage, (s16)id);
        if ((s16)id < 128) sprintf(name, pool->opponentModelNameFormat, (s16)id);
        else {
            s32 converted = bActorResolveBaseModelId(id);
            sprintf(name, pool->extendedModelNameFormat, (s16)converted - 128);
        }
    }
}

static inline s32 cache_missing(s32 id, s32 *resourceIds)
{
    s16 i;
    for (i = 0; i < 128; resourceIds++, i++) {
        if (id == *resourceIds) return 0;
        if (*resourceIds == 0) return 1;
    }
    return 1;
}

/* NON_MATCHING: bInputHistoryMatchesPattern - Five table/index/cursor and declaration forms retain only the volatile history/counter register exchange; full mask copy, signed patternIndex and ten tests were reviewed. */
s32 bInputHistoryMatchesPattern(s8 patternIndex)
{
    bInputPatterns patterns = bRuntimeConstants.inputPatterns;
    u32 *mask = patterns.masks[patternIndex];
    s8 i;
    for (i = 0; i < 10; mask++, i++) {
        if (!(lbl_8030A10C.inputHistory[i] & *mask)) break;
    }
    return i >= 10;
}

void bClearInputHistory(void)
{
    s8 i;
    for (i = 0; i < 10; i++) lbl_8030A10C.inputHistory[i] = 0;
}

/* [V] The complete reference body is a single return instruction. */
void fn_8002F670(void) {}

s32 bIsResourceLoadGateOpen(void)
{
    switch (lbl_8034733C) {
    case 7:
        if (lbl_8030A10C.loaderTask == 0 && bAreResourceRequestsLoaded() != 0) return 1;
        else return 0;
    default: return 1;
    }
}

/* NON_MATCHING: bUpdateRuntimeAndInputHistory - Five source forms retain pointer-register exchange and zero setup; selected candidate preserves the incoming r29 loop index consumed conditionally by the complete resource-release callee. */
void bUpdateRuntimeAndInputHistory(void)
{
    u32 input;
    /* [V] The original loop counter also reaches the conditional r29 use in
     * bDestroyMldResource; this source form preserves it in the compiled candidate. */
    fn_80017320();
    switch (lbl_8034733C) {
    case 3: {
        s16 i;
        for (i = 0; i < 12; i++) {
            UnkTask *task = lbl_80309E24[i];
            if (task != 0) {
                bMotionResourceActorView *actor = ((bActorLoadRequestView *)task->unk24)->actor;
                if (actor->motionResource != 0) {
                    bDestroyMldResource(actor->motionResource, 1);
                    actor->motionResource = 0;
                }
            }
        }
        break;
    }
    }
    bStatusPanelRetireRemainingSide();
    input = padButtonRepeatStates[lbl_8034757C].pressedButtons;
    if (input != 0) {
        lbl_8030A10C.inputHistory[lbl_8030A10C.inputHistoryIndex] = input;
        lbl_8030A10C.inputHistoryIndex++;
        if (lbl_8030A10C.inputHistoryIndex >= 10) lbl_8030A10C.inputHistoryIndex = 0;
        lbl_8030A10C.inputIdleFrames = 0;
    } else {
        lbl_8030A10C.inputIdleFrames++;
        if (lbl_8030A10C.inputIdleFrames > 60) {
            lbl_8030A10C.inputIdleFrames = 0;
            lbl_8030A10C.inputHistoryIndex = 0;
        }
    }
}

s32 bActorQueueUntrackedStdLoads(s8 mode, UnkTask *owner)
{
    const bRuntimeConstantPool *pool = &bRuntimeConstants;
    char name[32], base[32], spare[32];
    s32 resourceId;
    s8 start, end;
    UnkTask *task;
    s32 queuedActors = 0;
    s16 i;
    bResetResourceRequests();
    switch (mode) {
    case 0: start = 0; end = 4; break;
    case 1: start = 4; end = 12; break;
    case 2:
    default: start = 0; end = 12; break;
    }
    for (i = start; i < end; i++) {
        task = lbl_80309700[i];
        if (task != 0) {
            bActorLoadRequestView *actor = task->unk24;
            format_name(pool, name, actor->modelId, actor->slotId);
            strcpy(base, name);
            strcpy(spare, name);
            stripFileExtension(base);
            bParseResourceFileName(name, &resourceId);
            if (cache_missing(resourceId, ((bResourceLoaderWork *)owner->unk24)->resourceIds)) {
                sprintf(name, bActorZeroStdNameFormat, base);
                bAddUniqueNamedFileRequest(lbl_80347398, name, resourceId);
                queuedActors++;
            }
        }
    }
    bTryStartStdCacheLoad();
    return queuedActors;
}

/* NON_MATCHING: bActorQueueModelAndStdLoads - Six source rounds retain register allocation, explicit slotId narrowing and repetition-cursor scheduling; reviewed all modes, full-width store progression, signed count wrapping, aliases and callee contracts. */
s32 bActorQueueModelAndStdLoads(s8 mode, s32 includeSharedEffect, UnkTask *owner)
{
    const bRuntimeConstantPool *pool = &bRuntimeConstants;
    char name[32], base[32], spare[32];
    s32 resourceId, sharedEffectId;
    s8 start, end;
    s16 i;
    s32 queuedActors = 0;
    s16 trackedIdCount = 0;
    bResetResourceRequests();
    if (includeSharedEffect) {
        bResourceRequestView *cache = lbl_80347398;
        bParseResourceFileName((char *)pool->sharedEffectModelName, &sharedEffectId);
        if (bStdQueueMissingResource(cache, sharedEffectId, -1) != 0) trackedIdCount = 1;
    }
    switch (mode) {
    case 0: case 3: case 5: start = 0; end = 4; break;
    case 1: case 4: start = 4; end = 12; break;
    default: start = 0; end = 12; break;
    }
    for (i = start; i < end; i++) {
        UnkTask *task = lbl_80309700[i];
        if (task != 0) {
            bActorLoadRequestView *actor = task->unk24;
            format_name(pool, name, actor->modelId, actor->slotId);
            strcpy(base, name);
            strcpy(spare, name);
            stripFileExtension(base);
            bParseResourceFileName(name, &resourceId);
            if (cache_missing(resourceId, ((bResourceLoaderWork *)owner->unk24)->resourceIds)) {
                s16 repeats;
                s32 writeIndex;
                if (mode < 5) {
                    bStdQueueMissingResource(lbl_80347398, resourceId, resourceId);
                    ((bResourceLoaderWork *)owner->unk24)->resourceIds[trackedIdCount] = resourceId;
                    sprintf(name, bActorStdNameFormat, base);
                    bAddUniqueNamedFileRequest(lbl_80347398, name, resourceId);
                    ((bResourceLoaderWork *)owner->unk24)->resourceIds[(s16)(trackedIdCount + 1)] = resourceId;
                    trackedIdCount += 2;
                    if (mode < 3) {
                        sprintf(name, bActorZeroStdNameFormat, base);
                        bAddUniqueNamedFileRequest(lbl_80347398, name, resourceId);
                        ((bResourceLoaderWork *)owner->unk24)->resourceIds[trackedIdCount++] = resourceId;
                    }
                }
                repeats = bActorQueueItemModelResources(lbl_80347398, spare, actor->modelId, actor->slotId, resourceId);
                /* [V] The reference tests a signed halfword count but advances
                 * its store offset without halfword truncation inside this loop. */
                writeIndex = trackedIdCount;
                while (repeats != 0) {
                    ((bResourceLoaderWork *)owner->unk24)->resourceIds[writeIndex] = resourceId;
                    writeIndex++;
                    repeats--;
                }
                trackedIdCount = writeIndex;
                queuedActors++;
            }
            if (actor->modelId == 2 && actor->slotId < 4) trackedIdCount = bFinaWeaponQueueModelAndStdLoads(owner, trackedIdCount);
        }
    }
    bTryStartResourceRequestLoad();
    return queuedActors;
}

void bActorQueuePartySpecialMlkFiles(void)
{
    char name[32];
    s16 i;
    for (i = 0; i < 4; i++) {
        UnkTask *task = lbl_80309700[i];
        if (task != 0) {
            bActorLoadRequestView *actor = task->unk24;
            if (actor->modelId == 2 && actor->slotId < 4) {
                s16 id = bFinaWeaponGetModelId(i);
                if (id >= 15 && id < 26) {
                    sprintf(name, bPartySpecialMlkNameFormat, id);
                    bAddUniqueNamedFileRequest(lbl_80347398, name, 0);
                }
            }
        }
    }
}

void bActorQueueOpponentMlkFiles(void)
{
    char name[32];
    s16 i;
    for (i = 4; i < 12; i++) {
        UnkTask *task = lbl_80309700[i];
        if (task != 0) {
            s16 id = bActorResolveBaseModelId(((bActorLoadRequestView *)task->unk24)->modelId);
            sprintf(name, bOpponentMlkNameFormat, id);
            bAddUniqueNamedFileRequest(lbl_80347398, name, 0);
        }
    }
}

void bEnqueueDrawCallback(bQueuedCallback callback, void *user, u32 flags)
{
    bCallbackNode *node;
    bCallbackNode *tail = lbl_8030A10C.drawCallbacks;
    if (tail == 0) {
        memAllocFilled((void **)&lbl_8030A10C.drawCallbacks, sizeof(*node), 0);
        lbl_8030A10C.drawCallbacks->callback = callback;
        lbl_8030A10C.drawCallbacks->userData = user;
        lbl_8030A10C.drawCallbacks->flags = flags;
    } else {
        for (;;) {
            if (tail->next == 0) break;
            tail = tail->next;
        }
        memAllocFilled((void **)&node, sizeof(*node), 0);
        tail->next = node;
        node->previous = tail;
        node->callback = callback;
        node->userData = user;
        node->flags = flags;
    }
}

/* NON_MATCHING: bFlushDrawCallbacks - Five list/declaration forms retain only volatile pointer allocation during relinking; full callback/free order, pre-null link read and retained second-pass head agree. */
void bFlushDrawCallbacks(void)
{
    bCallbackNode *node = lbl_8030A10C.drawCallbacks;
    while (node != 0) {
        if (node->flags & 0x80000000) node->callback(node->userData);
        node = node->next;
    }
    if (lbl_8030A10C.flags & 0x40000000) gfxCaptureFrameToTexture();
    if (lbl_80302B10.enabled && lbl_8030A10C.drawCallbacks != 0) {
        bCallbackNode *third, *first, *second;
        first = lbl_8030A10C.drawCallbacks;
        second = first->next;
        /* [V] The reference reads this link before testing second for null. */
        third = second->next;
        if (second != 0 && third != 0) {
            lbl_8030A10C.drawCallbacks = first;
            first->next = third;
            third->next = second;
            second->next = 0;
        }
    }
    node = lbl_8030A10C.drawCallbacks;
    if (node != 0) {
        drawQueueRenderAll(1);
        gpCheckWaitDrawSyncOrAbortFrame();
        gfxClearDepthBuffer();
        while (node != 0) {
            if (!(node->flags & 0x80000000)) node->callback(node->userData);
            node = node->next;
        }
    }
    node = lbl_8030A10C.drawCallbacks;
    while (node != 0) {
        bCallbackNode *released = node;
        node = node->next;
        memFree(released);
    }
    lbl_8030A10C.drawCallbacks = 0;
    if (lbl_8034733C != 5) lbl_8030A10C.flags &= ~0x20000000;
    padFlushRumbleRequest();
}

UnkTaskCallback bGetActorTaskCallback(s16 index) { return bActorTaskCallbacks[index]; }

void bInitTextureStorage(void) { texResetTextureStorage(1000); }

void bInitRuntimeState(void)
{
    s16 row, column;
    s8 i;
    memset(lbl_80309EC8, 0, sizeof(lbl_80309EC8));
    bInitMldResourceStorage();
    memset(lbl_80309E5C, 0, sizeof(lbl_80309E5C));
    memset(lbl_80309E24, 0, 0x38);
    memset(&lbl_8030A10C, 0, sizeof(lbl_8030A10C));
    lbl_803472EC = 0;
    if (!(lbl_80310B3C.flags & 0x10)) lbl_8030A10C.flags |= 0x10000;
    lbl_8030A10C.unkEC = lbl_80348560;
    lbl_8030A10C.unk72 = -1;
    lbl_8030A10C.unk70 = 7;
    for (row = 0; row < 9; row++) {
        for (column = 0; column < 9; column++) lbl_8030A10C.unk14[row][column] = -1;
    }
    lbl_80347394 = 0;
    lbl_80309168.x = bInitialVectorZero;
    lbl_803472F8 = 0;
    lbl_803472F4 = 0;
    lbl_803472F0 = 0;
    lbl_80309168.y = bInitialVectorZero;
    lbl_80309168.z = bInitialVectorZero;
    for (i = 0; i < 20; i++) lbl_80309118[i] = 0;
}

void bActorBindLoadedResourceById(s32 id)
{
    const bRuntimeConstantPool *pool = &bRuntimeConstants;
    char name[32], destination[32];
    s32 resourceId;
    UnkTask *task;
    s16 i;
    if (bFinaWeaponMatchesResourceId(id) == 0) {
        for (i = 0; i < 12; i++) {
            task = lbl_80309700[i];
            if (task != 0) {
                bActorLoadRequestView *actor = task->unk24;
                format_name(pool, name, actor->modelId, actor->slotId);
                bParseResourceFileName(name, &resourceId);
                if (resourceId == id) {
                    lbl_8030A10C.resourceActorTask = task;
                    bGetResourceDirectoryForName(destination, name);
                    bActorLoadStdFromCache(destination, name);
                }
            }
        }
    } else {
        bFinaWeaponBuildModelFileName(name);
        bParseResourceFileName(name, &resourceId);
        if (resourceId == id) {
            bGetResourceDirectoryForName(destination, name);
            bFinaWeaponLoadStdFromCache(destination, name);
        }
    }
}

#pragma dont_inline on
s32 bActorPollResourceLoads(s32 *resourceIds, s32 bindCompleted)
{
    s16 i;
    s32 count = 0;
    for (i = 0; i < 128; i++) {
        s32 id = resourceIds[i];
        if (id != 0) {
            bResourceRequestView *entry = lbl_80347398;
            s16 j;
            for (j = 0; j < 128; entry++, j++) {
                if (id == entry->cacheId && entry->data == 0) break;
            }
            if (j == 128) {
                if (bindCompleted) {
                    bActorBindLoadedResourceById(id);
                    for (j = 0; j < 128; j++) if (resourceIds[j] == id) resourceIds[j] = 0;
                }
            } else count++;
        }
    }
    return count;
}
#pragma dont_inline reset

/* [V] The loader retains out-of-line calls to both complete loading passes. */
#pragma dont_inline on
void bResourceLoaderTask(UnkTask *task)
{
    bResourceLoaderWork *work = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        work->completionCountdown = 30;
        texEnsureScreenCapture(1);
        bLoaderCompletionDelay.frames = 0;
        break;
    case 1:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            lbl_8030A10C.loaderTask = 0;
            task->unk19[0] = 2;
        }
        break;
    case 2:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            bStdReloadSharedEntriesFromAram();
            lbl_8030A10C.loaderTask = 0;
            bActorQueueUntrackedStdLoads(2, task);
            task->unk19[0] = 3;
        }
        break;
    case 3:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            fadeStartIn(bLoaderFadeInDuration.value);
            task->unk19[0] = 4;
        }
        break;
    case 4:
        lbl_8030A10C.loaderTask = 0;
        bTryStartActorMlkLoad(0, 0);
        task->unk19[0] = 5;
        break;
    case 5:
        if (!(lbl_8030A10C.flags & 0x80000000)) task->unk19[0] = 8;
        break;
    case 6:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            lbl_8030A10C.loaderTask = 0;
            bActorQueueModelAndStdLoads(4, 1, task);
            task->unk19[0] = 7;
        }
        break;
    case 7:
        if ((s16)bActorPollResourceLoads(work->resourceIds, 1) == 0) {
            bActorPollResourceLoads(work->resourceIds, 1);
            task->unk19[0] = 11;
        }
        break;
    case 8:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            lbl_8030A10C.loaderTask = 0;
            bActorQueueModelAndStdLoads(3, 0, task);
            task->unk19[0] = 9;
        }
        break;
    case 9:
        if ((s16)bActorPollResourceLoads(work->resourceIds, 1) == 0) {
            bActorPollResourceLoads(work->resourceIds, 1);
            task->unk19[0] = 6;
        }
        break;
    case 11: task->unk19[0] = 12; break;
    case 12: task->unk19[0] = 10; break;
    case 10:
        lbl_8030A10C.loaderTask = 0;
        bRequestPartyMlkLoad();
        task->unk19[0] = 13;
        break;
    case 13:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            if (lbl_8030A10C.flags & 0x00400000) {
                lbl_8030A10C.flags &= ~0x00400000;
                task->unk19[0] = 15;
            } else if (lbl_8030A10C.flags & 0x00040000) {
                lbl_8030A10C.flags &= ~0x00040000;
                task->unk19[0] = 16;
            } else task->unk19[0] = 17;
        }
        break;
    case 15:
        if (lbl_8030A10C.flags & 0x00800000) task->unk19[0] = 17;
        break;
    case 16: task->unk19[0] = 17; break;
    case 17:
        if (lbl_8030A10C.flags & 0x00800000) work->completionCountdown = 0;
        else if (work->completionCountdown != 0) {
            work->completionCountdown--;
            if (padButtonRepeatStates[lbl_8034757C].heldButtons & 0x100) work->completionCountdown = 0;
        } else if (bIsPresentationWorkIdle() != 0) {
            if (lbl_803097F0[0] == 9 && bLoaderCompletionDelay.frames < 90) bLoaderCompletionDelay.frames++;
            else {
                u32 flags;
                s32 inactive;
                lbl_8034737C = 5;
                lbl_8030A10C.loaderTask = 0;
                task->unk18 |= 0x40;
                texReleaseScreenCapture();
                flags = lbl_8030A10C.flags;
                inactive = 0;
                flags |= 0x800;
                lbl_8030A10C.flags = flags;
                lbl_80302B10.enabled = inactive;
            }
        }
        break;
    }
    if (lbl_8030A10C.flags & 0x00800000) work->completionCountdown = 0;
}

#pragma dont_inline reset

void bCreateResourceLoaderTask(void)
{
    UnkTask *task = taskCreateAfterCurrent(lbl_803475A8, bResourceLoaderTask);
    memAllocFilled(&task->unk24, sizeof(bResourceLoaderWork), 0);
    lbl_8030A10C.loaderTask = task;
}

/* NON_MATCHING: bActorBuildModelFileName - Six formatter/id-carrier forms retain two halfword conversions scheduled around address setup; full incoming id forwarding, diagnostic continuation and all format branches agree. */
s32 bActorBuildModelFileName(char *name, s32 id, s16 slotId)
{
    const bRuntimeConstantPool *pool = &bRuntimeConstants;
    format_name(pool, name, id, slotId);
    return 1;
}

__declspec(section ".sdata2") const f32 lbl_80348560 = 1.5f;
__declspec(section ".sdata2") const f32 bInitialVectorZero = 0.0f;
/* [V] One lfs value followed by unused zero-filled section-end storage. */
__declspec(section ".sdata2") const LoaderDelay bLoaderFadeInDuration = {30.0f};
