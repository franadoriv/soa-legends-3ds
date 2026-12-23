#include "game/model/mld_group.h"
#include "game/memory.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

#define WORK(task) ((mldActorWork *)(task)->unk24)
#define SDATA2 __declspec(section ".sdata2")

extern void *memset(void *, s32, u32);
extern s32 strcmp(const char *, const char *);
extern s32 strncmp(const char *, const char *, u32);
extern char *strcpy(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern s32 strCompareIgnoreCase(const char *, const char *);
extern void fioSplitPath(char *, char *, char *);
extern mldGroup *fioTakeLoadedData(fioLoadHandle *);
/* [V] The request stores a full metadata word, then forwards it as r3 to
 * its callback (801CC358/801CBFDC). The caller explicitly zero-extends IDs. */
extern fioLoadHandle *fioRequestLoadWithCallback(const char *, void (*)(u32, mldLoadResult *), u32);
extern s32 dvdFileExists(char *);
extern mldGroup *mldLoadTexturesAndRelocate(mldGroup *);
extern mldGroup *mldLoadFile(char *);
extern void debugPrintf(const char *, ...);
extern void fldEnvInitGroupVisibility(mldGroup *);
extern s32 fldEnvDetachGroup(mldGroup *);
extern void sbPruneOrphanedEntryNodes(void);
extern s32 collisionReleaseObjectSlot(u16);
extern UnkTask *taskFindInList(UnkTask *);
extern s32 taskRequestDestroy(UnkTask *);
extern void colliderListRemove(mldColliderView *);
extern s32 texReleaseMldTextures(mldGroup *, s32);
extern s32 collisionBuildObjectSlotWithNeighbors(u16, mldGroup *);
extern UnkTask *mapCreateFileRecordChildTask(UnkTask *, u32, mldGroup *);
extern s32 scptTskInit(UnkTask *);
/* [V] 8015EBF4 invokes slot 13 with the saved task and saved work in r3/r4;
 * unlike the ordinary slots its return value is not consumed. */
extern void scptTskSetActorCallback(mldActorWork *, s32,
                        s32 (*)(UnkTask *, mldActorWork *));
extern void mldSetLinkedActorDrawMode(mldActorWork *, s32);
extern s32 scptTskUpdateActor(mldActorWork *);
extern s32 fldEnvUpdateActorVisibility(mldActorWork *);
extern void actorRecordModelWithMotionOffset(mldActorWork *);
extern void scptTskReleaseActor(mldActorWork *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern s32 texLoadTexList(mldTextureList *);
extern s32 texListRelease(mldTextureList *, s32);
extern void gfxInitQuad(fldMoonQuadData *);
extern f32 fn_80291A5C(f32);
extern f32 njSin(s32);
extern f32 njCos(s32);
extern u32 __cvt_fp2unsigned(f64);
extern void gfxPushClipZ(void), gfxPopClipZ(void);
extern void njClipZ(f32, f32);
extern void drawStateInitDefault(fldMoonDrawState *);
extern void drawStatePush(fldMoonDrawState *);
extern void fn_80296EEC(s32, s32, s32);
extern void gfxDrawTransformedQuad(s32, fldMoonQuadData *);
extern void drawStatePop(s32);
extern mldActorWork *scptTskGetControlledActor(mldActorWork *);
extern mldActorWork *taskGetWorkById(u32);
extern s32 effGetNodeTransform(mldActorWork *, u32,
                     mldVector *, mldAngles *);
extern void njPushMatrixEx(void), fn_80286EE8(void), fn_8028B498(void);
extern void njUnitMatrix(void *);
extern void njTranslateEx(mldVector *);
extern void njRotateEx(mldAngles *, s32);
extern void njCalcPoint(void *, mldVector *, mldVector *);
extern void njRotateZXY(void *, s32, s32, s32);
extern void effMatrixToAnglesYXZ(void *, mldAngles *);
extern s32 njPopMatrixEx(void);
extern u16 motionSampleTransformAtFrame(mldMotion *, mldVector *,
                     mldAngles *, mldVector *, f32);
extern void colliderUpdateWorldShapes(mldColliderView *);
extern void actorDrawTextureRange(mldActorWork *, u32, u32);

extern mldGroupRecord *lbl_80347460;
extern s32 lbl_8034745C;
extern s16 lbl_80347458;
extern char *lbl_8034746C;
extern UnkTask *lbl_8034758C, *lbl_80347590, *lbl_80347594;
extern mldActorWork *lbl_80347450;
extern s32 lbl_803473A8, lbl_80311AC0;
extern f32 lbl_80346788, lbl_8034678C, lbl_80347560;
extern const char lbl_802B24C8[], lbl_802B3048[], lbl_802B3058[];
extern mldVector lbl_802B3078;
/* Asset prefixes have external ownership; their text is never reproduced. */
SDATA2 extern const char lbl_80349C18[], lbl_80349C1C[], lbl_80349C24[];
SDATA2 extern const f32 modifiZero, modifiFrameStep;
SDATA2 extern const f32 fldMoonTaskPriority, fldMoonHalfWrapX, fldMoonWrapX, fldMoonNegativeHalfWrapX;
SDATA2 extern const f32 fldMoonHalfWrapZ, fldMoonWrapZ, fldMoonNegativeHalfWrapZ, fldMoonFadeDistanceScale;
SDATA2 extern const f32 fldMoonQuarterTurn, fldMoonHeightScale, fldMoonAlphaScale, fldMoonNearClip;
SDATA2 extern const f32 fldMoonFarClipValues[2], motscptInitialFrameAndSpeed, motscptFarClip;
SDATA2 extern const f64 modifiUnsignedFloatBias, motscptSignedFloatBias;

fldMoonQuadData fldMoonQuad;
mldEntryIndex mldEntryIdIndex;
/* [V] ELF section inspection: these NOBITS sizes match 0x88/8, but MWCC
 * gives both sections alignment 8 versus the reference's 4. Keep the unit
 * on its assembly fallback until section alignment and code both match. */

static inline void rebuildIndex(void)
{
    u32 count;
    mldGroup *group;
    mldGroupRecord *record;
    mldEntry *entry;
    if (mldEntryIdIndex.entries != 0) {
        if (mldEntryIdIndex.entries != 0)
            memset(mldEntryIdIndex.entries, 0, 0x40000);
        for (record = lbl_80347460; record != 0; record = record->next) {
            group = record->group;
            if (mldEntryIdIndex.entries != 0 && group != 0) {
                entry = group->entries;
                count = group->count;
                /* [V] This is a post-tested 32-bit countdown, even for zero. */
                do {
                    if (entry->id < 0x10000U)
                        mldEntryIdIndex.entries[entry->id] = entry;
                    --count;
                    ++entry;
                } while (count != 0);
            }
        }
        sbPruneOrphanedEntryNodes();
    }
}

static inline mldGroupRecord *findGroup(mldGroup *group)
{
    mldGroupRecord *record = lbl_80347460;
    while (record != 0) {
        if (record->group == group) return record;
        record = record->next;
    }
    return 0;
}

static inline mldGroupRecord *findName(char *basename)
{
    mldGroupRecord *record = lbl_80347460;
    while (record != 0) {
        if (strCompareIgnoreCase(basename, record->name) == 0) return record;
        record = record->next;
    }
    return 0;
}

typedef struct mldPendingEntryTask {
    UnkTask *parent;
    mldEntry *entry;
    UnkTask *task;
} mldPendingEntryTask;

static inline mldPendingEntryTask *findPending(u16 id, mldPendingEntryTask *pending, s32 count)
{
    while (count > 0) {
        --count;
        if (id == (u16)pending->entry->id) return pending;
        ++pending;
    }
    return 0;
}

void mldUnregisterGroupOrId(s32 id, mldGroup *group)
{
    mldGroupRecord **link = &lbl_80347460;
    mldGroupRecord *record = lbl_80347460;
    while (record != 0) {
        if (record->group == group || record->id == id) {
            *link = record->next;
            memFree(record);
            break;
        }
        link = &record->next;
        record = record->next;
    }
    {
        mldGroupRecord *indexRecord;
        u32 indexCount;
        mldGroup *indexGroup;
        mldEntry *indexEntry;
        if (mldEntryIdIndex.entries != 0) {
            if (mldEntryIdIndex.entries != 0)
                memset(mldEntryIdIndex.entries, 0, 0x40000);
            for (indexRecord = lbl_80347460; indexRecord != 0;
                 indexRecord = indexRecord->next) {
                indexGroup = indexRecord->group;
                if (mldEntryIdIndex.entries != 0 && indexGroup != 0) {
                    indexEntry = indexGroup->entries;
                    indexCount = indexGroup->count;
                    do {
                        if (indexEntry->id < 0x10000U)
                            mldEntryIdIndex.entries[indexEntry->id] = indexEntry;
                        --indexCount;
                        ++indexEntry;
                    } while (indexCount != 0);
                }
            }
            sbPruneOrphanedEntryNodes();
        }
    }
}

/* NON_MATCHING: mldFindEntryByIdCached - pass 1: structured search variants retain different branch layout and registers; cache hit, fallback and miss reviewed. */
mldEntry *mldFindEntryByIdCached(u16 id, mldGroup **cachedGroup)
{
    mldEntrySearchResult result;
    s32 found;
    mldGroupRecord *record;
    if (cachedGroup != 0 && *cachedGroup != 0 && mldFindGroupEntryById(id, *cachedGroup, &result) == 1)
        return result.entry;
    record = lbl_80347460;
    for (;;) {
        if (record == 0) {
            found = 0;
            break;
        }
        if (mldFindGroupEntryById(id, record->group, &result) == 1) {
            found = 1;
            break;
        }
        record = record->next;
    }
    if (found == 1) {
        if (cachedGroup != 0) *cachedGroup = result.group;
        return result.entry;
    }
    return 0;
}

/* NON_MATCHING: mldFindEntryByIdCachedAlt - pass 1: structured search variants retain different branch layout and registers; both lookup stages reviewed. */
mldEntry *mldFindEntryByIdCachedAlt(u16 id, mldGroup **cachedGroup)
{
    mldEntrySearchResult result;
    s32 found;
    mldGroupRecord *record;
    if (cachedGroup != 0 && *cachedGroup != 0 && mldFindGroupEntryById(id, *cachedGroup, &result) == 1)
        return result.entry;
    record = lbl_80347460;
    for (;;) {
        if (record == 0) {
            found = 0;
            break;
        }
        if (mldFindGroupEntryById(id, record->group, &result) == 1) {
            found = 1;
            break;
        }
        record = record->next;
    }
    if (found == 1) {
        if (cachedGroup != 0) *cachedGroup = result.group;
        return result.entry;
    }
    return 0;
}

s32 mldRegisterGroupById(s32 id, mldGroup *group)
{
    s32 success;
    if (id == -1 || group == 0) return 0;
    fldEnvInitGroupVisibility(group);
    success = 1;
    if (mldRegisterGroupRecord(0, id, group, 0) == 0) success = 0;
    return success;
}

mldGroupRecord *mldFindGroupRecordByBaseName(char *name)
{
    char basename[0x20];
    mldGroupRecord *record;
    fioSplitPath(name, 0, basename);
    for (record = lbl_80347460; record != 0; record = record->next)
        if (strCompareIgnoreCase(basename, record->name) == 0) return record;
    return 0;
}

#pragma dont_inline on
s32 mldFindGroupEntryById(u32 id, mldGroup *group, mldEntrySearchResult *result)
{
    mldEntry *entry;
    u32 count;
    if (group == 0) return 0;
    entry = group->entries;
    count = group->count;
    do {
        if (entry->id == id) {
            result->group = group;
            result->entry = entry;
            result->task = entry->task;
            return 1;
        }
        --count;
        ++entry;
    } while (count != 0);
    result->group = 0;
    result->entry = 0;
    result->task = 0;
    return 0;
}
#pragma dont_inline reset

/* NON_MATCHING: mldFindTaskById - pass 1: pendingWrite-of-line search restored; task and list registers remain exchanged; full-width ID and miss reviewed. */
UnkTask *mldFindTaskById(u32 id)
{
    mldEntrySearchResult result;
    UnkTask *task = 0;
    mldGroupRecord *record;
    for (record = lbl_80347460; record != 0; record = record->next) {
        if (mldFindGroupEntryById(id, record->group, &result) == 1) {
            task = result.task;
            break;
        }
    }
    return task;
}

void mldUnregisterGroup(mldGroup *group)
{
    mldGroupRecord *record = lbl_80347460;
    mldGroupRecord **link = &lbl_80347460;
    while (record != 0) {
        if (record->group == group) {
            *link = record->next;
            memFree(record);
            --lbl_8034745C;
            break;
        }
        link = &record->next;
        record = record->next;
    }
    /* Keep the rebuild locals in this scope to preserve register allocation. */
    {
        mldGroupRecord *indexedRecord;
        u32 count;
        mldGroup *indexedGroup;
        mldEntry *entry;
        if (mldEntryIdIndex.entries != 0) {
            if (mldEntryIdIndex.entries != 0)
                memset(mldEntryIdIndex.entries, 0, 0x40000);
            for (indexedRecord = lbl_80347460; indexedRecord != 0;
                 indexedRecord = indexedRecord->next) {
                indexedGroup = indexedRecord->group;
                if (mldEntryIdIndex.entries != 0 && indexedGroup != 0) {
                    entry = indexedGroup->entries;
                    count = indexedGroup->count;
                    /* [V] This countdown is post-tested, including zero. */
                    do {
                        if (entry->id < 0x10000U)
                            mldEntryIdIndex.entries[entry->id] = entry;
                        --count;
                        ++entry;
                    } while (count != 0);
                }
            }
            sbPruneOrphanedEntryNodes();
        }
    }
}

void mldUnregisterGroupAlt(mldGroup *group)
{
    mldGroupRecord **link = &lbl_80347460;
    mldGroupRecord *record = lbl_80347460;
    while (record != 0) {
        if (record->group == group) {
            *link = record->next;
            memFree(record);
            --lbl_8034745C;
            break;
        }
        link = &record->next;
        record = record->next;
    }
    {
        mldGroupRecord *indexRecord;
        u32 indexCount;
        mldGroup *indexGroup;
        mldEntry *indexEntry;
        if (mldEntryIdIndex.entries != 0) {
            if (mldEntryIdIndex.entries != 0)
                memset(mldEntryIdIndex.entries, 0, 0x40000);
            for (indexRecord = lbl_80347460; indexRecord != 0;
                 indexRecord = indexRecord->next) {
                indexGroup = indexRecord->group;
                if (mldEntryIdIndex.entries != 0 && indexGroup != 0) {
                    indexEntry = indexGroup->entries;
                    indexCount = indexGroup->count;
                    do {
                        if (indexEntry->id < 0x10000U)
                            mldEntryIdIndex.entries[indexEntry->id] = indexEntry;
                        --indexCount;
                        ++indexEntry;
                    } while (indexCount != 0);
                }
            }
            sbPruneOrphanedEntryNodes();
        }
    }
}

#pragma dont_inline on
mldGroupRecord *mldRegisterGroupRecord(s32 externallyOwned, s32 id,
                               mldGroup *group, char *name)
{
    mldGroupRecord *record;
    for (record = lbl_80347460; record != 0; record = record->next) {
        if ((record->id == id && id != 0x7FFF) ||
            (record->group == group && record->group != 0)) return 0;
        if (name != 0 && strcmp(record->name, name) == 0) return 0;
    }
    record = fn_801E1C7C(sizeof(*record));
    if (name != 0) fioSplitPath(name, 0, record->name);
    else record->name[0] = 0;
    record->id = id;
    record->group = group;
    record->file = 0;
    record->externallyOwned = externallyOwned;
    record->next = lbl_80347460;
    lbl_80347460 = record;
    ++lbl_8034745C;
    return record;
}
#pragma dont_inline reset

mldGroupRecord *mldRegisterBorrowedGroup(s32 id, mldGroup *group, char *name)
{
    return mldRegisterGroupRecord(1, id, group, name);
}

mldGroupRecord *mldRegisterOwnedGroup(s32 id, mldGroup *group, char *name)
{
    return mldRegisterGroupRecord(0, id, group, name);
}

void mldReleaseAllGroupRecords(void)
{
    mldGroupRecord *record;
    mldGroupRecord *other;
    mldGroupRecord **link;
    mldGroup *group;
    u32 count;
    mldEntry *entry;
    while ((record = lbl_80347460) != 0) {
        if (record->name[0] == 0 || record->externallyOwned == 1) {
            group = record->group;
            if (group != 0) {
                link = &lbl_80347460;
                record = lbl_80347460;
                while (record != 0) {
                    if (record->group == group) {
                        *link = record->next;
                        memFree(record);
                        --lbl_8034745C;
                        break;
                    }
                    link = &record->next;
                    record = record->next;
                }
                if (mldEntryIdIndex.entries != 0) {
                    if (mldEntryIdIndex.entries != 0)
                        memset(mldEntryIdIndex.entries, 0, 0x40000);
                    for (record = lbl_80347460; record != 0; record = record->next) {
                        group = record->group;
                        if (mldEntryIdIndex.entries != 0 && group != 0) {
                            entry = group->entries;
                            count = group->count;
                            do {
                                if (entry->id < 0x10000U)
                                    mldEntryIdIndex.entries[entry->id] = entry;
                                --count;
                                ++entry;
                            } while (count != 0);
                        }
                    }
                    sbPruneOrphanedEntryNodes();
                }
            }
        }
        /* [V] This deliberately reloads the head after the preceding removal. */
        if (lbl_80347460->name[0] != 0 || lbl_80347460->externallyOwned == 0) {
            if (lbl_80347460->group != 0) {
                if (lbl_80347460->file != 0) {
                    group = fioTakeLoadedData(lbl_80347460->file);
                    if (group != 0) {
                        other = findGroup(group);
                        other->file = 0;
                    }
                    lbl_80347460->file = 0;
                }
                mldReleaseGroup(lbl_80347460->group);
            } else {
                if (lbl_80347460->file != 0) {
                    fioCloseFile(lbl_80347460->file);
                    lbl_80347460->file = 0;
                }
                record = lbl_80347460;
                lbl_80347460 = record->next;
                memFree(record);
            }
        }
    }
    lbl_8034745C = 0;
    if (mldEntryIdIndex.entries != 0) memset(mldEntryIdIndex.entries, 0, 0x40000);
}

void mldInitGroupRecords(void)
{
    lbl_80347460 = 0;
    lbl_8034745C = 0;
    lbl_80347458 = 1000;
    if (mldEntryIdIndex.entries != 0) memset(mldEntryIdIndex.entries, 0, 0x40000);
}

void mldUnloadGroupByName(char *name)
{
    char basename[0x20];
    mldGroupRecord **link;
    mldGroupRecord *record;
    fioSplitPath(name, 0, basename);
    record = findName(basename);
    if (record != 0) {
        if (record->group != 0) {
            mldReleaseGroup(record->group);
            return;
        }
        if (record->file != 0) {
            fioCloseFile(record->file);
            record->file = 0;
        }
        link = &lbl_80347460;
        for (record = lbl_80347460; record != 0; record = record->next) {
            if (strcmp(record->name, name) == 0) {
                *link = record->next;
                memFree(record);
                --lbl_8034745C;
                return;
            }
            link = &record->next;
        }
    }
}

void mldReleaseGroup(mldGroup *group)
{
    mldGroupRecord *record;
    u32 count;
    mldEntry *entry;
    mldActorWork *work;
    s32 id;
    if (group != 0) {
        fldEnvDetachGroup(group);
        record = findGroup(group);
        id = record != 0 ? record->id : -1;
        if (id != -1 && id != 0x7FFF) collisionReleaseObjectSlot((u16)id);
        count = group->count;
        entry = group->entries;
        while (count-- != 0) {
            if (entry->task != 0 && taskFindInList(entry->task) != 0) {
                if ((entry->task->unk18 & 1) && taskRequestDestroy(entry->task) == 0) {
                    work = WORK(entry->task);
                    if (work->collision != 0) {
                        colliderListRemove(work->collision);
                        memFreeField(work->collision);
                        work->collision = 0;
                    }
                }
            }
            ++entry;
        }
        texReleaseMldTextures(group, 0);
#ifdef PORT_GUEST
        navalForgetGroup(group);
#endif
        memFree(group);
        {
            mldGroupRecord **link = &lbl_80347460;
            mldGroupRecord *removed = lbl_80347460;
            while (removed != 0) {
                if (removed->group == group) {
                    *link = removed->next;
                    memFree(removed);
                    --lbl_8034745C;
                    break;
                }
                link = &removed->next;
                removed = removed->next;
            }
        }
        {
            mldGroupRecord *indexRecord;
            u32 indexCount;
            mldGroup *indexGroup;
            mldEntry *indexEntry;
            if (mldEntryIdIndex.entries != 0) {
                if (mldEntryIdIndex.entries != 0)
                    memset(mldEntryIdIndex.entries, 0, 0x40000);
                for (indexRecord = lbl_80347460; indexRecord != 0;
                     indexRecord = indexRecord->next) {
                    indexGroup = indexRecord->group;
                    if (mldEntryIdIndex.entries != 0 && indexGroup != 0) {
                        indexEntry = indexGroup->entries;
                        indexCount = indexGroup->count;
                        do {
                            if (indexEntry->id < 0x10000U)
                                mldEntryIdIndex.entries[indexEntry->id] = indexEntry;
                            --indexCount;
                            ++indexEntry;
                        } while (indexCount != 0);
                    }
                }
                sbPruneOrphanedEntryNodes();
            }
        }
    }
}

mldGroup *mldTakeLoadedGroup(fioLoadHandle *file)
{
    mldGroup *group = fioTakeLoadedData(file);
    mldGroupRecord *record;
    if (group != 0) {
        record = findGroup(group);
        record->file = 0;
    }
    return group;
}

/* NON_MATCHING: mldOnGroupFileLoaded - pass 1: two source shapes leave a different frame/register allocation; callback metadata and updated load result reviewed. */
void mldOnGroupFileLoaded(u32 metadata, mldLoadResult *load)
{
    char basename[0x20];
    char *name;
    mldGroup *group;
    mldGroupRecord *record;
    u16 id;
    load->group = mldLoadTexturesAndRelocate(load->group);
    id = (u16)metadata;
    name = load->name;
    group = load->group;
#ifdef PORT_GUEST
    if (port_naval_scene()) navalSortGroup(group, name); /* a match's two ships come from their own scenes */
#endif
    if (id != 0x7FFF) collisionBuildObjectSlotWithNeighbors(id, group);
    mldCreateEntryTasks(group);
    fldEnvInitGroupVisibility(group);
    fioSplitPath(name, 0, basename);
    record = findName(basename);
    record->group = group;
}

/* NON_MATCHING: mldRequestGroupLoad - pass 1: registration is pendingWrite of line; request metadata widening changes code generation; full-word forwarding ABI reviewed. */
fioLoadHandle *mldRequestGroupLoad(char *name, u16 id)
{
    mldGroupRecord *record = mldRegisterGroupRecord(0, id, 0, name);
    record->file = fioRequestLoadWithCallback(name, mldOnGroupFileLoaded, (u16)id);
    return record->file;
}

mldGroup *mldInitLoadedGroup(mldGroup *group, char *name, u16 id)
{
    char basename[0x20];
    mldGroupRecord *record;
    if (id != 0x7FFF) collisionBuildObjectSlotWithNeighbors(id, group);
    mldCreateEntryTasks(group);
    fldEnvInitGroupVisibility(group);
    fioSplitPath(name, 0, basename);
    record = findName(basename);
    record->group = group;
    return group;
}

/* NON_MATCHING: mldLoadAndRegister - pass 1: pendingWrite-of-line registration/search restored; path-buffer frame and registers differ; both path selection branches reviewed. */
mldGroup *mldLoadAndRegister(char *name, u16 id)
{
    char path[0x4C];
    char basename[0x20];
    mldGroup *group;
    mldGroupRecord *record;
    mldRegisterGroupRecord(0, id, 0, name);
    if (dvdFileExists(name) == 0) sprintf(path, lbl_802B24C8, lbl_8034746C);
    else strcpy(path, name);
    group = mldLoadFile(path);
    if (id != 0x7FFF) collisionBuildObjectSlotWithNeighbors(id, group);
    mldCreateEntryTasks(group);
    fldEnvInitGroupVisibility(group);
    fioSplitPath(name, 0, basename);
    record = findName(basename);
    record->group = group;
    return group;
}

void mldFreeEntryIdIndex(void)
{
    memFree(mldEntryIdIndex.entries);
    mldEntryIdIndex.entries = 0;
}

void mldBuildEntryIdIndex(void)
{
    mldGroupRecord *record;
    u32 count;
    mldGroup *group;
    mldEntry *entry;
    mldEntryIdIndex.entries = fn_801E1A74(1, 0x40000);
    if (mldEntryIdIndex.entries != 0) {
        if (mldEntryIdIndex.entries != 0)
            memset(mldEntryIdIndex.entries, 0, 0x40000);
        for (record = lbl_80347460; record != 0; record = record->next) {
            group = record->group;
            if (mldEntryIdIndex.entries != 0 && group != 0) {
                entry = group->entries;
                count = group->count;
                do {
                    if (entry->id < 0x10000U)
                        mldEntryIdIndex.entries[entry->id] = entry;
                    --count;
                    ++entry;
                } while (count != 0);
            }
        }
        sbPruneOrphanedEntryNodes();
    }
}

UnkTask *mldLookupTaskById(u32 id)
{
    mldEntrySearchResult result;
    mldGroupRecord *record;
    UnkTask *task = 0;
    if (mldEntryIdIndex.entries != 0 && id < 0x10000U) {
        mldEntry *entry = mldEntryIdIndex.entries[id];
        if (entry != 0) task = entry->task;
        if (task != 0) return task;
    }
    for (record = lbl_80347460, task = 0; record != 0; record = record->next) {
        if (mldFindGroupEntryById(id, record->group, &result) == 1) {
            task = result.task;
            break;
        }
    }
    return task;
}

mldEntry *mldLookupEntryById(u32 id)
{
    if (mldEntryIdIndex.entries != 0 && id < 0x10000U)
        return mldEntryIdIndex.entries[id];
    return 0;
}

#pragma dont_inline on
mldEntry *mldIndexEntryById(mldEntry *entry)
{
    if (mldEntryIdIndex.entries != 0) {
        s32 id = (s32)entry->id;
        if (id >= 0 && id < 0x10000) mldEntryIdIndex.entries[id] = entry;
    }
    return entry;
}
#pragma dont_inline reset

s32 fldGetMapNameCount(void)
{
    return 0x9E;
}

/* NON_MATCHING: mldCreateEntryTasks - pass 1: structured dependency search and pendingWrite-of-line insertion tried; register/branch layout differs; all prefix and dependency paths reviewed. */
void mldCreateEntryTasks(mldGroup *group)
{
    mldPendingEntryTask *pending, *pendingWrite, *current, *parent;
    mldEntry *entry;
    s32 count = (s32)group->count;
    s32 pendingCount, createdCount, entryIndex, remaining;
    s32 deferred;
    pending = fn_801E1C7C((u32)count * sizeof(*pending));
    if (pending != 0) {
        entry = group->entries;
        pendingWrite = pending;
        pendingCount = 0;
        createdCount = 0;
        for (entryIndex = 0; entryIndex < count; ++entryIndex) {
            entry->task = 0;
            entry->id = (u16)entry->id;
            mldIndexEntryById(entry);
            deferred = 0;
            if (entry->auxiliaryResources->count != 0 && entry->parameters->count != 0 &&
                entry->auxiliaryResources->firstResource != 0) {
                pendingWrite->parent = 0;
                pendingWrite->entry = entry;
                if (entry->parameters->value[0].s == -1 ||
                    entry->parameters->value[0].u == entry->id) {
                    pendingWrite->task = mapCreateFileRecordChildTask(lbl_80347594, entryIndex, group);
                    ++createdCount;
                } else pendingWrite->task = 0;
                deferred = 1;
                ++pendingWrite;
                ++pendingCount;
            }
            if (deferred == 0) {
                if (strncmp(entry->name, lbl_80349C18, 3) == 0) {
                    if (strncmp(entry->name, lbl_80349C1C, 7) == 0 ||
                        strncmp(entry->name, lbl_802B3048, 8) == 0) {
                        mapCreateFileRecordChildTask(lbl_80347590, entryIndex, group);
                    } else if (strncmp(entry->name, lbl_80349C24, 7) == 0) {
                        mapCreateFileRecordChildTask(lbl_80347594, entryIndex, group);
                    } else {
                        mapCreateFileRecordChildTask(lbl_80347594, entryIndex, group);
                    }
                } else if (entry->id >= 0xC3B4U && entry->id <= 0xC737U) {
                    mapCreateFileRecordChildTask(lbl_8034758C, entryIndex, group);
                } else {
                    mapCreateFileRecordChildTask(lbl_80347590, entryIndex, group);
                }
            }
            ++entry;
        }
        if (pendingCount != createdCount) {
            do {
                current = pending;
                for (remaining = pendingCount; remaining > 0; --remaining, ++current) {
                    entry = current->entry;
                    if (current->task == 0) {
                        parent = findPending((u16)entry->parameters->value[0].u,
                                             pending, pendingCount);
                        if (parent != 0) {
                            if (parent->task != 0) {
                                current->parent = parent->task;
                                current->task = mapCreateFileRecordChildTask(parent->task, entry->index, group);
                                ++createdCount;
                            }
                        } else {
                            current->task = mapCreateFileRecordChildTask(lbl_80347594, entry->index, group);
                            ++createdCount;
                        }
                    }
                }
            } while (createdCount != pendingCount);
        }
        memFree(pending);
    }
}

s32 modifiCopyMotionState(UnkTask *task, mldActorWork *source)
{
    WORK(task)->frame = source->frame;
    WORK(task)->speed = source->speed;
    WORK(task)->motion = source->motion;
    return 0;
}

/* NON_MATCHING: modifi2 - pass 1: explicit owned-pool conversion changes frame/instruction scheduling; ordered and unordered comparison paths reviewed. */
void modifi2(UnkTask *task)
{
    mldActorWork *work = WORK(task);
    mldActorWork *initialized;
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        scptTskInit(task);
        scptTskSetActorCallback(work, 13, modifiCopyMotionState);
        mldSetLinkedActorDrawMode(work, 5);
        initialized = WORK(task);
        initialized->defaultMotionIndex = 0;
        initialized->state170 = 0;
        initialized->speed = modifiZero;
        initialized->frame = modifiZero;
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (scptTskUpdateActor(work) == 0) {
            if (fldEnvUpdateActorVisibility(work) == 1) actorRecordModelWithMotionOffset(work);
            if (work->motion != 0) {
                work->frame += work->speed;
                /* [V] The two bare ble branches test GT clear: their bodies
                 * require ordered 0 > speed and ordered 0 > frame. */
                if (modifiZero > work->speed) {
                    if (modifiZero > work->frame) {
                        work->wrapped = 1;
                        do {
                            work->frame = (f32)work->motion->frames + work->frame;
                        } while (work->frame < modifiZero);
                    }
                } else if (work->frame > ((f32)work->motion->frames - modifiFrameStep)) {
                    work->wrapped = 1;
                    /* [V] cror(eq,gt,eq) is ordered >=, excluding NaNs. */
                    if (work->frame >= (f32)work->motion->frames)
                        work->frame = modifiZero;
                }
            } else work->wrapped = 1;
        }
        break;
    case 2:
    case 0xFF:
        scptTskReleaseActor(work);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void modifi(UnkTask *task)
{
    mldActorWork *work = WORK(task);
    mldActorWork *initialized;
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        scptTskInit(task);
        scptTskSetActorCallback(work, 13, modifiCopyMotionState);
        mldSetLinkedActorDrawMode(work, 5);
        initialized = WORK(task);
        initialized->defaultMotionIndex = 0;
        initialized->state170 = 0;
        initialized->speed = modifiZero;
        initialized->frame = modifiZero;
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (scptTskUpdateActor(work) == 0 && fldEnvUpdateActorVisibility(work) == 1)
            actorRecordModelWithMotionOffset(work);
        break;
    case 2:
    case 0xFF:
        scptTskReleaseActor(work);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

/* NON_MATCHING: fldMoon2 - Render-state layout and register allocation differ; zero-radius, NaN, wrap and teardown paths reviewed. */
void fldMoon2(UnkTask *task)
{
    fldMoonDrawState render;
    mldActorWork *work = WORK(task);
    mldEntry *resource = work->resource;
    mldParameters *parameters = resource->parameters;
    f32 deltaX, deltaZ, distance, expandedDistance, radius;
    s32 angle;
    u32 alpha, color;
    if (lbl_80347450 != 0 && (task->unk19[0] == 0xFF || lbl_803473A8 != 0)) {
        switch (task->unk19[0]) {
        case 0:
            if ((u32)parameters->count < 7U) debugPrintf(lbl_802B3058, resource);
            texLoadTexList(work->resource->textures);
            gfxInitQuad(&fldMoonQuad);
            task->unk20 = fldMoonTaskPriority;
            ++task->unk19[0];
            break;
        case 1:
            fldMoonQuad.scale.y = parameters->value[2].f;
            fldMoonQuad.scale.x = parameters->value[2].f;
            fldMoonQuad.textures = work->resource->textures;
            deltaX = parameters->value[0].f - lbl_80347450->position.x;
            deltaZ = parameters->value[1].f - lbl_80347450->position.z;
            if (deltaX > fldMoonHalfWrapX) deltaX -= fldMoonWrapX;
            else if (deltaX < fldMoonNegativeHalfWrapX) deltaX += fldMoonWrapX;
            if (deltaZ > fldMoonHalfWrapZ) deltaZ -= fldMoonWrapZ;
            else if (deltaZ < fldMoonNegativeHalfWrapZ) deltaZ += fldMoonWrapZ;
            distance = fn_80291A5C(deltaX * deltaX + deltaZ * deltaZ);
            radius = parameters->value[3].f;
            expandedDistance = fldMoonFadeDistanceScale * distance;
            /* [V] Bare bgt skips only ordered greater-than, so NaNs enter. */
            if (!(expandedDistance > radius)) {
                angle = (s32)((fldMoonQuarterTurn * (radius - distance)) / radius);
                fldMoonQuad.position.y = fldMoonHeightScale * njSin(angle);
                fldMoonQuad.position.x =
                    (parameters->value[4].f / parameters->value[3].f) *
                    (deltaX * njCos(angle)) + lbl_80347450->position.x;
                fldMoonQuad.position.z =
                    (parameters->value[4].f / parameters->value[3].f) *
                    (deltaZ * njCos(angle)) + lbl_80347450->position.z;
                radius = parameters->value[3].f;
                /* [V] Use the actual runtime conversion, including its NaN
                 * and pendingWrite-of-range paths, instead of a C unsigned cast. */
                alpha = __cvt_fp2unsigned((fldMoonAlphaScale * parameters->value[5].f *
                                           (radius - expandedDistance)) / radius);
                if (alpha > 255U) alpha = 255;
                color = (alpha << 24) | 0xFFFFFFU;
                fldMoonQuad.colorData[0] = color;
                fldMoonQuad.colorData[1] = color;
                fldMoonQuad.colorData[2] = color;
                fldMoonQuad.colorData[3] = color;
                gfxPushClipZ();
                njClipZ(fldMoonNearClip, fldMoonFarClipValues[0]);
                drawStateInitDefault(&render);
                if (parameters->value[6].u != 0) {
                    render.mode = 8;
                    render.blend = 10;
                }
                drawStatePush(&render);
                fn_80296EEC(1, 3, 0);
                gfxDrawTransformedQuad(0, &fldMoonQuad);
                fn_80296EEC(1, 3, 1);
                drawStatePop(0);
                gfxPopClipZ();
            }
            break;
        case 0xFF:
            if (resource->textures != 0) texListRelease(resource->textures, 0);
            mapReleaseTaskRecordAndCollider(task);
            break;
        }
    }
}

s32 motscptColCopyMotionAndBaseTransform(UnkTask *task, mldActorWork *source)
{
    WORK(task)->frame = source->frame;
    WORK(task)->speed = source->speed;
    WORK(task)->motion = source->motion;
    WORK(task)->basePosition.x = source->position.x;
    WORK(task)->basePosition.y = source->position.y;
    WORK(task)->basePosition.z = source->position.z;
    WORK(task)->baseRotation.i.x = source->rotation.i.x;
    WORK(task)->baseRotation.i.y = source->rotation.i.y;
    WORK(task)->baseRotation.i.z = source->rotation.i.z;
    return 0;
}

s32 motscptCopyMotionState(UnkTask *task, mldActorWork *source)
{
    WORK(task)->frame = source->frame;
    WORK(task)->speed = source->speed;
    WORK(task)->motion = source->motion;
    return 0;
}

/* NON_MATCHING: motscptSyncCollisionTransform - pass 1: structured vectors change spills/frame; dead uninitialized arithmetic omitted; parent, motion-component and no-motion paths reviewed. */
void motscptSyncCollisionTransform(mldActorWork *work)
{
    mldVector position, scale;
    mldRotation rotation;
    mldVector savedPosition, savedRotation;
    mldVector relativePosition;
    mldAngles relativeRotation;
    mldVector origin = lbl_802B3078;
    mldParentBinding *parent = work->parent;
    mldActorWork *target;
    u16 components;
    savedPosition.z = work->position.z;
    savedPosition.y = work->position.y;
    savedPosition.x = work->position.x;
    savedRotation.z = work->rotation.f.z;
    savedRotation.y = work->rotation.f.y;
    savedRotation.x = work->rotation.f.x;
    if (parent->mode == 3) {
        target = scptTskGetControlledActor(taskGetWorkById((u16)parent->target));
        effGetNodeTransform(target, parent->transform, &relativePosition, &relativeRotation);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njUnitMatrix(0);
        njTranslateEx(&target->position);
        njRotateEx(&target->rotation.i, 0);
        njTranslateEx(&target->positionOffset);
        njRotateEx(&target->rotationOffset, 0);
        njTranslateEx(&relativePosition);
        njCalcPoint(0, &origin, &position);
        njUnitMatrix(0);
        njRotateZXY(0, target->rotation.i.x, target->rotation.i.y, target->rotation.i.z);
        njRotateEx(&target->rotationOffset, 0);
        njRotateEx(&relativeRotation, 0);
        effMatrixToAnglesYXZ(0, &rotation.i);
        njPopMatrixEx();
    } else {
        components = 0;
        if (work->motion != 0)
            components = motionSampleTransformAtFrame(work->motion, &position,
                                     &rotation.i, &scale, work->frame);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njUnitMatrix(0);
        /* [V] The reference multiplies these before testing the flag, but
         * they are dead unless bit 0 is set. Avoid reading uninitialized
         * locals on missing-translation/no-motion paths. */
        if (components & 1) {
            position.x *= work->scale.x;
            position.y *= work->scale.y;
            position.z *= work->scale.z;
        }
        njTranslateEx(&work->basePosition);
        njRotateEx(&work->baseRotation.i, 0);
        if (components & 1) njTranslateEx(&position);
        if (components & 2) njRotateEx(&rotation.i, 0);
        njCalcPoint(0, &origin, &position);
        effMatrixToAnglesYXZ(0, &rotation.i);
        njPopMatrixEx();
    }
    work->collision->position->z = position.z;
    work->collision->position->y = position.y;
    work->collision->position->x = position.x;
    work->collision->rotation->f.z = rotation.f.z;
    work->collision->rotation->f.y = rotation.f.y;
    work->collision->rotation->f.x = rotation.f.x;
    colliderUpdateWorldShapes(work->collision);
    work->position.z = savedPosition.z;
    work->position.y = savedPosition.y;
    work->position.x = savedPosition.x;
    work->rotation.f.z = savedRotation.z;
    work->rotation.f.y = savedRotation.y;
    work->rotation.f.x = savedRotation.x;
}

/* NON_MATCHING: motscptCol - pass 1: structured vector copies and explicit draw branches tried; saved-register allocation differs; all task states reviewed. */
void motscptCol(UnkTask *task)
{
    mldActorWork *work = WORK(task);
    mldActorWork *initialized;
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        scptTskInit(task);
        scptTskSetActorCallback(work, 13, motscptColCopyMotionAndBaseTransform);
        initialized = WORK(task);
        initialized->defaultMotionIndex = 0;
        initialized->state170 = 0;
        texLoadTexList(initialized->textures);
        initialized->speed = motscptInitialFrameAndSpeed;
        initialized->frame = motscptInitialFrameAndSpeed;
        if (work->collision != 0) {
            work->collision->positionOffset = &work->positionOffset;
            work->collision->rotationOffset = &work->rotationOffset;
        }
        work->basePosition = work->position;
        work->baseRotation.f = work->rotation.f;
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (scptTskUpdateActor(work) == 0) {
            if (fldEnvUpdateActorVisibility(work) == 1) {
                if (work->textures != 0) actorDrawTextureRange(work, 0, work->textures->count);
                else actorDrawTextureRange(work, 0, 0);
            }
            if (work->collision != 0) motscptSyncCollisionTransform(work);
        }
        break;
    case 2:
    case 0xFF:
        scptTskReleaseActor(work);
        if (work->textures != 0 && work->textures->items->data != 0)
            texListRelease(work->textures, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

/* NON_MATCHING: motscpt - Unreachable flag-store block omitted and register allocation differs; all task states and rendering scope reviewed. */
void motscpt(UnkTask *task)
{
    mldActorWork *work = WORK(task);
    mldActorWork *initialized;
    mldParameters *parameters;
    s32 flags, priority;
    gfxPushClipZ();
    parameters = work->resource->parameters;
    flags = parameters->count > 4 ? parameters->value[4].s : 0;
    if (flags & 4) {
        lbl_80346788 = lbl_80347560;
        lbl_8034678C = motscptFarClip;
        njClipZ(lbl_80347560, motscptFarClip);
    }
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        scptTskInit(task);
        scptTskSetActorCallback(work, 13, motscptCopyMotionState);
        initialized = WORK(task);
        initialized->defaultMotionIndex = 0;
        initialized->state170 = 0;
        texLoadTexList(initialized->textures);
        initialized->speed = motscptInitialFrameAndSpeed;
        initialized->frame = motscptInitialFrameAndSpeed;
        task->unk19[0] = 1;
        parameters = work->resource->parameters;
        priority = parameters->count > 3 ? parameters->value[3].s : 0;
        if (priority > 0) task->unk20 = (f32)-priority;
        /* fallthrough */
    case 1:
        if (scptTskUpdateActor(work) == 0) {
            /* [V] At 8010B188/18C the consecutive beq/bne have the same
             * target. The intervening flag store is unreachable for every
             * value, so it has no C side effect. */
            if (fldEnvUpdateActorVisibility(work) == 1) {
                if (work->textures != 0) actorDrawTextureRange(work, 0, work->textures->count);
                else actorDrawTextureRange(work, 0, 0);
            }
        }
        break;
    case 2:
    case 0xFF:
        scptTskReleaseActor(work);
        if (work->textures != 0 && work->textures->items->data != 0)
            texListRelease(work->textures, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

void doorwall(UnkTask *task)
{
    motscpt(task);
}

SDATA2 const f32 modifiZero = 0.0f;
SDATA2 const f32 modifiFrameStep = 1.0f;
SDATA2 const f64 modifiUnsignedFloatBias = 4503599627370496.0;
SDATA2 const f32 fldMoonTaskPriority = -20000.0f;
SDATA2 const f32 fldMoonHalfWrapX = 8400.0f;
SDATA2 const f32 fldMoonWrapX = 16800.0f;
SDATA2 const f32 fldMoonNegativeHalfWrapX = -8400.0f;
SDATA2 const f32 fldMoonHalfWrapZ = 7200.0f;
SDATA2 const f32 fldMoonWrapZ = 14400.0f;
SDATA2 const f32 fldMoonNegativeHalfWrapZ = -7200.0f;
SDATA2 const f32 fldMoonFadeDistanceScale = 1.04f;
SDATA2 const f32 fldMoonQuarterTurn = 16384.0f;
SDATA2 const f32 fldMoonHeightScale = 2000.0f;
SDATA2 const f32 fldMoonAlphaScale = 255.0f;
SDATA2 const f32 fldMoonNearClip = -1.1f;
SDATA2 const f32 fldMoonFarClipValues[2] = {-2200.0f, 0.0f};
SDATA2 const f32 motscptInitialFrameAndSpeed = 0.0f;
SDATA2 const f32 motscptFarClip = -25000.0f;
SDATA2 const f64 motscptSignedFloatBias = 4503601774854144.0;
