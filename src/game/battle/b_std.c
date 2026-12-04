#include "game/battle/b_std.h"
#include "game/memory.h"
#include "game/battle/b_effect_commands.h"
#include "game/battle/b_std_category5_commands.h"
#include "game/battle/b_action_match.h"

#pragma dont_inline on

extern s32 fn_80017A14(bCommandActorView *);
extern u32 bActorTestStatusFlags(s8, u32);
extern s32 lbl_8034733C;
extern UnkTask *lbl_80347394;
extern s32 bActionCanUseSharedEffectEntries(UnkTask *);
extern void *bActionFindMlkFile(UnkTask *, s16, s16);
extern s32 bActionUsesSharedMotion(s16, s16, UnkTask *);
extern s32 bTryStartActionMlkLoad(UnkTask *, s32, s32);
extern void *bFindLoadedMldById(s32);
extern void bStageCreateGroupModels(bCommandEntry *);
extern void bStageSpawnRequestTasks(bCommandEntry *);
extern void bStageCreateNodeWaveTask(bCommandEntry *);
extern void bStageCreateNodeUvScrollTask(bCommandEntry *);
extern void bActorCreateFromStdDescriptors(bCommandEntry *);
extern void *aramLoadEntry(s32);
extern void stripFileExtension(char *);
extern void *memcpy(void *, const void *, u32);
extern char *strcpy(char *, const char *);
extern char *strcat(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern const char lbl_802ACC40[];
extern const char lbl_80348074[4];
extern const char lbl_80348078[4];

s32 bStdDispatchCommandForAction(UnkTask *task, s16 actionKind, s16 actionSubtype, s16 commandId, s16 commandCategory, bCommandEntry *entries) {
    bCommandActorView *actor = ((bCommandWorkView *)task->unk24)->actor;
    s16 savedActionKind = actor->actionKind;
    s16 savedActionSubtype = actor->actionSubtype;
    s32 result;
    actor->actionKind = actionKind;
    actor->actionSubtype = actionSubtype;
    result = bStdDispatchCommandEntries(task, entries, commandId, commandCategory);
    actor->actionKind = savedActionKind;
    actor->actionSubtype = savedActionSubtype;
    return result;
}

s32 bStdIsActorEffectCommandAllowed(u32 command, UnkTask *task) {
    bCommandActorView *actor = ((bCommandWorkView *)task->unk24)->actor;
    u32 actionFlags;
    if (actor->slotId >= 12) return 1;
    if ((s8)fn_80017A14(actor) == 2) {
        switch ((s32)command) {
        case 0x3000E: return 0;
        }
    }
    actionFlags = actor->actionFlags;
    if (actionFlags & 8) {
        switch ((s32)command) {
        case 0x30055: return 0;
        }
    }
    if (actionFlags & 0x100000) {
        switch ((s32)command) {
        case 0x30036: return actor->unk164 > -1.0f;
        case 0x30004: return 1;
        case 0x3000E:
            if (lbl_80347394 != 0) return 1;
            if ((s32)bActorTestStatusFlags(actor->slotId, 0x800) != 0) return 0;
        default: return 0;
        }
    }
    if ((s32)bActorTestStatusFlags(actor->slotId, 0x800) != 0 && lbl_8034733C != 7) {
        switch ((s32)command) {
        case 0x3000E: return 0;
        }
    }
    return 1;
}

void bStdSetCommandCategoryFilter(s16 commandCategory) {
    lbl_8030A10C.categoryFilter = commandCategory;
}

/* NON_MATCHING: bStdDispatchCommandEntries - pass 1: register assignment and zero-result branch layout differ after two forms; both dispatch stages reviewed. */
s32 bStdDispatchCommandEntries(UnkTask *task, bCommandEntry *entries, s16 commandId, s16 commandCategory) {
    u32 handledCount = 0;
    bCommandEntry *entry;
    if (entries != 0) {
        for (entry = entries;; entry++) {
            s16 entryCommandId = entry->commandId;
            s16 entryCommandCategory = entry->category;
            if (entryCommandId < 0) break;
            if (entryCommandId == commandId && entryCommandCategory == commandCategory) {
                s32 command = (s32)(((u32)(s32)entryCommandCategory << 16) | (u32)(s32)entryCommandId);
                s32 result = 0;
                if (bStdIsActorEffectCommandAllowed(command, task) != 0) {
                    switch (command) {
                    case 0x30007: case 0x30032: case 0x30041: case 0x3004E: break;
                    default: result = bEffectDispatchCommand(command, entry, task); break;
                    }
                }
                if (result == 0) result = bStdDispatchCategory5Command(command, entry, task);
                if (result != 0) handledCount++;
            }
        }
    }
    return (s32)handledCount;
}

/* NON_MATCHING: bStdFindActionOrCommandEntry - pass 1: register assignment, equality operand order and scheduling differ after two forms; all signed-byte modes reviewed. */
s32 bStdFindActionOrCommandEntry(bCommandEntry *entries, s16 actionKind, s16 actionSubtype, s16 commandId, s16 commandCategory, s8 searchMode, bCommandEntry **outEntry) {
    s32 found = 0;
    bCommandEntry *entry;
    u32 index;
    u32 command;
    if (entries != 0) {
        command = ((u32)(s32)commandCategory << 16) | (u32)(s32)commandId;
        for (entry = entries, index = 0;; entry++, index++) {
            s16 entryCommandId = entry->commandId;
            s16 entryCommandCategory = entry->category;
            bCommandCondition *condition;
            if (entryCommandId < 0) break;
            condition = entry->payload.pointer;
            switch (searchMode) {
            case 0:
                if (bActionMatches(condition->actionKind, condition->actionSubtype, actionKind, actionSubtype) != 0) found = 1;
                break;
            case 1:
                if ((((u32)(s32)entryCommandCategory << 16) | (u32)(s32)entryCommandId) == command) found = 1;
                break;
            case 2:
                if (bActionMatches(condition->actionKind, condition->actionSubtype, actionKind, actionSubtype) != 0 &&
                    (((u32)(s32)entryCommandCategory << 16) | (u32)(s32)entryCommandId) == command) found = 1;
                break;
            }
            if (found != 0) {
                *outEntry = entries + (s16)index;
                return 1;
            }
        }
    }
    return 0;
}

/* NON_MATCHING: bStdCountActionCommandEntries - pass 1: packed-command exclusion lowering and register allocation differ after two forms; optional filter and count reviewed. */
s32 bStdCountActionCommandEntries(bCommandEntry *entries, s16 actionKind, s16 actionSubtype, s16 commandId, s16 commandCategory) {
    u32 matchingCount = 0;
    s32 filterCommand = 0;
    bCommandEntry *entry;
    u32 wantedCommand;
    if (commandId >= 0 && commandCategory >= 0) filterCommand = 1;
    if (entries != 0) {
        wantedCommand = ((u32)(s32)commandCategory << 16) | (u32)(s32)commandId;
        for (entry = entries;; entry++) {
            s16 entryCommandId = entry->commandId;
            s16 entryCommandCategory = entry->category;
            bCommandCondition *condition;
            if (entryCommandId < 0) break;
            condition = entry->payload.pointer;
            if (bActionMatches(condition->actionKind, condition->actionSubtype, actionKind, actionSubtype) != 0) {
                s32 command = (s32)(((u32)(s32)entryCommandCategory << 16) | (u32)(s32)entryCommandId);
                if (command != 0x30041 && (filterCommand == 0 || command == wantedCommand)) matchingCount++;
            }
        }
    }
    return (s32)matchingCount;
}

s32 bStdDispatchSetupCommand(u32 command, bCommandEntry *entry) {
    s32 result = 1;
    switch (command) {
    case 0: bStageCreateGroupModels(entry); break;
    case 1: bStageSpawnRequestTasks(entry); break;
    case 2: bStageCreateNodeWaveTask(entry); break;
    case 3: bStageCreateNodeUvScrollTask(entry); break;
    case 4: break;
    case 0x10000: bActorCreateFromStdDescriptors(entry); break;
    default: result = 0; break;
    }
    return result;
}

void bStdDispatchSetupEntry(bCommandEntry *entry) {
    s16 commandId = entry->commandId;
    s16 commandCategory = entry->category;
    if (commandId >= 0) bStdDispatchSetupCommand(((u32)(s32)commandCategory << 16) | (u32)(s32)commandId, entry);
}

/* NON_MATCHING: bStdPrepareActionResourceRequests - pass 1: selector extension, branch layout and register assignment differ; Boolean return and resource paths reviewed. */
s32 bStdPrepareActionResourceRequests(UnkTask *task, bStdResourceRequest *requests, s16 actionKind, s16 actionSubtype) {
    bCommandWorkView *work = task->unk24;
    bCommandActorView *actor = work->actor;
    bCommandEntry *entries = work->resource->commands;
    bStdResourceRequest *request;
    u32 requestCount = 0;
    s32 useSharedEffects;
    void *mlkFile;
    requests->resourceId = -1;
    useSharedEffects = bActionCanUseSharedEffectEntries(task);
    if (useSharedEffects == 0) actor->flags |= 0x800000;
    else actor->flags &= 0xFF7FFFFF;
    bStdCollectMissingActionResources(requests, actionKind, actionSubtype, entries);
    if (actionKind == 0x1D) bStdCollectMissingActionResources(requests, actionKind, (s16)(actionSubtype + 300), entries);
    if (useSharedEffects != 0) bStdCollectMissingActionResources(requests, actionKind, actionSubtype, lbl_8030A10C.unk10);
    if (useSharedEffects != 0) {
        bStdCollectMissingActionResources(requests, actionKind, actionSubtype, lbl_8030A10C.unkC);
        bStdCollectMissingActionResources(requests, actionKind, (s16)(actionSubtype + 100), lbl_8030A10C.unkC);
    }
    if (bActionUsesSharedMotion(actionKind, actionSubtype, task) != 0) bStdCollectMissingActionResources(requests, 0x15, -1, lbl_8030A10C.unk10);
    for (request = requests; request->resourceId > 0; request++) requestCount++;
    if ((s16)requestCount == 0) return 0;
    if (useSharedEffects == 0) return 0;
    mlkFile = bActionFindMlkFile(task, actionKind, actionSubtype);
    if (mlkFile != 0) bTryStartActionMlkLoad(task, actionKind, actionSubtype);
    if (mlkFile != 0) {
        for (request = requests; request->resourceId > 0; request++) request->data = &request->data;
        return 0;
    }
    return 1;
}

/* NON_MATCHING: bStdCollectMissingActionResources - pass 1: record insertion layout, sentinel store addressing and register allocation differ after two forms; division and capacity paths reviewed. */
void bStdCollectMissingActionResources(bStdResourceRequest *requests, s16 actionKind, s16 actionSubtype, bCommandEntry *entries) {
    bCommandEntry *entry;
    if (entries != 0) {
        for (entry = entries;; entry++) {
            if (entry->commandId < 0) break;
            if (entry->category == 3) {
                bCommandCondition *condition = entry->payload.pointer;
                if (condition->resourceId != 0 && bActionMatches(actionKind, actionSubtype, condition->actionKind, condition->actionSubtype) != 0) {
                    s32 resourceId = condition->resourceId;
                    /* [V] Signed division by constant 100000 (80009430-4C).
                     * The positive divisor is nonzero and cannot cause INT_MIN/-1. */
                    s32 eligibleResource;
                    switch (resourceId / 100000) {
                    case 99: eligibleResource = 0; break;
                    default: eligibleResource = 1; break;
                    }
                    if (eligibleResource != 0) {
                        s16 index = 0;
                        if (bFindLoadedMldById(resourceId) == 0) {
                            bStdResourceRequest *request = requests;
                            while (request->resourceId > 0) {
                                if (resourceId == request->resourceId) goto next_entry;
                                index++;
                                request++;
                                if (index >= 128) goto next_entry;
                            }
                            request = requests + index;
                            request->resourceId = resourceId;
                            request->data = 0;
                            request->cacheId = -1;
                            request[1].resourceId = -1;
                        }
                    }
                }
            }
next_entry:;
        }
    }
}

/* NON_MATCHING: bStdQueueMissingResource - pass 1: loop entry and sentinel store addressing differ after two forms; duplicate and capacity paths reviewed. */
s32 bStdQueueMissingResource(bStdResourceRequest *requests, s32 resourceId, s32 cacheId) {
    s16 index = 0;
    bStdResourceRequest *request;
    if (bFindLoadedMldById(resourceId) != 0) return 0;
    request = requests;
    while (request->resourceId > 0) {
        if (resourceId == request->resourceId) return 0;
        index++;
        request++;
        if (index >= 128) return 0;
    }
    request = requests + index;
    request->resourceId = resourceId;
    request->data = 0;
    request->cacheId = cacheId;
    request[1].resourceId = -1;
    return 1;
}

bCommandEntry *bStdReplaceSerializedEntries(bCommandEntry *oldEntries, bCommandEntry *serializedEntries, void *sourceAllocation) {
    s16 entryCount;
    bCommandEntry *serializedEntry, *runtimeEntry, *entries;
    s16 index;
    if (oldEntries != 0) {
        bStdReleaseEntryPayloads(oldEntries);
        memFree(oldEntries);
    }
    entryCount = bStdCountEntriesIncludingTerminator(serializedEntries);
    entries = fn_801E1C7C((u32)(s32)entryCount * 16U);
    serializedEntry = serializedEntries;
    runtimeEntry = entries;
    for (index = 0; index < entryCount; serializedEntry++, runtimeEntry++, index++) {
        *runtimeEntry = *serializedEntry;
        if (bStdAllocEntryPayload(runtimeEntry) != 0)
            memcpy(runtimeEntry->payload.pointer, (u8 *)serializedEntries + serializedEntry->payload.offset, runtimeEntry->payloadSize);
    }
    if (sourceAllocation != 0) memFree(sourceAllocation);
    else memFree(serializedEntries);
    return entries;
}

/* NON_MATCHING: bStdReloadSharedEntriesFromAram - pass 1: allocation argument shuffling omits two redundant moves after inlining was disabled; both reload paths reviewed. */
void bStdReloadSharedEntriesFromAram(void) {
    void *sourceAllocation = aramLoadEntry(5);
    bCommandEntry *entries = bStdReplaceSerializedEntries(lbl_8030A10C.unkC, (bCommandEntry *)((u8 *)sourceAllocation + 16), sourceAllocation);
    lbl_8030A10C.unkC = entries;
    lbl_8030A10C.unk180 = bCommandBuildRangeList(entries);
    sourceAllocation = aramLoadEntry(6);
    entries = bStdReplaceSerializedEntries(lbl_8030A10C.unk10, (bCommandEntry *)((u8 *)sourceAllocation + 16), sourceAllocation);
    lbl_8030A10C.unk10 = entries;
    lbl_8030A10C.unk184 = bCommandBuildRangeList(entries);
}

void bStdLoadEntriesFromDirectory(char *directory, char *fileName, bCommandEntry **outEntries) {
    char baseName[64];
    char stdPath[128];
    strcpy(baseName, fileName);
    stripFileExtension(baseName);
    if ((s32)(u8)directory[0] != 0x2F) {
        strcpy(stdPath, lbl_80348074);
        strcat(stdPath, directory);
        strcat(stdPath, baseName);
        strcat(stdPath, lbl_80348078);
    } else sprintf(stdPath, lbl_802ACC40, directory, baseName);
    bStdLoadFileEntries(stdPath, outEntries, 1);
}

void bStdFreeEntries(bCommandEntry *entries) {
    bCommandEntry *entry;
    for (entry = entries;; entry++) {
        void *data;
        if (entry->commandId < 0) break;
        data = entry->payload.pointer;
        if (data != 0) memFree(data);
    }
    memFree(entries);
}

void bStdSetEntryLoadContext(u32 loadContext, bCommandEntry *entry) {
    if (entry->commandId >= 0) entry->loadContext = loadContext;
}
