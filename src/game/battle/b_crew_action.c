#include "game/battle/b_crew_action.h"

/* [V] The private constants are generated from the typed priority list and
 * the short format literals used by the complete reference bodies. The final
 * five/four/four alignment bytes are not fabricated; native status stays unset. */
#pragma readonly_strings on
#pragma dont_inline on

static const struct bCrewActionCrewIdOrderTable {
    s8 crewIds[23];
} bCrewActionCrewIdOrder = { { 0, 4, 5, 6, 10, 11, 14, 16, 18, 17, 21,
    1, 2, 3, 7, 8, 9, 12, 13, 15, 19, 20, -1 } };

const char bActorExternalMotionModelNameFormat[] = "E67%03d%02d.MLD";

typedef struct bCrewActionContextView {
    u8 unk0[0x6C];
    u32 flags;
    u8 unk70[4];
    u32 primarySampleSize, secondarySampleSize;
    void *primarySampleBuffer, *secondarySampleBuffer;
    u8 primarySamplePath[0x20], secondarySamplePath[0x20];
    u8 unkC4[0x100];
    s32 activeTaskCount;
} bCrewActionContextView;

extern bCrewActionContextView lbl_8030A10C;
extern UnkTask *lbl_80309E24[];
extern s32 *lbl_80347398;
extern s32 sprintf(char *, const char *, ...);
extern void bGetResourceDirectoryForName(char *, char *);
extern void *mldLoadModelInstance(char *, char *, void *, s16, u8);
extern void sndStopHandle(s32);
extern s32 sndPlaySequence(s32, s8, s8);
extern void sndLoadBankWithSamples(void *, void *, u32);
extern void bAddUniqueNamedFileRequest(s32 *, char *, s32);
extern s32 bTryStartResourceRequestLoad(void);
extern void bActorSetPartyBusyMask(void), bActorClearPartyBusyMask(void);
extern void bSoundQueueCrewBanks(s8, s8);
extern s16 bGetMldFileRefCountTotal(s32);
extern void bFreeReleasedMldResources(void);
extern void bActorLoadStdFromCache(char *, char *);
extern void *bFindPreloadedFileByName(char *);
extern s32 bLoadMlkAllEntries(void *);
extern void memFree(void *);
extern UnkTask *bActorGetTaskByIdOrDefault(s8);
extern void bActorUnregisterTask(UnkTask *);
extern s32 bReleaseMldResource(mldResource *, s32);
extern s16 bCommandDispatchActionRanges(UnkTask *, s16, s16, void *, void *);
extern void bActorApplyActionToSide(s16, s16, UnkTask *, s8, s8);
extern void bActorHideAllStatusPanels(void), bSoundQueueDefaultBank(void), bSoundInstallPendingPrimaryBank(void);
extern void bActorFlushPendingActionCompletion(bCrewActionActorView *);
extern s32 shipCrewBuildActiveRoster(s8 *);
extern s32 fn_800154BC(UnkTask *);
extern s32 isOnOpposingSide(s8, UnkTask *);

/* NON_MATCHING: bActorLoadExternalMotionModel - Named short-format constant has different aggregate pool metadata after switch, range and selected-input forms; all 46 instructions and full relocation values agree. */
s32 bActorLoadExternalMotionModel(s16 actionKind, s16 actionSubtype, s16 modelId, void *motionResource)
{
    char name[32];
    char directory[32];

    switch (actionKind) {
    case 24: case 25: case 29: case 30:
        sprintf(name, bActorExternalMotionModelNameFormat, actionSubtype, actionKind);
        break;
    default:
        sprintf(name, bActorExternalMotionModelNameFormat, modelId, actionKind);
        break;
    }
    bGetResourceDirectoryForName(directory, name);
    mldLoadModelInstance(directory, name, motionResource, 0, 1);
    return 1;
}

/* NON_MATCHING: bActorBuildExternalMotionModelName - Format pool metadata remains split after switch, range and selected-input forms; all 33 instructions and full relocation values agree. */
void bActorBuildExternalMotionModelName(s16 actionKind, s16 actionSubtype, s16 modelId, char *filename)
{
    switch (actionKind) {
    case 24: case 25: case 29: case 30:
        sprintf(filename, bActorExternalMotionModelNameFormat, actionSubtype, actionKind);
        break;
    default:
        sprintf(filename, bActorExternalMotionModelNameFormat, modelId, actionKind);
        break;
    }
}

void bCrewActionInstallPendingSoundBanks(bCrewActionTaskWork *work)
{
    if (lbl_8030A10C.primarySampleBuffer != 0) {
        if (work->primarySequenceHandle != 0) {
            sndStopHandle(work->primarySequenceHandle);
        }
        sndLoadBankWithSamples(lbl_8030A10C.primarySamplePath, lbl_8030A10C.primarySampleBuffer,
            (lbl_8030A10C.primarySampleSize + 31) & ~31);
        work->primarySequenceHandle = sndPlaySequence(3, 3, 0);
        lbl_8030A10C.primarySampleBuffer = 0;
        lbl_8030A10C.primarySampleSize = 0;
    }
    if (lbl_8030A10C.secondarySampleBuffer != 0) {
        if (work->secondarySequenceHandle != 0) {
            sndStopHandle(work->secondarySequenceHandle);
        }
        if (work->crewIndex != 0) {
            sndLoadBankWithSamples(lbl_8030A10C.secondarySamplePath, lbl_8030A10C.secondarySampleBuffer,
                (lbl_8030A10C.secondarySampleSize + 31) & ~31);
        }
        work->secondarySequenceHandle = sndPlaySequence(3, 7, 0);
        lbl_8030A10C.secondarySampleBuffer = 0;
        lbl_8030A10C.secondarySampleSize = 0;
    }
}

/* NON_MATCHING: bCrewActionQueueFiles - Compiler groups the private format pool differently after if, switch and single-entry-loop forms; all 80 instructions and full relocation values agree. */
void bCrewActionQueueFiles(s32 *fileRequests, s8 *crewActionIndices, s8 loadMode)
{
    char name[16];

    *fileRequests = -1;
    switch (loadMode) {
    case 0:
        for (; *crewActionIndices >= 0;) {
            sprintf(name, "CR%03d.MLD", *crewActionIndices + 1);
            bAddUniqueNamedFileRequest(fileRequests, name, 0);
            sprintf(name, "CR%03d.STD", *crewActionIndices + 1);
            bAddUniqueNamedFileRequest(fileRequests, name, 0);
            sprintf(name, "CR%03d0.STD", *crewActionIndices + 1);
            bAddUniqueNamedFileRequest(fileRequests, name, 0);
            sprintf(name, "CR%03d.MLK", *crewActionIndices + 1);
            bAddUniqueNamedFileRequest(fileRequests, name, 0);
            break;
        }
        break;
    default:
        sprintf(name, "CREN%2d.MLK", loadMode + 29);
        bAddUniqueNamedFileRequest(fileRequests, name, 0);
    }
    bTryStartResourceRequestLoad();
}

/* NON_MATCHING: bCrewActionTask - Private format symbols remain separate after inlining, flag-lifetime and switch probes; all 633 instructions and all 25 switch targets agree. */
void bCrewActionTask(UnkTask *task)
{
    bCrewActionTaskWork *work = task->unk24;
    bCrewActionActorView *actor = ((bCrewActionActorWorkView *)work->owner->unk24)->actor;
    void *block;
    UnkTask *other;
    bCrewActionActorView *otherActor;
    s32 ready;
    u32 previous;
    s16 crewListIndex;
    char name[16];

    switch (task->unk19[0]) {
    case 0:
        work->primarySequenceHandle = sndPlaySequence(3, 3, 0);
        bActorSetPartyBusyMask();
        lbl_8030A10C.flags &= ~0x01000000;
        lbl_8030A10C.flags |= 0x20000;
        actor->actionFlags |= 0x80000;
        if (work->frame > work->requestView->unk14) {
            task->unk19[0] = 1;
        }
        break;
    case 1:
        bCrewActionBuildActiveIndexList(work->crewActionIndices);
        if (work->crewActionIndices[work->crewIndex] >= 0) {
            bCrewActionQueueFiles(lbl_80347398, work->crewActionIndices, 0);
            task->unk19[0] = 3;
        }
        break;
    case 3:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            bSoundQueueCrewBanks((s8)(work->crewActionIndices[0] + 1), -1);
            task->unk19[0] = 4;
        }
        break;
    case 4:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            ready = 0;
            if (work->crewIndex == 0) {
                if (bGetMldFileRefCountTotal(1) == 0) {
                    ready = 1;
                    bFreeReleasedMldResources();
                }
            } else {
                ready = 1;
            }
            if (ready) {
                sprintf(name, "CR%03d", work->crewActionIndices[work->crewIndex] + 1);
                bActorLoadStdFromCache("/BCHARA/", name);
                sprintf(name, "CR%03d.MLK", work->crewActionIndices[work->crewIndex] + 1);
                block = bFindPreloadedFileByName(name);
                if (block != 0) {
                    bLoadMlkAllEntries(block);
                    memFree(block);
                }
                task->unk19[0] = 5;
                if (work->primarySequenceHandle != 0) {
                    sndStopHandle(work->primarySequenceHandle);
                }
            }
        }
        break;
    case 5:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            bCrewActionInstallPendingSoundBanks(work);
            lbl_8030A10C.flags &= ~0x0E000000;
            if (work->crewIndex == 0 && work->crewActionIndices[work->crewIndex + 1] >= 0) {
                lbl_8030A10C.flags |= 0x08000000;
            } else if (work->crewIndex != 0) {
                lbl_8030A10C.flags |= 0x04000000;
            }
            other = bActorGetTaskByIdOrDefault(13);
            otherActor = ((bCrewActionActorWorkView *)other->unk24)->actor;
            otherActor->forcedActionKind = 24;
            otherActor->forcedActionSubtype = 60;
            otherActor->actionFlags |= 0x40000000;
            task->unk19[0] = 6;
        }
        break;
    case 6:
        if (bGetMldFileRefCountTotal(1) != 0) {
            lbl_8030A10C.flags |= 0x01000000;
            work->crewIndex++;
            if (work->crewActionIndices[work->crewIndex] >= 0) {
                bCrewActionQueueFiles(lbl_80347398, &work->crewActionIndices[work->crewIndex], 0);
            } else {
                bCrewActionQueueFiles(lbl_80347398, work->crewActionIndices, 1);
            }
            task->unk19[0] = 7;
        }
        break;
    case 7:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            if (work->crewActionIndices[work->crewIndex] < 0) {
                bSoundQueueCrewBanks(26, -1);
            } else if (work->crewActionIndices[work->crewIndex - 1] < 11 && work->crewActionIndices[work->crewIndex] >= 11) {
                bSoundQueueCrewBanks((s8)(work->crewActionIndices[work->crewIndex] + 1), 101);
            } else {
                bSoundQueueCrewBanks((s8)(work->crewActionIndices[work->crewIndex] + 1), -1);
            }
            task->unk19[0] = 8;
        }
        break;
    case 8:
        other = bActorGetTaskByIdOrDefault(13);
        otherActor = ((bCrewActionActorWorkView *)other->unk24)->actor;
        otherActor->actionFlags &= ~0x40000000;
        lbl_8030A10C.flags &= ~0x01000000;
        if (bGetMldFileRefCountTotal(1) == 0) {
            other = bActorGetTaskByIdOrDefault(13);
            otherActor = ((bCrewActionActorWorkView *)other->unk24)->actor;
            bActorUnregisterTask(other);
            bReleaseMldResource(((bCrewActionActorWorkView *)other->unk24)->resource, 1);
            if (otherActor->modelNodes != 0) memFree(otherActor->modelNodes);
            if (otherActor->modelNodesCopy != 0) memFree(otherActor->modelNodesCopy);
            if (otherActor->commandNodes != 0) memFree(otherActor->commandNodes);
            memFree(otherActor);
            other->unk18 |= 0x40;
            bFreeReleasedMldResources();
            if (work->crewActionIndices[work->crewIndex] >= 0) {
                task->unk19[0] = 4;
            } else {
                task->unk19[0] = 10;
                if (work->secondarySequenceHandle != 0) sndStopHandle(work->secondarySequenceHandle);
            }
        }
        break;
    case 10:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            block = bFindPreloadedFileByName("CREN30.MLK");
            if (block != 0) {
                bLoadMlkAllEntries(block);
                memFree(block);
            }
            if (work->owner != 0) {
                bCommandDispatchActionRanges(work->owner, 30, 30,
                    ((bCrewActionActorWorkView *)work->owner->unk24)->resource->stdEntries,
                    actor->commandNodes);
                for (crewListIndex = 0; crewListIndex < 22; crewListIndex++) {
                    if (work->crewActionIndices[crewListIndex] < 0) break;
                    if (work->crewActionIndices[crewListIndex] < 11) work->crewGroupMask |= 1;
                    if (work->crewActionIndices[crewListIndex] >= 11) work->crewGroupMask |= 2;
                }
                if (work->crewGroupMask & 1) task->unk19[0] = 15;
                else task->unk19[0] = 19;
            } else {
                task->unk19[0] = 24;
            }
        }
        break;
    case 15:
        if (bGetMldFileRefCountTotal(1) != 0) {
            if (work->crewGroupMask & 2) {
                if (lbl_8030A10C.primarySampleBuffer != 0) {
                    if (work->primarySequenceHandle != 0) sndStopHandle(work->primarySequenceHandle);
                    sndLoadBankWithSamples(lbl_8030A10C.primarySamplePath, lbl_8030A10C.primarySampleBuffer,
                        (lbl_8030A10C.primarySampleSize + 31) & ~31);
                    work->primarySequenceHandle = sndPlaySequence(3, 3, 1);
                    lbl_8030A10C.primarySampleBuffer = 0;
                    lbl_8030A10C.primarySampleSize = 0;
                }
            } else {
                if (lbl_8030A10C.primarySampleBuffer != 0) {
                    if (work->primarySequenceHandle != 0) sndStopHandle(work->primarySequenceHandle);
                    sndLoadBankWithSamples(lbl_8030A10C.primarySamplePath, lbl_8030A10C.primarySampleBuffer,
                        (lbl_8030A10C.primarySampleSize + 31) & ~31);
                    work->primarySequenceHandle = sndPlaySequence(3, 3, 0);
                    lbl_8030A10C.primarySampleBuffer = 0;
                    lbl_8030A10C.primarySampleSize = 0;
                }
            }
            lbl_8030A10C.flags |= 0x01000000;
            bCrewActionQueueFiles(lbl_80347398, work->crewActionIndices, 2);
            task->unk19[0] = 17;
        }
        break;
    case 17:
        previous = lbl_8030A10C.flags;
        lbl_8030A10C.flags = previous & ~0x01000000;
        if (!(previous & 0x80000000) && bGetMldFileRefCountTotal(1) == 0) {
            lbl_8030A10C.flags &= ~0x0E000000;
            bCrewActionResetSideAlphaOffsets(work->owner, 1);
            bFreeReleasedMldResources();
            block = bFindPreloadedFileByName("CREN31.MLK");
            if (block != 0) {
                bLoadMlkAllEntries(block);
                memFree(block);
            }
            bCommandDispatchActionRanges(work->owner, 30, 31,
                ((bCrewActionActorWorkView *)work->owner->unk24)->resource->stdEntries,
                actor->commandNodes);
            bActorApplyActionToSide(24, 60, work->owner, 0, 0);
            if (work->crewGroupMask & 2) task->unk19[0] = 19;
            else task->unk19[0] = 18;
        }
        break;
    case 18:
        if (bGetMldFileRefCountTotal(1) != 0) {
            lbl_8030A10C.flags |= 0x01000000;
            task->unk19[0] = 23;
        }
        break;
    case 19:
        if (bGetMldFileRefCountTotal(1) != 0) {
            if (!(work->crewGroupMask & 1) && lbl_8030A10C.primarySampleBuffer != 0) {
                if (work->primarySequenceHandle != 0) sndStopHandle(work->primarySequenceHandle);
                sndLoadBankWithSamples(lbl_8030A10C.primarySamplePath, lbl_8030A10C.primarySampleBuffer,
                    (lbl_8030A10C.primarySampleSize + 31) & ~31);
                work->primarySequenceHandle = sndPlaySequence(3, 3, 2);
                lbl_8030A10C.primarySampleBuffer = 0;
                lbl_8030A10C.primarySampleSize = 0;
            }
            lbl_8030A10C.flags |= 0x01000000;
            bCrewActionQueueFiles(lbl_80347398, work->crewActionIndices, 3);
            task->unk19[0] = 21;
        }
        break;
    case 21:
        previous = lbl_8030A10C.flags;
        lbl_8030A10C.flags = previous & ~0x01000000;
        if (!(previous & 0x80000000) && bGetMldFileRefCountTotal(1) == 0) {
            bActorHideAllStatusPanels();
            lbl_8030A10C.flags &= ~0x0E000000;
            bFreeReleasedMldResources();
            bCrewActionResetSideAlphaOffsets(work->owner, 0);
            block = bFindPreloadedFileByName("CREN32.MLK");
            if (block != 0) {
                bLoadMlkAllEntries(block);
                memFree(block);
            }
            bCommandDispatchActionRanges(work->owner, 30, 32,
                ((bCrewActionActorWorkView *)work->owner->unk24)->resource->stdEntries,
                actor->commandNodes);
            bActorApplyActionToSide(24, 60, work->owner, 1, 0);
            task->unk19[0] = 22;
        }
        break;
    case 22:
        if (bGetMldFileRefCountTotal(1) != 0) {
            lbl_8030A10C.flags |= 0x01000000;
            task->unk19[0] = 23;
        }
        break;
    case 23:
        if (bGetMldFileRefCountTotal(1) == 0) {
            bFreeReleasedMldResources();
            task->unk19[0] = 24;
            bSoundQueueDefaultBank();
            task->unk19[0] = 11;
        }
        break;
    case 11:
        if (!(lbl_8030A10C.flags & 0x80000000)) {
            if (work->primarySequenceHandle != 0) sndStopHandle(work->primarySequenceHandle);
            if (work->secondarySequenceHandle != 0) sndStopHandle(work->secondarySequenceHandle);
            bSoundInstallPendingPrimaryBank();
            task->unk19[0] = 24;
        }
        break;
    case 24:
        bActorClearPartyBusyMask();
        lbl_8030A10C.flags &= ~0x20000;
        bActorFlushPendingActionCompletion(actor);
        task->unk18 |= 0x40;
        lbl_8030A10C.activeTaskCount--;
        return;
    }
    work->frame++;
}

/* NON_MATCHING: bCrewActionBuildActiveIndexList - Seven read-only priority loads are scheduled earlier after initializer, aggregate-copy, memcpy and declaration-order forms; complete state rejoins before the first store/call. */
void bCrewActionBuildActiveIndexList(s8 *crewActionIndices)
{
    struct bCrewActionCrewIdOrderTable order;
    /* [I] A 32-byte query buffer accounts for the observed stack spacing;
     * [V] the query writes only 22 entries and every scan retains that bound. */
    s8 roster[32];
    s32 actionIndex = 0;
    s8 activeCount = 0;
    s8 *rosterEntry;
    s8 *crewId;
    s8 rosterIndex;

    order = bCrewActionCrewIdOrder;
    shipCrewBuildActiveRoster(roster);
    crewId = order.crewIds;
    while (*crewId >= 0) {
        for (rosterIndex = 0, rosterEntry = roster; rosterIndex < 22; rosterEntry++, rosterIndex++) {
            if (*rosterEntry < 0) break;
            if (*rosterEntry == *crewId) crewActionIndices[activeCount++] = actionIndex;
        }
        crewId++;
        actionIndex++;
    }
    crewActionIndices[activeCount] = -1;
}

void bCrewActionResetSideAlphaOffsets(UnkTask *owner, s8 opposingSide)
{
    UnkTask **actorTaskSlot;
    s32 sideSelection = opposingSide;
    s8 actorIndex;
    bCrewActionActorView *actor;

    for (actorIndex = 0; actorIndex < 12; actorIndex++) {
        actorTaskSlot = &lbl_80309E24[actorIndex];
        if (*actorTaskSlot != 0 && fn_800154BC(*actorTaskSlot) == 0) {
            actor = ((bCrewActionActorWorkView *)(*actorTaskSlot)->unk24)->actor;
            switch (sideSelection) {
            case 0:
                if (isOnOpposingSide(actor->slotId, owner) == 0) actor->alphaOffset = 0.0f;
                break;
            case 1:
                if (isOnOpposingSide(actor->slotId, owner) != 0) actor->alphaOffset = 0.0f;
                break;
            }
        }
    }
}

#pragma dont_inline reset
