#include "game/battle/b_actor.h"
#include "game/battle/b_actor_model_id.h"
#include "game/battle/b_presentation.h"
#include "game/battle/b_actor_hit_reaction.h"
#include "game/system/game_state.h"

#pragma readonly_strings on




extern s32 sprintf(char *, const char *, ...);
extern char *strcpy(char *, const char *);
extern s32 strcmp(const char *, const char *);
extern void *dvdPathExistsConcat(const char *, char *);
extern UnkTask *lbl_80347394;
extern s16 bActorGetMotionIdForAction(UnkTask *, s16, s16);
extern u8 battleGetActionTargetMode(s32);
extern s8 bActorCollectSharedMotionTargetStatus(UnkTask *, u32 *);
extern void bActorAccumulateTargetStatusFlags(UnkTask *, u32 *);
extern bActorRootView lbl_8030A10C;
extern bActionSlotState lbl_80309730[];
extern UnkTask *lbl_80309E24[14];
extern s32 lbl_8034733C, lbl_80347330, lbl_80347328;
extern s8 lbl_80347334;
extern s16 bCommandDispatchActionRanges(UnkTask *, s16, s16, bActorCommandEntry *, bActorCommandNode *);
extern s32 bStdCountActionCommandEntries(bActorCommandEntry *, s16, s16, s16, s16);
extern void bEffectBeginActionSnapshot(UnkTask *);
extern s32 bActorUpdateActionEffectAndTestStatusReaction(UnkTask *);
extern s8 bActorGetSharedMotionReactionMode(u32, bActorState *);
extern void bActorCreateDelayedActionEffects(UnkTask *);
extern void bActorCreateDelayedSharedMotionReaction(UnkTask *, s16, s16, s8);
extern void vecCopy(bActorVector *, bActorVector *);

extern void bCameraGetPosition(bActorVector *);
extern void vecAnglesFromPoints(bActorVector *, bActorVector *, bActorVector *);
extern void calcPointOffsetByAngles(bActorVector *, bActorVector *, bActorVector *, f32);
extern s32 bIsPresentationWorkIdle(void);
extern void *bActorStartMotionBlend(bActorWork *, s16, s16, s16, f32, f32);
extern void motionUnwrapRotationBlend(UnkTask *);
typedef struct bActorFormationPosition {
    f32 x, z; u8 unk8[8];
} bActorFormationPosition;
typedef struct bActorFormationView {
    u8 unk0[0x1C]; bActorFormationPosition positions[12];
} bActorFormationView;
typedef struct bActorPreviewControlView {
    u8 unk0[0x48]; u32 flags;
} bActorPreviewControlView;
extern bActorFormationView lbl_803097F0;
extern bActorPreviewControlView padButtonRepeatStates;
extern s8 fn_80017A14(bActorState *);
extern s32 actorCalcYawToPointXZ(bActorWork *, f32, f32);
extern s32 calcYawBetweenPointsXZ(f32, f32, f32, f32);
extern void vecSetPolarXZ(bActorVector *, s32, f32);
extern void (*bGetActorTaskCallback(s16))(UnkTask *);
extern UnkTask *lbl_803475A8;
extern UnkTask *taskCreateAfterCurrent(UnkTask *, void (*)(UnkTask *));
extern s32 atoi(const char *);
extern bActorCommandEntry *lbl_80347398;
extern bActorCommandNode *bStdPrepareActionResourceRequests(UnkTask *, bActorCommandEntry *, s16, s16);
extern void bTryStartResourceRequestLoad(bActorCommandNode *);
extern s32 bActorPollMotionBlendComplete(UnkTask *);
typedef struct bActorStatusSlotView {
    u8 unk0[0xE]; s8 unkE; u8 unkF[0x11];
} bActorStatusSlotView;
extern bActorStatusSlotView lbl_80309174[];
extern void bActorApplyActionTargetFeedback(UnkTask *);
extern void bActorRequestItemModelsStop(UnkTask *);
extern s8 bActorFindSlotByPartyIndex(s32);
extern char *strcat(char *, const char *);
extern void *memcpy(void *, const void *, u32);
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
extern bActorModelResource *mldLoadModelInstance(char *, char *, bActorModelTemplate *, s16, u8);
extern s32 bMldResourceHasSingleReference(bActorModelResource *);
extern void *bFindPreloadedFileByName(char *);
extern void *fioOpen(char *);
extern s32 akFioReadToBuffer(void *, void *, u32);
extern void fioClose(void *);
extern void bStdSetEntryLoadContext(bActorLoadContext *, bActionStdTable *);
extern void bStdDispatchSetupEntry(bActionStdTable *);
extern void bStdLoadPreloadedEntries(char *, bActorCommandEntry **);
extern void bStdLoadEntriesFromDirectory(char *, char *, bActorCommandEntry **);
extern void fn_80299040(void *);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njTranslate(s32, f32, f32, f32);
extern void njRotateXYZ(s32, s32, s32, s32);
extern void njScale(s32, f32, f32, f32);
extern s32 mldGetRecordMotion(void *, bEffectMotionHeader **, s16, s16);
extern void drawObjectMotion(void *, bEffectMotionHeader *, u8, f32);
extern void drawStaticObject(void *, u8);
extern void getGroundHeight(f32 *, f32, f32);
extern void njPopMatrixEx(void);
extern void nodeCloneTree(void *, void **);
extern s32 bActorShouldRestartAction(bActorState *, s16, s16, s16);
extern void bTryCleanupReleasedMldResources(void);
extern f32 bActorGetModelHeight(s8, bActorVector *);
extern s8 bActorGridGetIdAtPosition(bActorVector *, s8);
extern s32 bActorMatchesActionCondition(bActorCommandCondition *, bActorState *);

#pragma dont_inline on
/* NON_MATCHING: mlkBuildFileName - Output/index register allocation and three non-executing string-pool relocations differ after pointer-local and typed-pool probes; all filename cases and normalization were reviewed. */
void mlkBuildFileName(UnkTask *task, s16 kind, s16 index, char *out)
{
    s8 prefix = 'D';
    bActorState *actor;
    bActorWork *work = task->unk24;

    if (bActorModelFileNameToPartyIndex(work->resource->fileName) < 0) prefix = 'F';
    actor = ((bActorWork *)task->unk24)->actor;
    switch (kind) {
    case 0x18:
        sprintf(out, "D%02d%03d00.MLK", kind, index);
        break;
    case 0x1A: case 0x1B: case 0x1C:
        strcpy(out, "PCWIN.MLK");
        break;
    default: {
        s16 normalized;
        if (index < 0) index = 0;
        normalized = bActorResolveBaseModelId(actor->modelId);
        sprintf(out, "%c%02d%03d%02X.MLK", prefix, kind, index, (u32)(s32)normalized);
        break;
    }
    }
}

#pragma dont_inline reset

void *bActionFindMlkFile(UnkTask *task, s16 kind, s16 index)
{
    char name[0x18];
    mlkBuildFileName(task, kind, index, name);
    return dvdPathExistsConcat("/BEFF/", name);
}

static inline s32 same_motion(UnkTask *task, bActorState *actor)
{
    s16 kind, subtype;
    s16 motion;

    if (actor->actionFlags & 0x8000) {
        kind = actor->originalActionKind;
        subtype = actor->originalActionSubtype;
    } else {
        kind = actor->actionKind;
        subtype = actor->actionSubtype;
    }
    switch (actor->effectActionKind) {
    case 0x1D: {
        u32 found = bActionClassifySharedMotion(0x1D, actor->effectActionSubtype);
        if (found != 0) return 1;
        break;
    }
    }
    switch (kind) {
    default:
        return 0;
    case 0x18:
        motion = bActorGetMotionIdForAction(task, 0x15, -1);
        if (motion == bActorGetMotionIdForAction(task, kind, subtype)) return 1;
        return 0;
    }
}

static inline s32 allowed_category(UnkTask *task)
{
    bActorWork *work = task->unk24;
    switch (work->actor->unk10) {
    case 0x10: case 0x17: case 0x1D: return 0;
    }
    return 1;
}

static inline s32 active_motion(UnkTask *task)
{
    bActorWork *base = task->unk24;
    if (!same_motion(task, base->actor)) return 0;
    if (lbl_80347394 != 0) {
        bActionOverrideView *work = lbl_80347394->unk24;
        if (work->unk3C & 0x40000) return 1;
    } else {
        bActorWork *work = task->unk24;
        switch (battleGetActionTargetMode(work->actor->slotId)) {
        case 2: case 4: case 6: return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: bActionCanUseSharedEffectEntries - The second inlined motion comparison retains different registers after the permuter and three local probes; the explicit first predicate, flag queries and both motion paths were reviewed. */
s32 bActionCanUseSharedEffectEntries(UnkTask *task)
{
    u32 flags = 0;
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s32 flag;

    {
        s16 kind, subtype, motion, current;
        s32 same;
        if (actor->actionFlags & 0x8000) {
            kind = actor->originalActionKind;
            subtype = actor->originalActionSubtype;
        } else {
            kind = actor->actionKind;
            subtype = actor->actionSubtype;
        }
        switch (actor->effectActionKind) {
        case 0x1D: {
            u32 found = bActionClassifySharedMotion(0x1D, actor->effectActionSubtype);
            if (found != 0) { same = 1; goto selected_motion; }
            break;
        }
        }
        switch (kind) {
        default: same = 0; break;
        case 0x18:
            motion = bActorGetMotionIdForAction(task, 0x15, -1);
            current = bActorGetMotionIdForAction(task, kind, subtype);
            if (motion == current) same = 1;
            else same = 0;
            break;
        }
selected_motion:
        if (same == 0) return 1;
    }
    if (!allowed_category(task)) return 1;
    flag = bActorTestStatusFlags(actor->slotId, 0x200);
    if (flag != 0) return 0;
    if (active_motion(task)) {
        if (bActorCollectSharedMotionTargetStatus(task, &flags) == 1) return 0;
    } else {
        bActorAccumulateTargetStatusFlags(task, &flags);
        if (flags & 0x20000000) return 0;
    }
    return 1;
}

static inline void current_key(UnkTask *task, s16 *kind, s16 *subtype)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    if (actor->actionFlags & 0x8000) {
        *kind = actor->originalActionKind;
        *subtype = actor->originalActionSubtype;
    } else {
        *kind = actor->actionKind;
        *subtype = actor->actionSubtype;
    }
}

static inline s32 valid_motion(UnkTask *task)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    switch (actor->unk10) {
    case 0x10: case 0x17: case 0x1D: return 0;
    }
    return same_motion(task, actor);
}

/* NON_MATCHING: bActorDispatchActionEffects - Inlined predicate register allocation differs after bounded permutation and three body probes; signed motion keys, call order and all flag/error paths were reviewed. */
void bActorDispatchActionEffects(UnkTask *task)
{
    u32 flags = 0;
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s16 kind, subtype;

    if (actor->actionKind == 2 && (actor->flags & 0x08000000)) {
        actor->flags &= ~0x08000000;
        return;
    }
    switch (actor->actionKind) {
    case 2: case 7: return;
    case 0x1E:
        switch (actor->actionSubtype) {
        case 0x23: case 0x24: case 0x25: return;
        }
        break;
    }
    if (bActorUsesStatusReactionOverride(task)) {
        bCommandDispatchActionRanges(task, 0x1E, 0x2A, lbl_8030A10C.unk10, lbl_8030A10C.unk184);
    } else {
        work = task->unk24;
        bCommandDispatchActionRanges(task, actor->actionKind, actor->actionSubtype, work->resource->commands, actor->commandNodes);
        bEffectBeginActionSnapshot(task);
    }
    if (actor->actionFlags & 0x100000) return;
    switch (actor->actionKind) {
    case 6: case 0xC: case 0xD: return;
    }
    bCommandDispatchActionRanges(task, actor->actionKind, actor->actionSubtype, lbl_8030A10C.unk10, lbl_8030A10C.unk184);
    if (active_motion(task)) {
        bActorUpdateActionEffectAndTestStatusReaction(task);
        bActorDispatchSharedMotionEffects(task);
        actor->flags |= 0x20000;
        return;
    }
    actor->flags &= ~0x20000;
    current_key(task, &kind, &subtype);
    flags = 0;
    if (bActorUpdateActionEffectAndTestStatusReaction(task)) bActorAccumulateTargetStatusFlags(task, &flags);
    if (bActorGetSharedMotionReactionMode(flags, actor)) {
        s32 valid;
        if (!allowed_category(task)) valid = 0;
        else {
            bActorWork *motionWork = task->unk24;
            valid = same_motion(task, motionWork->actor);
        }
        if (valid) return;
    }
    if ((s16)bStdCountActionCommandEntries(lbl_8030A10C.unk10, kind, subtype, -1, -1) != 0) {
        bActorCreateDelayedActionEffects(task);
        actor->actionFlags |= 0x80000;
    }
}

/* NON_MATCHING: bActorDispatchSharedMotionEffects - Status normalization and predicate branch scheduling differ after byte/word result and conditional-expression probes; a failed true-branch query never enters the fallback. */
void bActorDispatchSharedMotionEffects(UnkTask *task)
{
    u32 flags = 0;
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s8 status = bActorCollectSharedMotionTargetStatus(task, &flags);
    s16 kind, subtype;

    if (!allowed_category(task)) flags &= ~0x20000000;
    if (status == 2) status = 1;
    if (bActorGetSharedMotionReactionMode(flags, actor) && valid_motion(task)) {
        current_key(task, &kind, &subtype);
        if ((s16)bStdCountActionCommandEntries(lbl_8030A10C.unk10, kind, subtype, -1, -1) != 0) {
            bActorCreateDelayedSharedMotionReaction(task, kind, subtype, status);
            actor->actionFlags &= ~0x8000;
        }
    } else {
        current_key(task, &kind, &subtype);
        if ((s16)bStdCountActionCommandEntries(lbl_8030A10C.unk10, kind, subtype, -1, -1) != 0) {
            bActorCreateDelayedActionEffects(task);
            actor->actionFlags |= 0x80000;
        }
    }
}

void bActorFlushPendingActionCompletion(bActorState *actor)
{
    if (actor->actionFlags & 0x10) {
        if (actor->actionTask != 0) {
            actorPushStateHistory(actor, (s8)actor->actionCode);
            lbl_80309730[actor->slotId].actionRecorded = 1;
        }
        actor->actionFlags &= ~0x10;
        actor->actionComplete = 1;
    }
    actor->actionFlags &= ~0x40000;
}

void bActorGetTaskPosition(UnkTask *task, bActorVector *out)
{
    bActorWork *work = task->unk24;
    vecCopy(&work->position, out);
}

void bActorGetModelNodeWorldPosition(UnkTask *task, bActorVector *out)
{
    bActorWork *work = task->unk24;
    rotatePointByEulerXYZ(&work->actor->modelNodes[work->nodeCount - 1].position, out, &work->angles);
    out->x = out->x + work->position.x;
    out->y = out->y + work->position.y;
    out->z = out->z + work->position.z;
}

static inline UnkTask *find_task(s8 id)
{
    s8 i;
    for (i = 0; i < 14; i++) {
        UnkTask *task = lbl_80309E24[i];
        if (task != 0) {
            bActorWork *work = task->unk24;
            if (work->actor->slotId == id) return lbl_80309E24[i];
        }
    }
    return 0;
}

static inline UnkTask *find_or_root(s8 id)
{
    UnkTask *task = find_task(id);
    if (task != 0) return task;
    return find_task(0);
}

void bActorCalcRadialWorldPosition(bActorVector *out, s8 id, f32 angle, f32 distance)
{
    f32 zero = 0.0f;
    UnkTask *task = find_or_root(id);
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    f32 radius;
    bActorVector offset;

    if (distance != zero) radius = distance;
    else {
        radius = 30.0f;
        if (actor->actionFlags & 0x200000) radius *= 2.0f;
    }
    vecCalcRotatedOffset(&offset, 0, zero, angle, radius);
    work = task->unk24;
    rotatePointByEulerXYZ(&offset, out, &work->angles);
    work = task->unk24;
    out->x = out->x + work->position.x;
    out->y = actor->groundHeight;
    work = task->unk24;
    out->z = out->z + work->position.z;
}

#pragma dont_inline on
/* NON_MATCHING: bActionGetActiveActorPair - Explicit indexed/cursor lookup forms preserve the public call boundary but schedule the search differently; signed ids, both output aliases and saved selection were reviewed. */
s32 bActionGetActiveActorPair(s16 *primary, s16 *secondary)
{
    if (lbl_80347394 != 0) {
        bActionOverrideView *override = lbl_80347394->unk24;
        bActorWork *work = override->unk50->unk24;
        bActorState *actor = work->actor;
        *primary = actor->slotId;
        *secondary = actor->targetId;
    } else {
        s16 saved;
        UnkTask *task;
        bActorWork *work;
        if (lbl_8034733C <= 0) {
            *primary = 0;
            *secondary = 0;
            return -1;
        }
        *primary = lbl_80347334;
        *secondary = lbl_80309730[*primary].targetId;
        if (*secondary < 0 || *secondary >= 12) *secondary = *primary;
        saved = *secondary;
        {
            s8 i;
            task = 0;
            for (i = 0; i < 14; i++) {
                UnkTask *candidate = lbl_80309E24[i];
                if (candidate != 0) {
                    bActorWork *candidateWork = candidate->unk24;
                    if (candidateWork->actor->slotId == (s8)saved) {
                        task = lbl_80309E24[i];
                        break;
                    }
                }
            }
            if (task == 0) {
                for (i = 0; i < 14; i++) {
                    UnkTask *candidate = lbl_80309E24[i];
                    if (candidate != 0) {
                        bActorWork *candidateWork = candidate->unk24;
                        if (candidateWork->actor->slotId == 0) {
                            task = lbl_80309E24[i];
                            break;
                        }
                    }
                }
            }
        }
        work = task->unk24;
        if (work->actor->motionFlags & 4) {
            *secondary = *primary;
            *primary = saved;
            return 1;
        }
    }
    return 0;
}

#pragma dont_inline reset

void bActionGetRequestedActorPair(s16 *primary, s16 *secondary)
{
    if (lbl_80347394 != 0) {
        bActionOverrideView *override = lbl_80347394->unk24;
        bActorWork *work = override->unk50->unk24;
        bActorState *actor = work->actor;
        *primary = actor->slotId;
        *secondary = actor->targetId;
    } else {
        *primary = lbl_80347330;
        *secondary = lbl_80347328;
        if (*secondary < 0 || *secondary >= 12) *secondary = *primary;
    }
}

/* NON_MATCHING: bActorCollectOpponentsInGridArea - Grid, duplicate-search and lookup registers differ after byte/word loop and dimension-local probes; empty searches, excluded ids, signed sizes and terminator stores were reviewed. */
s8 bActorCollectOpponentsInGridArea(UnkTask *task, s16 *out, s8 width, s8 depth,
    bActorVector *center, s8 mode)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s8 count = 1;
    s8 excluded;
    bActorVector point;
    f32 startX;
    s8 z, x;

    if (center == 0) {
        if (mode == 0) {
            UnkTask *other;
            excluded = actor->targetId;
            out[0] = excluded;
            work = task->unk24;
            other = find_or_root(work->actor->targetId);
            if (other != 0) {
                work = other->unk24;
                vecCopy(&work->position, &point);
            }
        } else {
            vecCopy(&work->position, &point);
            excluded = actor->slotId;
            count = 0;
        }
    } else {
        excluded = actor->slotId;
        vecCopy(center, &point);
        count = 0;
    }
    point.x -= 15.0f * (width / 2);
    point.z -= 15.0f * (depth / 2);
    startX = point.x;
    for (z = 0; z < depth; z++) {
        for (x = 0; x < width; x++) {
            s8 found = bActorGridGetIdAtPosition(&point, 0);
            if (found >= 0 && found != excluded && found < 12 &&
                isOnOpposingSide(found, task) != 0) {
                s32 unique = 1;
                s8 i;
                for (i = 0; i < count; i++) {
                    if (found == out[i]) {
                        unique = 0;
                        break;
                    }
                }
                if (unique != 0) out[count++] = found;
            }
            point.x += 15.0f;
        }
        point.x = startX;
        point.z += 15.0f;
    }
    out[count] = -1;
    return count;
}

/* NON_MATCHING: isOnOpposingSide - Filename-category and boolean temporaries allocate differently after branch, width and XOR probes; both classification calls and flag-controlled inversions were reviewed. */
s32 isOnOpposingSide(s8 id, UnkTask *task)
{
    s32 different = 0;
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    if (actor->slotId == id) return 0;
    if (actor->actionTask == 0) {
        UnkTask *other = find_or_root(id);
        s8 first = bActorModelFileNameToPartyIndex(work->resource->fileName);
        s8 second;
        work = other->unk24;
        second = bActorModelFileNameToPartyIndex(work->resource->fileName);
        if ((first < 0 && second < 0) || (first >= 0 && second >= 0)) different = 0;
        else different = 1;
        {
            bActionOverrideView *override = lbl_80347394->unk24;
            if (override->unk3C & 0x4000) {
                if (different == 1) return 0;
                return 1;
            }
        }
        return different;
    }
    if (actor->slotId < 4 && id >= 4) different = 1;
    if (actor->slotId >= 4 && id < 4) different = 1;
    if (lbl_80347394 == 0) {
        s32 flag = bActorTestStatusFlags(actor->slotId, 0x400000);
        if (flag != 0) {
            if (different == 1) different = 0;
            else different = 1;
        }
    }
    return different;
}

/* NON_MATCHING: fn_8001DB44 - Mode dispatch and buddy-lookup registers differ after switch, if and word-selector probes; the unchecked root lookup and both predicates were reviewed. */
s32 fn_8001DB44(UnkTask *task, s8 mode)
{
    bActorWork *work = task->unk24;
    UnkTask *other = find_or_root(work->actor->targetId);
    bActorState *actor = ((bActorWork *)other->unk24)->actor;
    switch (mode) {
    case 0:
        switch (actor->actionKind) {
        case 0xB: case 0x20: return 1;
        }
        break;
    case 1:
        if (actor->motionFlags & 0x400000) return 1;
        break;
    }
    return 0;
}

s32 bActorIsTargetId(s8 id, UnkTask *task)
{
    bActorWork *work = task->unk24;
    return id == work->actor->targetId;
}

void bActorRecordCompletedAction(bActorState *actor)
{
    if (actor->actionTask != 0) {
        actorPushStateHistory(actor, (s8)actor->actionCode);
        lbl_80309730[actor->slotId].actionRecorded = 1;
    }
}

#pragma dont_inline on
void actorPushStateHistory(bActorState *actor, s8 state)
{
    s8 value;
    s8 i;

    /* [V] The reference leaves this value unassigned for kinds 0xB/0x20
     * with a signed state greater than three. Preserve that source path. */
    switch (actor->actionKind) {
    case 0xB: case 0x20:
        if (state <= 3) value = 0x12;
        break;
    default:
        value = state;
        break;
    }
    for (i = 0; i < 10; i++) {
        if (actor->actionHistory[i] < 0) {
            actor->actionHistory[i] = value;
            break;
        }
    }
    if (i == 10) {
        for (i = 0; i < 9; i++) actor->actionHistory[i] = actor->actionHistory[i + 1];
        actor->actionHistory[i] = value;
    }
}
#pragma dont_inline reset

s16 bActorFindActionStartDelay(UnkTask *task, bActorCommandEntry *entries)
{
    bActorCommandEntry *entry;
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    if (entries != 0) {
        entry = entries;
        for (;;) {
            s16 kind = entry->commandId;
            s16 subtype = entry->category;
            if (kind < 0) break;
            if ((((u32)(s32)subtype << 16) | (u32)(s32)kind) == 0x30032) {
                bActorCommandCondition *condition = entry->condition;
                if (bActorMatchesActionCondition(condition, actor) != 0) return condition->unk10;
            }
            entry++;
        }
    }
    return 0;
}

/* NON_MATCHING: bActorSetConditionalActionDelay - Actor/condition register lifetimes differ after packed-key, cursor and declaration-order probes; invalid modes still stop at the first accepted condition. */
void bActorSetConditionalActionDelay(UnkTask *task, s8 mode, bActorCommandEntry *entries)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    if (entries != 0) {
        bActorCommandEntry *entry = entries;
        for (;;) {
            s16 kind = entry->commandId;
            s16 subtype = entry->category;
            if (kind < 0) break;
            if ((((u32)(s32)subtype << 16) | (u32)(s32)kind) == 0x30007) {
                bActorCommandCondition *condition = entry->condition;
                if (bActorMatchesActionCondition(condition, actor) != 0) {
                    switch (mode) {
                    case 0: actor->actionDelay = condition->unk10; break;
                    case 1: actor->actionDelay = condition->unk12; break;
                    }
                    return;
                }
            }
            entry++;
        }
    }
}

s32 bActorGetTargetWorldPosition(UnkTask *task, bActorVector *out)
{
    bActorWork *work = task->unk24;
    UnkTask *other = find_or_root(work->actor->targetId);
    if (other == 0) return 0;
    work = other->unk24;
    vecCopy(&work->position, out);
    return 1;
}

UnkTask *bActorGetTargetTask(UnkTask *task)
{
    bActorWork *work = task->unk24;
    return find_or_root(work->actor->targetId);
}

void fn_8001E138(bActorVector *out, bActorVector *src,
    bActorAngles *rotation)
{
    bActorVector base, point;
    if (rotation != 0) transformPointByMatrix(src, &point, rotation);
    else vecCopy(src, &point);
    bCameraGetPosition(&base);
    vecAnglesFromPoints(out, &point, &base);
}

void bActorCalcTargetLineOffsetPosition(bActorVector *settings, bActorVector *out,
    UnkTask *task, bActorVector *target)
{
    bActorVector targetCopy, outCopy, point, delta;
    bActorWork *work = task->unk24;
    vecCopy(&work->position, &point);
    point.y += settings->y;
    vecCopy(target, &targetCopy);
    vecAnglesFromPoints(&delta, target, &point);
    calcPointOffsetByAngles(out, &point, &delta, settings->x);
    vecCopy(out, &outCopy);
}

void bActorCalcSceneLineNodeOffsetPosition(bActorVector *settings, bActorVector *out, UnkTask *task)
{
    bActorVector point, base, delta;
    bActorWork *work = task->unk24;
    rotatePointByEulerXYZ(&work->actor->modelNodes[work->nodeCount - 1].position, &point, &work->angles);
    point.x += work->position.x;
    point.y += work->position.y;
    point.z += work->position.z;
    point.y += settings->y;
    bCameraGetPosition(&base);
    vecAnglesFromPoints(&delta, &base, &point);
    calcPointOffsetByAngles(out, &point, &delta, settings->x);
}

void bActorLocalToNodeWorldPointXZ(bActorVector *src, bActorVector *out, UnkTask *task)
{
    bActorVector point;
    UnkTask *owner = task;
    bActorWork *work;
    bActorWork *initial = owner->unk24;
    rotatePointByEulerXYZ(src, out, &initial->angles);
    work = owner->unk24;
    rotatePointByEulerXYZ(&work->actor->modelNodes[work->nodeCount - 1].position, &point, &work->angles);
    point.x += work->position.x;
    point.y += work->position.y;
    point.z += work->position.z;
    out->x += point.x;
    out->y += initial->position.y;
    out->z += point.z;
}

void bActorLocalToNodeWorldPoint(bActorVector *src, bActorVector *out, UnkTask *task)
{
    bActorVector point;
    bActorWork *work = task->unk24;
    rotatePointByEulerXYZ(src, out, &work->angles);
    work = task->unk24;
    rotatePointByEulerXYZ(&work->actor->modelNodes[work->nodeCount - 1].position, &point, &work->angles);
    point.x += work->position.x;
    point.y += work->position.y;
    point.z += work->position.z;
    out->x += point.x;
    out->y += point.y;
    out->z += point.z;
}

void taskLocalToWorldPoint(bActorVector *src, bActorVector *out, UnkTask *task)
{
    bActorWork *work = task->unk24;
    rotatePointByEulerXYZ(src, out, &work->angles);
    out->x += work->position.x;
    out->y += work->position.y;
    out->z += work->position.z;
}

void taskRotatePointAroundPivot(bActorVector *src, bActorVector *out, UnkTask *task)
{
    bActorVector point;
    bActorWork *work = task->unk24;
    vecCopy(src, &point);
    point.x -= work->position.x;
    point.y -= work->position.y;
    point.z -= work->position.z;
    work = task->unk24;
    rotatePointByEulerXYZ(&point, out, &work->angles);
    out->x += work->position.x;
    out->y += work->position.y;
    out->z += work->position.z;
}

void bActorGetAnglesById(bActorAngles *out, s8 id)
{
    UnkTask *task = find_or_root(id);
    bActorWork *work;
    if (task == 0) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
    }
    work = task->unk24;
    copyAngles(&work->angles, out);
}

void bActorGetGridPositionById(bActorVector *out, s8 id)
{
    UnkTask *task = find_or_root(id);
    if (task == 0) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else {
        bActorWork *work = task->unk24;
        vecCopy(&work->actor->gridPosition, out);
    }
}

void bActorGetWorldPositionById(bActorVector *out, s8 id)
{
    UnkTask *task = find_or_root(id);
    if (task == 0) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else {
        bActorWork *work = task->unk24;
        vecCopy(&work->position, out);
    }
}

static inline void place_actor(UnkTask *task)
{
    s8 slot = 0;
    bActorWork *activeWork;
    bActorState *active;
        activeWork = task->unk24;
        active = activeWork->actor;
        if (active->actionTask == 0) {
            for (slot = 0; slot < 14; slot++) {
                if (lbl_80309E24[slot] == task) break;
                if (lbl_80309E24[slot] == 0) break;
            }
            if (active->slotId != slot && active->slotId < 12) active->slotId = slot;
        }
        activeWork->position.x = 15.0f * (s8)(slot % 3) * 3.0f;
        activeWork->position.z = 15.0f * (s8)(slot / 3) * 3.0f;
        activeWork->position.x -= 60.0f;
        activeWork->position.z -= 60.0f;
}

/* NON_MATCHING: bActorPollActionCompletion - Two movement-result tests narrow to u8 under the shared stepVecTowardGoalXZ declaration, while the original tests the whole word; timer rollover, early states, movement tests and descriptor-bit results were reviewed. */
s32 bActorPollActionCompletion(UnkTask *task)
{
    extern const f32 bActionHalfMovementStep; /* [V] Original pool bytes encode 0.5f. */
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    bActorVector step;
    switch (actor->actionKind) {
    case 0x15: case 0x16: {
        s32 elapsed;
        if (actor->sharedMotionTimer == 0) {
            actor->sharedMotionTimer = 100;
            elapsed = 0;
        } else {
            actor->sharedMotionTimer--;
            if (actor->sharedMotionTimer == 0) elapsed = 1;
            else elapsed = 0;
        }
        if ((s8)elapsed != 0 && (actor->flags & 0x800000) && !(actor->flags & 0x20000))
            bCommandDispatchActionRanges(task, 0x1E, 0x2B, lbl_8030A10C.unk10, lbl_8030A10C.unk184);
        return elapsed;
    }
    case 0x10: case 0x17:
        if (bIsPresentationWorkIdle() != 0 && actor->unk70 != 0) return 1;
        return 0;
    case 0x13:
        step.x = bActionHalfMovementStep * actor->movementStep.x;
        step.y = bActionHalfMovementStep * actor->movementStep.y;
        step.z = bActionHalfMovementStep * actor->movementStep.z;
        break;
    default:
        step.x = actor->movementStep.x;
        step.y = actor->movementStep.y;
        step.z = actor->movementStep.z;
        break;
    }
    if (actor->flags & 0x10000) return 1;
    if (actor->unk70 != 0) {
        u32 flags = actor->descriptors[actor->descriptorIndex].flags;
        if (flags & 0x08000000) return ((flags >> 25) & 1) + 1;
        if ((flags & 0x01000000) || (actor->motionFlags & 0x20000000)) {
            if (stepVecTowardGoalXZ(&work->position, &step, actor->goalPosition.x, actor->goalPosition.z))
                return ((actor->descriptors[actor->descriptorIndex].flags >> 25) & 1) + 1;
            return 0;
        }
        return 1;
    }
    if (actor->descriptors[actor->descriptorIndex].flags & 0x01000000) {
        if (stepVecTowardGoalXZ(&work->position, &step, actor->goalPosition.x, actor->goalPosition.z))
            return ((actor->descriptors[actor->descriptorIndex].flags >> 25) & 1) + 1;
        return 0;
    }
    return 0;
}

s32 fn_8001EB6C(bActorState *actor)
{
    switch (actor->actionKind) {
    case 4: case 5: case 8: case 0xF: case 0x18: return 1;
    }
    return 0;
}

/* NON_MATCHING: bActorStartDescriptorMotion - Float registers and literal-pool relocations remain after a bounded permuter run and three local trials; signed whole-word result testing now matches, and override selection, rate division and final index repair were reviewed. */
s32 bActorStartDescriptorMotion(UnkTask *task, s16 index)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s16 motion;
    f32 speed;
    if (actor->unk64 == index) return 0;
    if ((actor->actionKind == 2 || actor->actionKind == 7) && actor->idleDescriptorOverride != 0)
        motion = actor->descriptors[actor->idleDescriptorOverride].motionId;
    else motion = actor->descriptors[index].motionId;
    speed = actor->descriptors[index].transitionDuration;
    if (speed < 1.0f && (actor->motionFlags & 0x40000)) speed = 5.0f;
    speed = 1.0f / speed;
    if ((s32)bActorStartMotionBlend(work, motion, actor->descriptors[index].actionKind,
        actor->descriptors[index].actionSubtype, 0.0f, speed) != 0) {
        actor->actionFlags |= 0x80000000;
        motionUnwrapRotationBlend(task);
    }
    actor->unk64 = -1;
    return 1;
}

static inline s32 descriptor_index(bActionDescriptor *descriptors, s16 kind, s16 subtype)
{
    s32 i;
    bActionDescriptor *cursor;
    for (i = 0, cursor = descriptors; cursor->category != 3; i++, cursor++) {
        if (kind == descriptors[i].actionKind) {
            if (subtype < 0) return i;
            if (subtype == descriptors[i].actionSubtype) return i;
        }
    }
    return -1;
}

/* NON_MATCHING: bActorResolveMotionTransition - Descriptor cursor/index and return-branch lowering differ after loop, motion-width and selected-index probes; missing records, motion rejection and both success results were reviewed. */
s32 bActorResolveMotionTransition(UnkTask *task, s16 kind, s16 *out, s16 subtype)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s16 index, motion;
    if (kind == 0x16) kind = 0x15;
    index = descriptor_index(actor->descriptors, kind, subtype);
    if (index < 0) return 0;
    if (bActorUsesStatusReactionOverride(task)) return 0;
    motion = bActorGetMotionIdForAction(task, kind, subtype);
    if (actor->unk5C != 0 && actor->unk64 == motion) return 0;
    if ((kind == 2 || kind == 7) && actor->idleDescriptorOverride != 0) index = actor->idleDescriptorOverride;
    if (actor->descriptors[index].transitionDuration != 0.0f || (actor->motionFlags & 0x40000)) {
        *out = index;
        return 2;
    }
    return 1;
}

/* NON_MATCHING: bActorGetActionTargetPosition - State temporaries and shared branches differ after byte/word state and zero-store probes; mode eight, controller positions and both target searches were reviewed. */
s32 bActorGetActionTargetPosition(UnkTask *task, bActorVector *out)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    if (actor->actionTask == 0) return bActorGetPreviewTargetPosition(task, out);
    if (lbl_8034733C == 8) {
        bActorVector result, delta, point, resultCopy, sourceCopy;
        UnkTask *other = find_or_root(actor->targetId);
        bActorWork *otherWork = other->unk24;
        bActorVector *source = &work->position;
        vecCopy(&otherWork->position, &point);
        point.y += 0.0f;
        vecCopy(source, &sourceCopy);
        vecAnglesFromPoints(&delta, source, &point);
        calcPointOffsetByAngles(&result, &point, &delta, 8.0f);
        vecCopy(&result, &resultCopy);
        vecCopy(&result, out);
        return 1;
    }
    switch (actor->actionKind) {
    default:
        return 0;
    case 6: case 0x13:
        out->x = lbl_803097F0.positions[actor->slotId].x;
        out->z = lbl_803097F0.positions[actor->slotId].z;
        out->y = 0.0f;
        return 1;
    case 2:
        if (actor->descriptors[actor->descriptorIndex].flags & 0x10000) {
            out->x = out->y = out->z = 0.0f;
            return 1;
        }
        switch (actor->actionCode) {
        case 2: case 3: {
            UnkTask *other = find_or_root(lbl_80309730[actor->slotId].unkD);
            bActorWork *otherWork = other->unk24;
            vecCopy(&otherWork->position, out);
            return 1;
        }
        }
        return 0;
    case 0x10: case 0x15: case 0x16: case 0x17: case 0x18: case 0x1D: {
        s32 state = battleGetActionTargetMode(work->actor->slotId);
        s32 useBuddy;
        switch (state) {
        case 1: case 3: useBuddy = 1; break;
        default:
            if (state >= 0x20 && state < 0x40) useBuddy = 1;
            else if (state >= 0x60 && state < 0xC8) useBuddy = 1;
            else useBuddy = 0;
            break;
        }
        if (useBuddy == 0) return 0;
    }
    case 4: case 5: case 8: {
        UnkTask *other;
        bActorWork *otherWork;
        work = task->unk24;
        other = find_or_root(work->actor->targetId);
        otherWork = other->unk24;
        vecCopy(&otherWork->position, out);
        return 1;
    }
    case 9: case 0xA: case 0xB: case 0xD: case 0x20: {
        UnkTask *other = find_or_root(work->actor->reactionSourceId);
        bActorWork *otherWork = other->unk24;
        vecCopy(&otherWork->position, out);
        return 1;
    }
    }
}

/* NON_MATCHING: bActorGetPreviewTargetPosition - Position/angle temporaries and shared branches differ after declaration-order and zero-initialization probes; planar equality, default offsets and every target source were reviewed. */
s32 bActorGetPreviewTargetPosition(UnkTask *task, bActorVector *out)
{
    bActorVector point;
    bActorAngles angles;
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    switch (actor->actionKind) {
    default:
        return 0;
    case 6: case 0x13:
        if (actor->homePosition.x == work->position.x && actor->homePosition.z == work->position.z) {
            if (padButtonRepeatStates.flags & 0x40)
                vecCalcRotatedOffset(&point, 0, 0.1f, 90.0f, 30.0f);
            else vecCalcRotatedOffset(&point, 0, 0.1f, 45.0f, 40.0f);
            point.y += 10.0f;
            angles.x = 0;
            angles.y = 0;
            angles.z = 0;
            rotatePointByEulerXYZ(&point, out, &angles);
            out->x += work->position.x;
            out->y += work->position.y;
            out->z += work->position.z;
        } else {
            out->x = actor->homePosition.x;
            out->y = work->position.y;
            out->z = actor->homePosition.z;
        }
        break;
    case 2:
        if (padButtonRepeatStates.flags & 0x40) {
            UnkTask *other = find_or_root(actor->targetId);
            bActorWork *otherWork = other->unk24;
            vecCopy(&otherWork->position, out);
        } else return 0;
        break;
    case 4: case 5: case 8: case 0x10: case 0x15: case 0x16: case 0x17: case 0x18: case 0x1D: {
        UnkTask *other = find_or_root(work->actor->targetId);
        bActorWork *otherWork = other->unk24;
        vecCopy(&otherWork->position, out);
        break;
    }
    case 9: case 0xA: case 0xB: case 0xD: case 0x20: {
        UnkTask *other = find_or_root(work->actor->reactionSourceId);
        bActorWork *otherWork = other->unk24;
        vecCopy(&otherWork->position, out);
        break;
    }
    }
    return 1;
}

void taskFaceTarget(s8 id, s8 target)
{
    UnkTask *task = find_or_root(id);
    bActorWork *work = task->unk24;
    if (fn_80017A14(work->actor) == 0) {
        UnkTask *other = find_or_root(target);
        bActorWork *otherWork = other->unk24;
        s32 angle;
        work = task->unk24;
        angle = actorCalcYawToPointXZ(work, otherWork->position.x, otherWork->position.z);
        work = task->unk24;
        work->angles.y = angle;
    }
}

s32 bActorCopyMovementAndTurnState(UnkTask *source, UnkTask *destination)
{
    bActorState *destActor;
    bActorState *sourceActor;
    bActorWork *destWork = destination->unk24;
    bActorWork *sourceWork = source->unk24;
    destActor = destWork->actor;
    sourceActor = sourceWork->actor;
    vecCopy(&sourceActor->goalPosition, &destActor->goalPosition);
    vecCopy(&sourceActor->movementStep, &destActor->movementStep);
    vecCopy(&sourceActor->turnInterpolation, &destActor->turnInterpolation);
    if (sourceActor->motionFlags & 0x200) {
        sourceWork = source->unk24;
        destWork->angles.y = sourceWork->angles.y;
    }
    if (!(sourceActor->motionFlags & 0x400)) return 0;
    return 1;
}

s32 beginTurnTowardTarget(UnkTask *task)
{
    extern const f32 bActorTurnNegativeOne; /* [V] Original pool bytes encode -1.0f. */
    bActorVector target;
    bActorState *actor;
    bActorWork *work = task->unk24;
    s32 angle, originalAngle;
    s16 kind;
    f32 difference;
    actor = work->actor;
    if (!bActorGetActionTargetPosition(task, &target)) return 0;
    vecCopy(&target, &actor->goalPosition);
    if ((actor->descriptors[actor->descriptorIndex].flags & 0x10000000) ||
        (actor->actionFlags & 0x800000) || fn_80017A14(actor)) return 0;
    if (target.x == work->position.x && target.z == work->position.z) return 0;
    kind = actor->descriptors[actor->descriptorIndex].actionKind;
    angle = actorCalcYawToPointXZ(work, target.x, target.z);
    originalAngle = angle;
    switch (kind) {
    case 0x13:
        angle = calcYawBetweenPointsXZ(target.x, target.z, work->position.x, work->position.z);
        break;
    }
    if ((actor->descriptors[actor->descriptorIndex].flags & 0x01000000) || (actor->motionFlags & 0x20000000)) {
        switch (actor->actionKind) {
        case 0x13: vecSetPolarXZ(&actor->movementStep, originalAngle, actor->returnSpeed); break;
        default: vecSetPolarXZ(&actor->movementStep, originalAngle, actor->moveSpeed); break;
        }
    }
    if (actor->descriptors[actor->descriptorIndex].flags & 0x10000) angle = actorCalcYawToPointXZ(work, 0.0f, 0.0f);
    switch (kind) {
    case 0xB: case 0xC: case 0xD: case 0x20:
        if (actor->motionFlags & 0x40000000) {
            actor->motionFlags |= 0x200;
            return 0;
        }
        break;
    }
    difference = angleToDegrees((s32)((u32)angle - (u32)work->angles.y));
    if (difference < 0.0f) difference = bActorTurnNegativeOne * difference;
    if (difference < actor->turnRate) {
        work->angles.y = angle;
        actor->motionFlags |= 0x200;
        return 0;
    }
    switch (kind) {
    case 9: case 0xA: case 0xB: case 0xC: case 0xD: case 0x20:
        actor->turnInterpolation.x = angleToDegrees(work->angles.y);
        actor->turnInterpolation.y = angleToDegrees(angle);
        actor->turnInterpolation.z = 0.0f;
        work->angles.y = angle;
        actor->motionFlags |= 0x200;
        return 0;
    }
    actor->turnInterpolation.x = angleToDegrees(work->angles.y);
    actor->turnInterpolation.y = angleToDegrees(angle);
    angleUnwrapPairForShortestPath(&actor->turnInterpolation.x, &actor->turnInterpolation.y);
    if (actor->turnInterpolation.y - actor->turnInterpolation.x < 0.0f)
        actor->turnInterpolation.z = bActorTurnNegativeOne * actor->turnRate;
    else actor->turnInterpolation.z = actor->turnRate;
    return 1;
}

void bActorFaceOriginIfRequested(UnkTask *task)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    if (actor->descriptors[actor->descriptorIndex].flags & 0x10000)
        work->angles.y = actorCalcYawToPointXZ(work, 0.0f, 0.0f);
}

/* NON_MATCHING: bActorFindDescriptorIndex - Array/cursor address formation and return lowering differ after helper, direct-loop, dual-traversal and shared-exit probes; signed keys, subtype wildcard and sentinel were reviewed. */
s32 bActorFindDescriptorIndex(bActorWork *work, s16 kind, s16 subtype)
{
    return descriptor_index(work->actor->descriptors, kind, subtype);
}

static inline s32 first_descriptor(bActionDescriptor *descriptors)
{
    s32 i = 0;
    for (;;) {
        if (descriptors[i].category == 3) break;
        if (descriptors[i].category == 0) return i;
        i++;
    }
    return -1;
}

/* NON_MATCHING: bActorCreateFromStdDescriptors - Initializer/search temporaries differ after inline-scan, kind-width and branch probes; allocation sizes, template copy, slot selection and one-argument decimal conversion were reviewed. */
void bActorCreateFromStdDescriptors(bActorCreationRecord *creation)
{
    bActionDescriptor *descriptors = creation->descriptors;
    bActorModelDefinition *definition = creation->definition;
    s16 index = first_descriptor(descriptors);
    s16 kind;
    UnkTask *task;
    bActorWork *work;
    bActorState *actor;
    while (index < 0) {}
    kind = descriptors[index].handlerKind;
    task = taskCreateAfterCurrent(lbl_803475A8, bGetActorTaskCallback(kind));
    memAllocFilled(&task->unk24, 0x58, 0);
    work = task->unk24;
    *(bActorModelTemplate *)work = *definition->modelTemplate;
    memAllocFilled((void **)&work->actor, 0x29C, 0);
    actor = work->actor;
    actor->descriptors = descriptors;
    actor->turnRate = descriptors[index].turnRate;
    actor->moveSpeed = descriptors[index].transitionDuration;
    if (descriptors[index].flags & 0x400000) actor->actionFlags |= 0x200000;
    switch (kind) {
    case 0x11:
        lbl_80309E24[13] = task;
        actor->slotId = 13;
        actor->modelId = 0;
        break;
    default: {
        s8 i;
        for (i = 0; i < 12; i++) {
            if (lbl_80309E24[i] == 0) {
                lbl_80309E24[i] = task;
                break;
            }
        }
        actor->actionTask = lbl_8030A10C.unk8;
        if (actor->actionTask != 0) {
            bActorActionOwnerView *owner = actor->actionTask->unk24;
            actor->slotId = owner->slotId;
            actor->modelId = owner->modelId;
        } else {
            char number[4];
            s32 id;
            work = task->unk24;
            number[0] = work->resource->fileName[2];
            number[1] = work->resource->fileName[3];
            number[2] = work->resource->fileName[4];
            number[3] = 10;
            /* [V] The symbol named atoi consumes one string argument and
             * selects decimal conversion itself in 8025F1F4-8025F2B4. */
            id = atoi(number);
            work = task->unk24;
            switch ((s8)work->resource->fileName[1]) {
            case 'g': case 'G': id += 0x80; break;
            }
            actor->modelId = id;
        }
        break;
    }
    }
}

s32 bActionFindInitialDescriptorIndex(bActionDescriptor *descriptors)
{
    s32 i = 0;
    for (;;) {
        if (descriptors[i].category == 3) break;
        if (descriptors[i].category == 0) return i;
        i++;
    }
    return -1;
}

/* NON_MATCHING: bActorSelectActionDescriptor - Descriptor and subtype temporaries differ after array, cached-base and cursor probes; every callback mapping, query side effect and missing-record route were reviewed. */
s16 bActorSelectActionDescriptor(bActorWork *work, s16 kind, s16 subtype, s8 mode)
{
    s32 i = 0;
    bActorState *actor = work->actor;
    if (kind == 0x16) kind = 0x15;
    for (; actor->descriptors[i].category != 3; i++) {
        if (kind == actor->descriptors[i].actionKind) {
            switch (kind) {
            case 0x18: case 0x1D: case 0x1E:
                if (subtype != actor->descriptors[i].actionSubtype) break;
                if (mode == 0) actor->actionCallback = bGetActorTaskCallback(actor->descriptors[(s16)i].handlerKind);
                return i;
            case 0xE:
                if (mode == 0) actor->actionCallback = bGetActorTaskCallback(0xD);
                else actor->actionFlags |= 2;
                return i;
            case 9:
                if (mode == 0) actor->actionCallback = bGetActorTaskCallback(0xB);
                return i;
            case 0xA:
                if (mode == 0) actor->actionCallback = bGetActorTaskCallback(0xC);
                return i;
            default:
                if (mode == 0) actor->actionCallback = bGetActorTaskCallback(actor->descriptors[(s16)i].handlerKind);
                return i;
            }
        }
    }
    if (kind == 0xE && mode == 0) {
        actor->actionCallback = bGetActorTaskCallback(0xD);
        return 0;
    }
    if (kind == 0x25 && mode == 0) {
        actor->actionCallback = bGetActorTaskCallback(0xE);
        return 0;
    }
    return -1;
}

s32 bActorRequestTargetedAction(UnkTask *task, s16 kind, s8 target)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s16 index;
    if (actor->actionFlags & 0x100) {
        if (kind != 0xF) return 0;
        actor->actionFlags &= ~0x100;
    }
    index = bActorSelectActionDescriptor(work, kind, 0, 0);
    if (index >= 0) {
        if (actor->actionKind != kind || (actor->descriptors[index].flags & 0x04000000)) {
            UnkTask *other;
            bActorWork *otherWork;
            bActorState *otherActor;
            actor->previousActionKind = actor->actionKind;
            actor->actionKind = kind;
            actor->actionSubtype = -1;
            actor->actionPhase = 0;
            actor->previousDescriptorIndex = actor->descriptorIndex;
            actor->descriptorIndex = index;
            actor->actionComplete = 0;
            actor->effectActionKind = kind;
            actor->effectActionSubtype = -1;
            actor->reactionSourceId = target;
            other = find_or_root(target);
            otherWork = other->unk24;
            otherActor = otherWork->actor;
            actor->reactionSourceKind = otherActor->actionKind;
            actor->reactionSourceSubtype = otherActor->actionSubtype;
            if (lbl_8034733C == 7 && !(actor->motionFlags & 0x8000)) {
                bActorCommandNode *node = bStdPrepareActionResourceRequests(task, lbl_80347398, kind, -1);
                if ((s32)node != 0) bTryStartResourceRequestLoad(node);
            }
            bActorUpdateHitReactionFlags(task);
            return 1;
        }
    }
    return 0;
}

#pragma dont_inline on
s32 actorCanSwitchToKind(UnkTask *task, s16 kind)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    if (bActorPollMotionBlendComplete(task) == 0) return 0;
    if (kind == 0xE && (lbl_8030A10C.unk6C & 0x20000)) return 0;
    if ((actor->actionComplete == 0 && !(actor->actionFlags & 1)) || (actor->motionFlags & 0x80000)) return 0;
    if (actor->actionFlags & 0x100) {
        if (kind != 0xF) return 0;
        if (lbl_8030A10C.unk6C & 0x100) return 0;
        actor->actionFlags &= ~0x100;
    }
    if (lbl_8030A10C.unk68 != 0) {
        switch (kind) {
        case 2: case 7: break;
        default: return 0;
        }
    }
    if (lbl_80347394 == 0) {
        switch (actor->actionKind) {
        case 0x1A: case 0x1B: case 0x1C: return 0;
        }
    }
    return 1;
}
#pragma dont_inline reset

s32 bActorUsesActiveActionEffects(s16 id)
{
    s16 primary, secondary;
    if (lbl_8034733C == 7) {
        UnkTask *task = find_or_root((s8)id);
        bActorWork *work = task->unk24;
        if (!(work->actor->motionFlags & 0x8000)) return 1;
    }
    bActionGetActiveActorPair(&primary, &secondary);
    if (primary == id) return 1;
    return 0;
}

s32 bActionUsesSharedMotion(s16 kind, s16 subtype, UnkTask *task)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s16 motion;
    switch (actor->effectActionKind) {
    case 0x1D: {
        u32 found = bActionClassifySharedMotion(0x1D, actor->effectActionSubtype);
        if (found != 0) return 1;
        break;
    }
    }
    switch (kind) {
    default: return 0;
    case 0x18:
        motion = bActorGetMotionIdForAction(task, 0x15, -1);
        {
            s16 target = bActorGetMotionIdForAction(task, kind, subtype);
            if (motion != target) return 0;
            return 1;
        }
    }
}

/* NON_MATCHING: bActorUsesSharedActionMotion - Motion comparison temporaries differ after helper, result-normalization and explicit category probes; excluded categories and both current-key sources were reviewed. */
s32 bActorUsesSharedActionMotion(UnkTask *task)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s32 allowed;
    switch (actor->unk10) {
    case 0x10: case 0x17: case 0x1D: allowed = 0; break;
    default: allowed = 1; break;
    }
    if (allowed == 0) return 0;
    return same_motion(task, actor);
}

#pragma dont_inline on
/* NON_MATCHING: bActorSubstituteSharedMotionAction - Predicate temporaries and dead branches differ after helper and explicit byte/word predicate probes; output alias order, backup state and all subtype routes were reviewed. */
void bActorSubstituteSharedMotionAction(s16 *kind, s16 *subtype, UnkTask *task)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    if (!(actor->actionFlags & 0x8000)) {
        switch (*kind) {
        case 0x18: {
            s16 requestedKind = *kind, requestedSubtype = *subtype;
            s16 motion;
            s32 matches = 0;
            switch (actor->effectActionKind) {
            case 0x1D: {
                u32 found = bActionClassifySharedMotion(0x1D, actor->effectActionSubtype);
                if (found != 0) matches = 1;
                break;
            }
            }
            if (matches == 0) {
                switch (requestedKind) {
                case 0x18:
                    motion = bActorGetMotionIdForAction(task, 0x15, -1);
                    if (motion == bActorGetMotionIdForAction(task, requestedKind, requestedSubtype)) matches = 1;
                    else matches = 0;
                    break;
                default: matches = 0; break;
                }
            }
            if (matches != 0) {
                actor->actionFlags |= 0x8000;
                actor->originalActionKind = *kind;
                actor->originalActionSubtype = *subtype;
                if (actor->actionFlags & 0x200000) *kind = 0x16;
                else *kind = 0x15;
                *subtype = -1;
            }
            break;
        }
        case 0x19:
            actor->actionFlags |= 0x8000;
            actor->originalActionKind = 0x18;
            {
                s16 selected;
                work = task->unk24;
                if (work->actor->actionTask != 0) selected = bActionLookupMotionSubtype(*subtype);
                else if (lbl_80347394 != 0) {
                    bActionOverrideView *override = lbl_80347394->unk24;
                    selected = override->unk6E;
                } else selected = 0;
                actor->originalActionSubtype = selected;
            }
            *kind = 0x10;
            if (lbl_80309174[actor->slotId].unkE != 0) *kind = 0x17;
            *subtype = -1;
            break;
        case 0x1D: {
            u32 found = bActionClassifySharedMotion(0x1D, *subtype);
            if (found != 0) {
                actor->actionFlags |= 0x8000;
                actor->originalActionKind = 0x18;
                {
                s16 selected;
                work = task->unk24;
                if (work->actor->actionTask != 0) selected = bActionLookupMotionSubtype(*subtype);
                else if (lbl_80347394 != 0) {
                    bActionOverrideView *override = lbl_80347394->unk24;
                    selected = override->unk6E;
                } else selected = 0;
                actor->originalActionSubtype = selected;
            }
            }
            break;
        }
        }
    }
}

#pragma dont_inline reset

void bActorRestoreOriginalAction(bActorState *actor)
{
    if (actor->actionFlags & 0x8000) {
        actor->actionFlags &= ~0x8000;
        actor->actionKind = actor->originalActionKind;
        actor->actionSubtype = actor->originalActionSubtype;
    }
}

void bActorGetOriginalActionKey(UnkTask *task, s16 *kind, s16 *subtype)
{
    current_key(task, kind, subtype);
}

void bActorApplyActionWithTemporaryKey(UnkTask *task, s16 kind, s16 subtype, s32 notify)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    if (notify != 0) {
        s8 buddy = actor->targetId;
        UnkTask *other;
        bActorWork *otherWork;
        if (actor->actionFlags & 0x80) buddy = actor->alternateTargetId;
        other = find_or_root(buddy);
        otherWork = other->unk24;
        otherWork->actor->actionFlags |= 0x2000;
    }
    if (actor->actionFlags & 0x8000) {
        work = task->unk24;
        bActorRestoreOriginalAction(work->actor);
        bActorApplyActionTargetFeedback(task);
    } else {
        s16 savedKind = actor->actionKind;
        s16 savedSubtype = actor->actionSubtype;
        actor->actionKind = kind;
        actor->actionSubtype = subtype;
        work = task->unk24;
        bActorRestoreOriginalAction(work->actor);
        bActorApplyActionTargetFeedback(task);
        actor->actionKind = savedKind;
        actor->actionSubtype = savedSubtype;
    }
}

#pragma dont_inline on
void bActorUnregisterTask(UnkTask *task)
{
    s8 i;
    bActorRequestItemModelsStop(task);
    for (i = 0; i < 14; i++) {
        if (lbl_80309E24[i] == task) {
            s8 j;
            lbl_80309E24[i] = 0;
            for (j = i; j < 11; j++) lbl_80309E24[j] = lbl_80309E24[j + 1];
            if (i < 12) lbl_80309E24[j] = 0;
        }
    }
}
#pragma dont_inline reset

/* NON_MATCHING: bActorModelFileNameToPartyIndex - Twelve non-executing string-pool relocations differ after literal, typed-pool and nested-condition probes; case-sensitive call order and all seven results were reviewed. */
s8 bActorModelFileNameToPartyIndex(char *name)
{
    if (strcmp(name, "MA000.MLD") == 0 || strcmp(name, "ma000.mld") == 0) return 0;
    if (strcmp(name, "MA001.MLD") == 0 || strcmp(name, "ma001.mld") == 0) return 1;
    if (strcmp(name, "MA002.MLD") == 0 || strcmp(name, "ma002.mld") == 0) return 2;
    if (strcmp(name, "MA003.MLD") == 0 || strcmp(name, "ma003.mld") == 0) return 3;
    if (strcmp(name, "MA004.MLD") == 0 || strcmp(name, "ma004.mld") == 0) return 4;
    if (strcmp(name, "MA005.MLD") == 0 || strcmp(name, "ma005.mld") == 0) return 5;
    return -1;
}
s32 bActionGetPartyMlkIndex(void)
{
    switch (bActionGetPartyModelMask(0)) {
    default: return 0;
    case 0x11: return 1;
    case 0xB: return 2;
    case 0x13: return 3;
    case 0x23: return 4;
    case 9: return 5;
    case 1: return 6;
    case 0x21: return 7;
    case 2: return 8;
    }
}

u32 bActionGetPartyModelMask(s32 mode)
{
    u32 flags = 0;
    if (mode != 0) {
        s8 i;
        for (i = 0; i < 4; i++) {
            switch (gameState.party[i]) {
            case 0: flags |= 1; break;
            case 1: flags |= 2; break;
            case 2: flags |= 4; break;
            case 3: flags |= 8; break;
            case 4: flags |= 0x10; break;
            case 5: flags |= 0x20; break;
            }
        }
        return flags;
    }
    if (bActorFindSlotByPartyIndex(0) >= 0) flags |= 1;
    if (bActorFindSlotByPartyIndex(1) >= 0) flags |= 2;
    if (bActorFindSlotByPartyIndex(3) >= 0) flags |= 8;
    if (bActorFindSlotByPartyIndex(4) >= 0) flags |= 0x10;
    if (bActorFindSlotByPartyIndex(5) >= 0) flags |= 0x20;
    return flags;
}

s32 bActorRequestHitReaction(s8 id, s8 target, s16 kind)
{
    UnkTask *task = find_or_root(id);
    bActorWork *work = task->unk24;
    work->actor->actionFlags &= ~1;
    switch (kind) {
    case 8: case 0x18: case 0x1D:
        if (bActorRequestTargetedAction(find_or_root(id), 0x20, target) == 0)
            return bActorRequestTargetedAction(find_or_root(id), 0xB, target);
        return 1;
    default:
        return bActorRequestTargetedAction(find_or_root(id), 0xB, target);
    }
}

s32 bActorRequestTargetedActionById(s8 id, s16 kind, s8 target)
{
    return bActorRequestTargetedAction(find_or_root(id), kind, target);
}

UnkTask *bActorFindTaskById(s8 id)
{
    s8 i;
    for (i = 0; i < 14; i++) {
        UnkTask *task = lbl_80309E24[i];
        if (task != 0) {
            bActorWork *work = task->unk24;
            if (work->actor->slotId == id) return lbl_80309E24[i];
        }
    }
    return 0;
}

UnkTask *bActorGetTaskByIdOrDefault(s8 id)
{
    return find_or_root(id);
}

s32 bActorTaskExists(s8 id)
{
    s8 i;
    for (i = 0; i < 14; i++) {
        UnkTask *task = lbl_80309E24[i];
        if (task != 0) {
            bActorWork *work = task->unk24;
            if (work->actor->slotId == id) return 1;
        }
    }
    return 0;
}

void bActorApplyOriginalAction(UnkTask *task)
{
    bActorWork *work = task->unk24;
    bActorRestoreOriginalAction(work->actor);
    bActorApplyActionTargetFeedback(task);
}
s32 bActionCodeToKind(u32 code, u32 *flags)
{
    s32 kind = -1;
    switch (code) {
    case 0: case 2: kind = 2; break;
    case 1: case 3: kind = 7; break;
    case 4: kind = 6; break;
    case 5: kind = 4; break;
    case 6: kind = 8; break;
    case 7: kind = 5; break;
    case 8: kind = 0xC; break;
    case 9: kind = 0x11; break;
    case 0xA: kind = 0x14; break;
    case 0xB: kind = 0x1D; break;
    case 0xF: kind = 0x13; break;
    case 0xC: kind = 0x18; break;
    case 0xD: kind = 0x19; break;
    case 0x11: *flags |= 0x100000; kind = 4; break;
    case 0xE: kind = 0xE; break;
    case 0x13: kind = 0xF; break;
    case 0x16: break;
    }
    while ((s16)kind < 0) {}
    return kind;
}

s16 bActorGetStatusActionSubtype(bActorState *actor)
{
    s32 flag;
    if (actor->slotId >= 12) return 0x23;
    flag = bActorTestStatusFlags(actor->slotId, 0x400);
    if (flag != 0) return 0x23;
    flag = bActorTestStatusFlags(actor->slotId, 0x800);
    if (flag != 0) {
        switch (actor->pendingActionCode) {
        default: return 0x24;
        case 1: case 3: return 0x25;
        }
    }
    return 0x23;
}

/* NON_MATCHING: bActorLoadStdFromCache - Payload/allocator registers and stack scheduling differ after source-local and file-header-view probes; cache ownership, header/payload copies, sentinel and cache-hit paths were reviewed. */
void bActorLoadStdFromCache(char *directory, char *name)
{
    bActorModelTemplate template;
    char base[0x20];
    char filename[0x20];
    bActorLoadContext context;
    context.resource = mldLoadModelInstance(directory, name, &template, 0, 3);
    if (context.resource != 0) {
        context.modelTemplate = &template;
        if (bMldResourceHasSingleReference(context.resource) != 0) {
            bActionStdTable *table;
            bActionDescriptor *descriptors;
            bActionStdFileHeader *original;
            strcpy(base, name);
            stripFileExtension(base);
            sprintf(filename, "%s.STD", base);
            if (lbl_8030A10C.unkFC != 0) {
                original = lbl_8030A10C.unkFC;
                lbl_8030A10C.unkFC = 0;
            } else original = bFindPreloadedFileByName(filename);
            table = fn_801E1C7C(0x20);
            memcpy(table, original, 0x10);
            descriptors = fn_801E1C7C((table->descriptorCount + 1) * sizeof(*descriptors));
            memcpy(descriptors, ((bActionDescriptor *)(original + 1)),
                table->descriptorCount * sizeof(*descriptors));
            descriptors[table->descriptorCount].actionKind = 0x26;
            descriptors[table->descriptorCount].category = 3;
            memFree(original);
            table->descriptors = descriptors;
            table->unk10 = -1;
            table->unk12 = -1;
            table->unk14 = 0;
            table->unk18 = 0;
            table->unk1C = 0;
            bStdSetEntryLoadContext(&context, table);
            bStdDispatchSetupEntry(table);
            context.resource->commands = (bActorCommandEntry *)table;
            strcat(base, "0.STD");
            bStdLoadPreloadedEntries(base, &context.resource->commands);
        } else {
            bStdSetEntryLoadContext(&context, (bActionStdTable *)context.resource->commands);
            bStdDispatchSetupEntry((bActionStdTable *)context.resource->commands);
        }
    }
}

/* NON_MATCHING: bActorLoadStdFromDirectory - Loader and stack temporaries differ after byte-count and path-branch probes; both path forms, sequential reads, sentinel, close and resource reuse were reviewed. */
void bActorLoadStdFromDirectory(char *directory, char *name)
{
    bActorModelTemplate template;
    char filename[0x80];
    char base[0x40];
    bActorLoadContext context;
    context.resource = mldLoadModelInstance(directory, name, &template, 0, 3);
    if (context.resource != 0) {
        context.modelTemplate = &template;
        if (bMldResourceHasSingleReference(context.resource) != 0) {
            bActionStdTable *table;
            bActionDescriptor *descriptors;
            void *file;
            strcpy(base, name);
            stripFileExtension(base);
            if (directory[0] != '/') {
                strcpy(filename, "/");
                strcat(filename, directory);
                strcat(filename, base);
                strcat(filename, ".STD");
            } else sprintf(filename, "%s%s.STD", directory, base);
            table = fn_801E1C7C(0x20);
            file = fioOpen(filename);
            akFioReadToBuffer(file, table, 0x10);
            descriptors = fn_801E1C7C((table->descriptorCount + 1) * sizeof(*descriptors));
            akFioReadToBuffer(file, descriptors, table->descriptorCount * sizeof(*descriptors));
            descriptors[table->descriptorCount].actionKind = 0x26;
            descriptors[table->descriptorCount].category = 3;
            fioClose(file);
            table->descriptors = descriptors;
            table->unk10 = -1;
            table->unk12 = -1;
            table->unk14 = 0;
            table->unk18 = 0;
            table->unk1C = 0;
            bStdSetEntryLoadContext(&context, table);
            bStdDispatchSetupEntry(table);
            context.resource->commands = (bActorCommandEntry *)table;
            strcat(base, "0.STD");
            bStdLoadEntriesFromDirectory(directory, base, &context.resource->commands);
        } else {
            bStdSetEntryLoadContext(&context, (bActionStdTable *)context.resource->commands);
            bStdDispatchSetupEntry((bActionStdTable *)context.resource->commands);
        }
    }
}

/* NON_MATCHING: bEffectLoopModelMotionTask - Render argument-load scheduling and the unsigned-frame conversion pool relocation remain after a bounded permuter run and three local trials; original angle and increment constants now use their verified pool symbols, and render fallback and frame-reset paths were reviewed. */
void bEffectLoopModelMotionTask(UnkTask *task)
{
    extern const f32 bEffectDegreesToAngleUnits, bEffectMotionFrameStep;
    bEffectMotionWork *work = task->unk24;
    bEffectMotionState *effect = work->effect;
    bEffectMotionHeader *motion;
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        break;
    case 1:
        fn_80299040(work->textures);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njTranslate(0, work->position.x, work->position.y, work->position.z);
        njRotateXYZ(0, (s32)(bEffectDegreesToAngleUnits * (f32)work->angles.x),
            (s32)(bEffectDegreesToAngleUnits * (f32)work->angles.y),
            (s32)(bEffectDegreesToAngleUnits * (f32)work->angles.z));
        njScale(0, work->scale.x, work->scale.y, work->scale.z);
        if (mldGetRecordMotion(work->resource->modelData, &motion, effect->motionId, work->unk16) != 0)
            drawObjectMotion(work->model, motion, work->drawFlags, effect->frame);
        else drawStaticObject(work->model, work->drawFlags);
        getGroundHeight(&work->position.y, work->position.x, work->position.z);
        njPopMatrixEx();
        if (effect != 0) {
            effect->frame += bEffectMotionFrameStep;
            if (effect->frame >= motion->frameCount) effect->frame = 0.0f;
        }
        break;
    case 2:
        memFree(effect);
        task->unk18 |= 0x40;
        break;
    }
}

#pragma dont_inline on
/* NON_MATCHING: bActorSelectPreviewAction - Saved-kind/subtype lifetimes differ after narrow/wide and mixed-width probes; eligibility, callback selection, state replacement and pending-bit clearing were reviewed. */
s32 bActorSelectPreviewAction(UnkTask *task)
{
    s16 kind = 2, subtype = -1;
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s16 index;
    if (actor->actionFlags & 0x40000000) {
        kind = actor->forcedActionKind;
        switch (kind) {
        case 0x18: case 0x19: case 0x1D: case 0x1E: subtype = actor->forcedActionSubtype; break;
        default: subtype = -1; break;
        }
    }
    if (actorCanSwitchToKind(task, kind) == 0) return 0;
    index = bActorSelectActionDescriptor(work, kind, subtype, 0);
    if (index >= 0 && actor->actionKind != kind) {
        actor->targetId = 0;
        actor->previousActionKind = actor->actionKind;
        actor->actionKind = kind;
        actor->actionSubtype = subtype;
        actor->actionPhase = 0;
        actor->previousDescriptorIndex = actor->descriptorIndex;
        actor->descriptorIndex = index;
        actor->actionComplete = 0;
        actor->actionFlags &= ~0x20000;
        return 1;
    }
    return 0;
}
#pragma dont_inline reset

/* NON_MATCHING: bActorPreviewTask - Initialization and descriptor-update scheduling differ after direct/helper placement and index-width probes; slot choice, model loads, indirect callback and teardown were reviewed. */
void bActorPreviewTask(UnkTask *task)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    switch (task->unk19[0]) {
    case 0: {
        bActorState *active;
        s16 index;
        task->unk19[0] = 1;
        place_actor(task);
        nodeCloneTree(work->resource->modelNodes, (void **)&actor->modelNodes);
        nodeCloneTree(work->resource->modelNodes, &actor->modelNodesCopy);
        actor->actionKind = 1;
        active = work->actor;
        index = bActorSelectActionDescriptor(work, active->actionKind, 0, 0);
        if (index >= 0) {
            active->previousActionKind = active->actionKind;
            active->actionPhase = 0;
            active->previousDescriptorIndex = active->descriptorIndex;
            active->descriptorIndex = index;
            active->actionComplete = 0;
        }
        actor->actionComplete = 0;
        break;
    }
    case 1:
        bActorSelectPreviewAction(task);
        actor->actionCallback(task);
        if (actor->actionFlags & 0x400000) task->unk19[0] = 2;
        break;
    case 2:
        bActorUnregisterTask(task);
        memFree(actor);
        task->unk18 |= 0x40;
        break;
    }
}
/* NON_MATCHING: bActorSelectBattleAction - Request and saved-state lifetimes differ after separate/aggregate and width probes; every selection/failure path, notification and inherited-r0 queue call were reviewed. */
s32 bActorSelectBattleAction(UnkTask *task)
{
    s16 kind, subtype = -1;
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    s16 savedKind, savedSubtype, index;
    if (actor->actionFlags & 0x40000000) {
        kind = actor->forcedActionKind;
        switch (kind) {
        case 0x18: case 0x19: case 0x1D: case 0x1E: subtype = actor->forcedActionSubtype; break;
        default: subtype = -1; break;
        }
    } else {
        if (actor->actionTask == 0) kind = 2;
        else {
            u32 code = lbl_80309730[actor->slotId].actionCode;
            s32 flag;
            actor->pendingActionCode = code;
            kind = -1;
            if (actor->slotId < 12 && lbl_8034733C != 7) {
                switch ((s32)code) {
                case 0: case 1: case 2: case 3:
                    flag = bActorTestStatusFlags(actor->slotId, 0x400);
                    if (flag != 0) kind = 0x1E;
                    else {
                        flag = bActorTestStatusFlags(actor->slotId, 0x800);
                        if (flag != 0) kind = 0x1E;
                        else kind = -1;
                    }
                    break;
                default: kind = -1; break;
                }
            }
            actor->actionFlags &= ~0x100000;
            if (kind < 0) kind = bActionCodeToKind(code, &actor->actionFlags);
            if (kind < 0) kind = 2;
        }
        switch (kind) {
        case 0x18: subtype = lbl_80309730[actor->slotId].actionSubtype; break;
        case 0x19: subtype = lbl_80309730[actor->slotId].actionSubtype; break;
        case 0x1D: subtype = lbl_80309730[actor->slotId].actionSubtype; break;
        case 0x1E: subtype = bActorGetStatusActionSubtype(actor); break;
        default: subtype = -1; break;
        }
    }
    if (actorCanSwitchToKind(task, kind) == 0) return 0;
    actor->actionCode = actor->pendingActionCode;
    savedKind = kind;
    savedSubtype = subtype;
    if (bActorSelectActionDescriptor(work, kind, subtype, 1) >= 0) bActorSubstituteSharedMotionAction(&kind, &subtype, task);
    index = bActorSelectActionDescriptor(work, kind, subtype, 0);
    if (index >= 0) {
        if (bActorShouldRestartAction(actor, index, kind, subtype)) {
            actor->unk26 = actor->actionCode;
            if (actor->originalActionKind == 0x18) actor->unk10 = kind;
            actor->flags &= ~0x200000;
            actor->actionFlags &= ~8;
            if (actor->actionFlags & 0x100000) actor->unkA = actor->actionKind;
            if (actor->actionTask != 0) {
                actor->targetId = lbl_80309730[actor->slotId].targetId;
                bActorUpdateHitReactionFlags(task);
            }
            switch (kind) {
            case 0x10: case 0x17:
                savedKind = actor->originalActionKind;
                savedSubtype = actor->originalActionSubtype;
                break;
            case 0x1D: {
                u32 found = bActionClassifySharedMotion(0x1D, savedSubtype);
                if (found != 0) {
                    savedKind = actor->originalActionKind;
                    savedSubtype = actor->originalActionSubtype;
                }
                break;
            }
            }
            if (bActorUsesActiveActionEffects(actor->slotId) && lbl_8030A10C.unk68 == 0) {
                s32 notify = 1;
                switch (kind) {
                case 2: case 7: notify = 0; break;
                }
                if (notify != 0) {
                    bActorCommandNode *node;
                    actor->effectActionKind = kind;
                    actor->effectActionSubtype = subtype;
                    actor->effectOriginalKind = savedKind;
                    actor->effectOriginalSubtype = savedSubtype;
                    actor->motionFlags |= 0x20;
                    bTryCleanupReleasedMldResources();
                    node = bStdPrepareActionResourceRequests(task, lbl_80347398, savedKind, savedSubtype);
                    if (node != 0) bTryStartResourceRequestLoad(node);
                }
            }
            actor->previousActionKind = actor->actionKind;
            actor->actionKind = kind;
            actor->actionSubtype = subtype;
            actor->requestedActionKind = savedKind;
            actor->requestedActionSubtype = savedSubtype;
            actor->actionPhase = 0;
            actor->previousDescriptorIndex = actor->descriptorIndex;
            if (fn_80017A14(actor) != 2) actor->descriptorIndex = index;
            actor->actionComplete = 0;
            actor->actionFlags &= ~0x20000;
            return 1;
        }
    } else if (actor->actionTask != 0) {
        actorPushStateHistory(actor, (s8)actor->actionCode);
        lbl_80309730[actor->slotId].actionRecorded = 1;
    }
    if (actor->actionFlags & 0x8000) actor->actionFlags &= ~0x8000;
    return 0;
}

/* NON_MATCHING: bActorBattleTask - Initialization and descriptor-update scheduling differ after direct/helper placement and index-width probes; height output, callback, both completion flags and teardown were reviewed. */
void bActorBattleTask(UnkTask *task)
{
    bActorWork *work = task->unk24;
    bActorState *actor = work->actor;
    bActorVector point;
    switch (task->unk19[0]) {
    case 0: {
        bActorState *active;
        s16 index;
        task->unk19[0] = 1;
        place_actor(task);
        nodeCloneTree(work->resource->modelNodes, (void **)&actor->modelNodes);
        nodeCloneTree(work->resource->modelNodes, &actor->modelNodesCopy);
        actor->groundHeight = bActorGetModelHeight(actor->slotId, &point);
        actor->actionKind = 1;
        active = work->actor;
        index = bActorSelectActionDescriptor(work, active->actionKind, 0, 0);
        if (index >= 0) {
            active->previousActionKind = active->actionKind;
            active->actionPhase = 0;
            active->previousDescriptorIndex = active->descriptorIndex;
            active->descriptorIndex = index;
            active->actionComplete = 0;
        }
        actor->actionComplete = 0;
        break;
    }
    case 1:
        bActorSelectBattleAction(task);
        actor->actionCallback(task);
        if ((actor->actionFlags & 0x400000) && !(actor->flags & 0x80000))
            task->unk19[0] = 2;
        break;
    case 2:
        bActorUnregisterTask(task);
        memFree(actor);
        task->unk18 |= 0x40;
        break;
    }
}
