#include "game/battle/b_actor_helpers.h"

/* [V] Section extents and values checked against the reference object:
 * .rodata 802ACF90-802ACFA0, .data 802DB3F8-802DB454, and
 * .sdata2 80348240-80348288. The switch in bActorStatusEffectsTask emits the dispatch
 * table; the numeric expressions and two tag literals emit the scalar pool. */
const struct { bActorHelperVector vector; u32 unkC; } bActorWedgeOrigin = {{0.0f, 0.0f, 0.0f}, 0};
extern const char bActorTsTexturePrefixUpper[3], bActorTsTexturePrefixLower[3];

typedef struct bActorStatusRecordView {
    s16 recoveryDisplayAmount; u8 unk2[0x12]; u32 currentHp, maxHp, statusFlags;
} bActorStatusRecordView;
extern bActorStatusRecordView *lbl_80309DE4[];
extern UnkTask *lbl_80309E24[];
extern s16 lbl_80347378;
extern struct {
    u8 unk0[0xC]; void *unkC, *unk10; u8 unk14[0x16C];
    void *unk180, *unk184; u8 unk188[0x3C]; u32 activeEffectTaskCount;
} lbl_8030A10C;

extern u32 strlen(const char *);
extern s32 rand(void);
extern UnkTask *bActorFindTaskById(s8), *bActorGetTaskByIdOrDefault(s8);
extern void vecCopy(const bActorHelperVector *, bActorHelperVector *);
extern void fn_802917C8(bActorHelperVector *, bActorHelperVector *, bActorHelperVector *, f32);
extern void vecCalcWedgeEdgeXZ(bActorHelperVector *, f32);
extern void taskLocalToWorldPoint(bActorHelperVector *, bActorHelperVector *, UnkTask *);
extern s32 bActorGridCollectTriangleIds(bActorHelperVector *, bActorHelperVector *, bActorHelperVector *, s8 *);
extern void drawLineColored(bActorHelperVector *, bActorHelperVector *, u8 *, u8 *);
extern s8 bActorGridGetIdAtPosition(bActorHelperVector *, s32);
extern s32 bActorGridContainsPosition(bActorHelperVector *), isOnOpposingSide(s8, UnkTask *);
extern void bActorGetGridPositionById(bActorHelperVector *, s8);
extern void bActorAnimateRemovedStatusIconsForSide(s32), bActorHideAllStatusPanels(void);
extern UnkTask *bEffectCreateCountedTask(UnkTaskCallback);
extern void memAllocFilled(void *, s32, s32);
extern void bActorSetStatusPanelVisibility(s8, s32), bActorSetStatusPanelDisplayMode(s8, s32);
extern s32 bActorGetResult(s32);
extern void bStatusPanelSetAmount(s16, s32), bActorAddStatusPanelIcons(s8, s32);
extern s16 bCommandDispatchActionRanges(UnkTask *, s32, s32, void *, void *);
extern s32 battleIsSlotActive(s32);
extern void sndPlaySequence(s32, s32, s32);
extern s16 bActorSelectActionDescriptor(bActorHelperWork *, s32, s32, s32), bActorResolveBaseModelId(s16);
extern f32 vecDistance3D(bActorHelperVector *, bActorHelperVector *);
extern void bActorCalcTargetLineOffsetPosition(f32 *, bActorHelperVector *, UnkTask *, bActorHelperVector *);
extern s8 bActorModelFileNameToPartyIndex(const char *);
extern void bActorRequestTargetedActionById(s8, s16, s8);
extern void nodeSumPrecedingChildChainY(s16, void *, f32 *);
extern s32 nodeGetVertexPosition(bActorHelperVector *, void *, s16);
extern s32 bActorTestStatusFlags(s32, u32);

#define WORK(task) ((bActorHelperWork *)(task)->unk24)
#define ACTOR(task) (WORK(task)->actor)
/* [V] The original checks only the signed upper bound before table access. */
#define RECORD_BITS(id, mask) ((s32)((s8)(id) < 12 ? lbl_80309DE4[(s8)(id)]->statusFlags & (mask) : 0))

void sampleClosedSplineByAngle(bActorHelperVector *points, s16 pointCount, bActorHelperVector *outPosition, f32 angleDegrees)
{
    bActorHelperVector temp;
    bActorHelperVector samples[4];
    s32 sectorDegrees;
    s16 sector, sectorOffset, index, i;
    f32 fraction;
    if (angleDegrees >= 360.0f) angleDegrees -= 360.0f;
    sectorDegrees = 360 / pointCount;
    sector = (s16)angleDegrees / sectorDegrees;
    sectorOffset = (s16)angleDegrees % sectorDegrees;
    index = sector - 1;
    if (index < 0) index = pointCount - 1;
    for (i = 0; i < 4; i++) {
        vecCopy(&points[index], &samples[i]);
        index++;
        if (index >= pointCount) index = 0;
    }
    fraction = (f32)sectorOffset / (f32)sectorDegrees;
    if (fraction <= 0.0f) fraction = 0.01f;
    /* [V] The upper endpoint becomes 0.09, as checked in the scalar pool. */
    if (fraction >= 1.0f) fraction = 0.09f;
    fn_802917C8(samples, outPosition, &temp, fraction);
}

const char bActorTsTexturePrefixUpper[3] = "TS";
const char bActorTsTexturePrefixLower[3] = "ts";

bActorHelperTextureList *bActorFindTsTextureList(s8 slotId, s16 *outTextureIndex)
{
    UnkTask *task = bActorGetTaskByIdOrDefault(slotId);
    s16 textureIndex;
    if (task == 0) task = bActorGetTaskByIdOrDefault(0);
    if (WORK(task)->textureVariants == 0) return 0;
    textureIndex = bTextureFindIndexByPrefix(WORK(task)->textureVariants, bActorTsTexturePrefixUpper);
    if (textureIndex < 0) textureIndex = bTextureFindIndexByPrefix(WORK(task)->textureVariants, bActorTsTexturePrefixLower);
    if (textureIndex >= 0) {
        *outTextureIndex = textureIndex;
        return WORK(task)->textureVariants;
    }
    return 0;
}

s16 bTextureFindIndexByPrefix(bActorHelperTextureList *textures, const char *prefix)
{
    u32 count;
    s16 textureIndex;
    s16 characterIndex;
    s16 prefixLength;
    if (textures == 0 || textures->entries == 0) return -1;
    prefixLength = strlen(prefix);
    count = textures->count;
    for (textureIndex = 0; (u32)textureIndex < count; textureIndex++) {
        const char *text = textures->entries[textureIndex].name;
        for (characterIndex = 0; characterIndex < prefixLength; characterIndex++) {
            if (text[characterIndex] != prefix[characterIndex]) break;
        }
        if (characterIndex == prefixLength) return textureIndex;
    }
    return -1;
}

s16 bTextureFindTkTxIndex(bActorHelperTextureList *textures)
{
    u32 count = textures->count;
    s16 textureIndex;
    for (textureIndex = 0; (u32)textureIndex < count; textureIndex++) {
        const char *text = textures->entries[textureIndex].name;
        if ((text[0] == 't' || text[0] == 'T') &&
            (text[1] == 'k' || text[1] == 'K' || text[1] == 'x' || text[1] == 'X')) return textureIndex;
    }
    return -1;
}

s32 bActorAreaContainsId(UnkTask *task, s16 candidateId, s16 stripWidth, s16 areaWidth, s16 areaDepth, s16 areaMode, f32 wedgeAngle)
{
    s8 slotIds[14];
    s8 i;
    for (i = 0; i < 14; i++) slotIds[i] = -1;
    switch (areaMode) {
    case 0: bActorCollectIdsInForwardStrip(task, slotIds, stripWidth, 2); break;
    case 1: return bActorGridAreaContainsId(task, 0, candidateId, areaWidth, areaDepth);
    case 2: return bActorGridAreaContainsId(task, 1, candidateId, areaWidth, areaDepth);
    case 3: bActorCollectIdsInWedge(task, slotIds, 0, wedgeAngle); break;
    }
    for (i = 0; i < 14; i++) if (slotIds[i] == candidateId) return 1;
    return 0;
}

/* NON_MATCHING: bActorCollectIdsInWedge - Zero-vector load scheduling and triangle temporaries differ after pointer, assignment-order and declaration probes. */
s32 bActorCollectIdsInWedge(UnkTask *task, s8 *outSlotIds, s8 drawOutline, f32 wedgeAngle)
{
    u8 color1[4], color2[4];
    bActorHelperVector right, left, worldRight, worldLeft, direction, worldOrigin, origin = bActorWedgeOrigin.vector;
    bActorHelperVector *rightPtr;
    register bActorHelperVector *worldRightPtr;
    s32 slotCount;
    vecCalcWedgeEdgeXZ(&direction, wedgeAngle);
    direction.x = 270.0f * direction.x;
    direction.z = 270.0f * direction.z;
    vecCopy(&origin, &left);
    vecCopy(&origin, rightPtr = &right);
    left.x += direction.x;
    left.z += direction.z;
    right.x -= direction.x;
    right.z += direction.z;
    taskLocalToWorldPoint(&origin, &worldOrigin, task);
    taskLocalToWorldPoint(&left, &worldLeft, task);
    worldRightPtr = &worldRight;
    taskLocalToWorldPoint(rightPtr, worldRightPtr, task);
    slotCount = bActorGridCollectTriangleIds(&worldOrigin, &worldLeft, worldRightPtr, outSlotIds);
    if (drawOutline != 0) {
        color1[0] = 255; color1[1] = 255; color1[2] = 0; color1[3] = 0;
        color2[0] = 255; color2[1] = 255; color2[2] = 0; color2[3] = 0;
        drawLineColored(&worldOrigin, &worldLeft, color1, color2);
        drawLineColored(&worldOrigin, worldRightPtr, color1, color2);
        drawLineColored(&worldLeft, worldRightPtr, color1, color2);
    }
    return slotCount;
}

void bActorCollectIdsInForwardStrip(UnkTask *task, s8 *outSlotIds, s16 stripWidth, s8 sideMode)
{
    bActorHelperVector origin, world, local;
    s16 j, i;
    s16 samplesInBounds = stripWidth;
    register s8 candidateId;
    bActorHelperState *actor = ACTOR(task);
    origin.z = origin.y = origin.x = 0.0f;
    for (j = 0; j < 8; j++) outSlotIds[j] = -1;
    while (samplesInBounds > 0) {
        samplesInBounds = stripWidth;
        for (i = 0; i < stripWidth; i++) {
            vecCopy(&origin, &local);
            switch (i) {
            case 1: local.x += 15.0f; break;
            case 2: local.x -= 15.0f; break;
            }
            taskLocalToWorldPoint(&local, &world, task);
            candidateId = bActorGridGetIdAtPosition(&world, 0);
            if (bActorGridContainsPosition(&world) == 0) samplesInBounds--;
            if (candidateId >= 0 && candidateId != (s8)actor->slotId &&
                ((sideMode == 0 && isOnOpposingSide(candidateId, task) != 0) ||
                 (sideMode == 1 && isOnOpposingSide(candidateId, task) == 0) || sideMode == 2)) {
                for (j = 0; j < 8; j++) {
                    if (outSlotIds[j] < 0) { outSlotIds[j] = candidateId; break; }
                    if (outSlotIds[j] == candidateId) break;
                }
            }
        }
        origin.z += 7.5f;
    }
}

s32 bActorGridAreaContainsId(UnkTask *task, s8 useTargetOrigin, s16 candidateId, s16 width, s16 depth)
{
    bActorHelperState *actor = ACTOR(task);
    bActorHelperVector point;
    f32 startX;
    s8 column, row;
    s16 originId;
    originId = useTargetOrigin != 0 ? (s8)actor->targetId : (s8)actor->slotId;
    bActorGetGridPositionById(&point, originId);
    point.x -= 15.0f * (width / 2);
    startX = point.x;
    point.z -= 15.0f * (depth / 2);
    for (row = 0; row < depth; row++) {
        for (column = 0; column < width; column++) {
            s8 cellId = bActorGridGetIdAtPosition(&point, 0);
            if (cellId >= 0 && cellId < 12 && cellId == candidateId) return 1;
            point.x += 15.0f;
        }
        point.x = startX;
        point.z += 15.0f;
    }
    return 0;
}

/* NON_MATCHING: bActorGridAreaOrSideContainsId - Origin-selection scratch registers differ after the timed permuter and three body-shape probes; signed IDs, scan arithmetic and mode branches were checked against the reference. */
s32 bActorGridAreaOrSideContainsId(UnkTask *task, s8 useTargetOrigin, s8 sideMode, s16 candidateId, s16 width, s16 depth)
{
    register bActorHelperState *actor = ACTOR(task);
    bActorHelperVector point;
    bActorHelperVector *originPoint;
    f32 startX;
    s32 gridOriginId;
    s8 column, row;
    s8 originId;
    originId = (s8)actor->slotId;
    if (originId == candidateId) return 0;
    originPoint = &point;
    if (useTargetOrigin != 0) originId = (s8)actor->targetId;
    gridOriginId = originId;
    bActorGetGridPositionById(originPoint, gridOriginId);
    point.x -= 15.0f * (width / 2);
    startX = point.x;
    point.z -= 15.0f * (depth / 2);
    for (row = 0; row < depth; row++) {
        for (column = 0; column < width; column++) {
            s8 cellId = bActorGridGetIdAtPosition(&point, 1);
            if (cellId >= 0 && cellId < 12 && cellId == candidateId) return 1;
            point.x += 15.0f;
        }
        point.x = startX;
        point.z += 15.0f;
    }
    switch (sideMode) {
    default: return 0;
    case 1: if (isOnOpposingSide((s8)candidateId, task) == 0) return 0; break;
    case 2: if (isOnOpposingSide((s8)candidateId, task) != 0) return 0; break;
    }
    return 1;
}

void bActorStatusEffectsTask(UnkTask *task)
{
    bActorStatusSequenceState *state = task->unk24;
    s8 slotId;
    lbl_80347378 |= 1;
    lbl_80347378 |= 2;
    lbl_80347378 |= 4;
    lbl_80347378 |= 8;
    switch (task->unk19[0]) {
    case 0: task->unk19[0] = 20; break;
    case 20:
        if (bActorHasRemovedStatuses(0) != 0) {
            bActorAnimateRemovedStatusIconsForSide(0);
            state->delayFrames = 120;
        } else state->delayFrames = 0;
        task->unk19[0] = 21;
        break;
    case 21:
        if (state->delayFrames == 0) {
            if (bActorHasRemovedStatuses(1) != 0) {
                bActorHideAllStatusPanels();
                bActorAnimateRemovedStatusIconsForSide(1);
                state->delayFrames = 120;
            }
            task->unk19[0] = 22;
        } else state->delayFrames--;
        break;
    case 22:
        if (state->delayFrames == 0) task->unk19[0] = 1;
        else state->delayFrames--;
        break;
    case 1:
        if (bActorStartStatusEffectTask(0x40000, state, 0) != 0) {
            task->unk19[0] = 2;
            state->flags |= 0x80000000;
        } else task->unk19[0] = 3;
        break;
    case 2:
        if (!(state->flags & 0x80000000)) task->unk19[0] = 3;
        break;
    case 3:
        if (bActorStartStatusEffectTask(0x80, state, 0) != 0) {
            task->unk19[0] = 4;
            state->flags |= 0x80000000;
        } else task->unk19[0] = 5;
        break;
    case 4:
        if (!(state->flags & 0x80000000)) task->unk19[0] = 5;
        break;
    case 5:
        if (bActorStartStatusEffectTask(0x40000, state, 1) != 0) {
            task->unk19[0] = 6;
            state->flags |= 0x80000000;
        } else task->unk19[0] = 7;
        break;
    case 6:
        if (!(state->flags & 0x80000000)) task->unk19[0] = 7;
        break;
    case 7:
        if (bActorStartStatusEffectTask(0x80, state, 1) != 0) {
            task->unk19[0] = 8;
            state->flags |= 0x80000000;
        } else task->unk19[0] = 9;
        break;
    case 8:
        if (!(state->flags & 0x80000000)) task->unk19[0] = 9;
        break;
    case 9:
        lbl_80347378 &= ~1;
        lbl_80347378 &= ~2;
        lbl_80347378 &= ~4;
        lbl_80347378 &= ~8;
        for (slotId = 0; slotId < 12; slotId++) {
            UnkTask *actorTask = bActorFindTaskById(slotId);
            if (actorTask != 0 && !(ACTOR(actorTask)->flags & 0x1000000)) {
                actorTask = bActorFindTaskById(slotId);
                if (actorTask != 0) {
                    bActorHelperState *actor = ACTOR(actorTask);
                    if (actor->actionTask != 0) actor->statusSnapshot = lbl_80309DE4[(s8)actor->slotId]->statusFlags;
                }
            }
        }
        task->unk18 |= 0x40;
        lbl_8030A10C.activeEffectTaskCount--;
        break;
    }
}

s32 bActorStartStatusEffectTask(u32 statusMask, bActorStatusSequenceState *state, u8 side)
{
    s8 firstSlot, endSlot, slotId;
    if (side != 0) { firstSlot = 4; endSlot = 12; }
    else { firstSlot = 0; endSlot = 4; }
    for (slotId = firstSlot; slotId < endSlot; slotId++) {
        UnkTask *task = bActorFindTaskById(slotId);
        if (task != 0 && RECORD_BITS(ACTOR(task)->slotId, statusMask) != 0) {
            UnkTask *child;
            bActorStatusDisplayState *work;
            switch (statusMask) {
            case 0x80:
                child = bEffectCreateCountedTask(bActorShowStatusDamageTask);
                memAllocFilled(&child->unk24, 12, 0);
                work = child->unk24;
                work->side = side;
                work->parentState = state;
                return 1;
            case 0x40000:
                child = bEffectCreateCountedTask(bActorShowStatusRecoveryTask);
                memAllocFilled(&child->unk24, 12, 0);
                work = child->unk24;
                work->side = side;
                work->parentState = state;
                return 1;
            }
        }
    }
    return 0;
}

s32 bActorHasRemovedStatuses(s32 side)
{
    s8 firstSlot, endSlot, slotId;
    switch ((s8)side) {
    case 0: firstSlot = 0; endSlot = 4; break;
    case 1: firstSlot = 4; endSlot = 12; break;
    case 2: firstSlot = 0; endSlot = 12; break;
    default: return 0;
    }
    for (slotId = firstSlot; slotId < endSlot; slotId++) {
        UnkTask *task = bActorFindTaskById(slotId);
        if (task != 0) {
            bActorHelperState *actor = ACTOR(task);
            if ((s32)(actor->statusSnapshot & 0x44E80) >
                (s32)(lbl_80309DE4[(s8)actor->slotId]->statusFlags & 0x44E80)) return 1;
        }
    }
    return 0;
}

s32 bActorHasPeriodicStatuses(s32 side)
{
    s32 recordSlot;
    s8 firstSlot, endSlot, slotId;
    switch ((s8)side) {
    case 0: firstSlot = 0; endSlot = 4; break;
    case 1: firstSlot = 4; endSlot = 12; break;
    case 2: firstSlot = 0; endSlot = 12; break;
    default: return 0;
    }
    for (slotId = firstSlot; slotId < endSlot; slotId++) {
        UnkTask *task = bActorFindTaskById(slotId);
        if (task != 0) {
            u8 actorSlotId = ACTOR(task)->slotId;
            recordSlot = actorSlotId;
            if (RECORD_BITS(recordSlot, 0x80) != 0) return 1;
            if (RECORD_BITS(recordSlot, 0x40000) != 0) return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: bActorShowStatusDamageTask - Callback registers still differ after the timed permuter and three local probes; the signed amount clamp and action argument widths match the reference. */
void bActorShowStatusDamageTask(UnkTask *task)
{
    bActorStatusDisplayState *work = task->unk24;
    s8 firstSlot;
    s8 endSlot;
    s8 slotId;
    if (work->side != 0) { firstSlot = 4; endSlot = 12; }
    else { firstSlot = 0; endSlot = 4; }
    switch (task->unk19[0]) {
    case 0: task->unk19[0] = 1; break;
    case 1:
        for (slotId = firstSlot; slotId < endSlot; slotId++) {
            UnkTask *actorTask = bActorFindTaskById(slotId);
            if (actorTask != 0) {
                bActorHelperState *actor = ACTOR(actorTask);
                if (RECORD_BITS(actor->slotId, 0x80) != 0) {
                    s32 damageAmount;
                    bActorSetStatusPanelVisibility(actor->slotId, 1);
                    bActorSetStatusPanelDisplayMode(actor->slotId, 8);
                    damageAmount = (s16)bActorGetResult(actor->slotId);
                    if (damageAmount < 0) damageAmount = 0;
                    bStatusPanelSetAmount((s8)actor->slotId, (s16)-damageAmount);
                    bActorAddStatusPanelIcons(actor->slotId, 1);
                    bCommandDispatchActionRanges(actorTask, 30, 20, lbl_8030A10C.unkC, lbl_8030A10C.unk180);
                }
            }
        }
        work->delayFrames = 90;
        task->unk19[0] = 2;
        break;
    case 2:
        if (work->delayFrames != 0) work->delayFrames--;
        else task->unk19[0] = 3;
        break;
    case 3:
        work->parentState->flags &= ~0x80000000;
        bActorHideAllStatusPanels();
        task->unk18 |= 0x40;
        lbl_8030A10C.activeEffectTaskCount--;
        break;
    }
}

/* NON_MATCHING: bActorShowStatusRecoveryTask - Callback registers and clamp temporaries differ after local-order, register-qualifier and conditional-clamp probes. */
void bActorShowStatusRecoveryTask(register UnkTask *task)
{
    register s8 firstSlot, endSlot, slotId;
    bActorStatusDisplayState *work = task->unk24;
    if (work->side != 0) { firstSlot = 4; endSlot = 12; }
    else { firstSlot = 0; endSlot = 4; }
    switch (task->unk19[0]) {
    case 0: task->unk19[0] = 1; break;
    case 1:
        for (slotId = firstSlot; slotId < endSlot; slotId++) {
            UnkTask *actorTask = bActorFindTaskById(slotId);
            if (actorTask != 0) {
                bActorHelperState *actor = ACTOR(actorTask);
                if (RECORD_BITS(actor->slotId, 0x40000) != 0) {
                    register s16 recoveryAmount = 0;
                    u8 actorSlotId;
                    bActorSetStatusPanelVisibility(actor->slotId, 1);
                    bActorSetStatusPanelDisplayMode(actor->slotId, 8);
                    actorSlotId = actor->slotId;
                    if (battleIsSlotActive(actorSlotId) != 0) recoveryAmount = lbl_80309DE4[(s8)actorSlotId]->recoveryDisplayAmount;
                    if (recoveryAmount < 0) recoveryAmount = 0;
                    bStatusPanelSetAmount((s8)actor->slotId, (s16)recoveryAmount);
                    bActorAddStatusPanelIcons(actor->slotId, 0x100);
                    bCommandDispatchActionRanges(actorTask, 31, -1, lbl_8030A10C.unk10, lbl_8030A10C.unk184);
                }
            }
        }
        sndPlaySequence(3, 1, 20);
        work->delayFrames = 90;
        task->unk19[0] = 2;
        break;
    case 2:
        if (work->delayFrames != 0) work->delayFrames--;
        else task->unk19[0] = 3;
        break;
    case 3:
        work->parentState->flags &= ~0x80000000;
        bActorHideAllStatusPanels();
        task->unk18 |= 0x40;
        lbl_8030A10C.activeEffectTaskCount--;
        break;
    }
}

s32 bActorApplyDescriptorScale(s8 slotId)
{
    UnkTask *task = bActorGetTaskByIdOrDefault(slotId);
    bActorHelperState *actor;
    s16 descriptorIndex, scaleParameter;
    f32 scale;
    if (task == 0) return 0;
    actor = ACTOR(task);
    descriptorIndex = bActorSelectActionDescriptor(WORK(task), 1, -1, 1);
    if (descriptorIndex < 0) return 0;
    if (bActorResolveBaseModelId(actor->modelId) == 233) {
        WORK(task)->scale.x = 0.8f;
        WORK(task)->scale.y = 0.8f;
        WORK(task)->scale.z = 0.8f;
        return 1;
    }
    scaleParameter = actor->descriptors[descriptorIndex].dimensionParameter;
    if (scaleParameter == 0) return 0;
    scale = 0.1f * scaleParameter + 1.0f;
    WORK(task)->scale.x = scale;
    WORK(task)->scale.y = scale;
    WORK(task)->scale.z = scale;
    return 1;
}

s32 bActorGetDescriptorHeight(s8 slotId, f32 *outHeight)
{
    UnkTask *task = bActorGetTaskByIdOrDefault(slotId);
    bActorHelperState *actor;
    s16 descriptorIndex, heightParameter;
    if (task == 0) return 0;
    actor = ACTOR(task);
    descriptorIndex = bActorSelectActionDescriptor(WORK(task), 0, -1, 1);
    if (descriptorIndex < 0) return 0;
    heightParameter = actor->descriptors[descriptorIndex].dimensionParameter;
    if (heightParameter == 0) return 0;
    *outHeight = 0.25f * (15.0f * heightParameter);
    return 1;
}

void bActorCalcPairLineEndpoints(s8 firstSlotId, s8 secondSlotId, bActorHelperVector *outFirst, bActorHelperVector *outSecond)
{
    UnkTask *firstTask = bActorGetTaskByIdOrDefault(firstSlotId);
    UnkTask *secondTask = bActorGetTaskByIdOrDefault(secondSlotId);
    bActorHelperVector firstPosition, secondPosition;
    bActorHelperVector lineOffset;
    f32 distance;
    vecCopy(&WORK(firstTask)->position, &firstPosition);
    vecCopy(&WORK(secondTask)->position, &secondPosition);
    distance = vecDistance3D(&firstPosition, &secondPosition);
    if (ACTOR(firstTask)->actionFlags & 0x200000) distance += 22.5f;
    else distance += 7.5f;
    lineOffset.x = distance;
    lineOffset.y = 0.0f;
    bActorCalcTargetLineOffsetPosition(&lineOffset.x, outFirst, secondTask, &WORK(firstTask)->position);
    distance = vecDistance3D(&firstPosition, &secondPosition);
    if (ACTOR(secondTask)->actionFlags & 0x200000) distance += 22.5f;
    else distance += 7.5f;
    lineOffset.x = distance;
    lineOffset.y = 0.0f;
    bActorCalcTargetLineOffsetPosition(&lineOffset.x, outSecond, firstTask, &WORK(secondTask)->position);
}

void fn_80017320(void) {}

/* [V] This inline lookup scans only the first twelve slots, unlike the
 * fourteen-slot general actor lookup. Keep pointer and signed-byte counters. */
#define FIND_GROUP(result, group, done) do { \
    register UnkTask **entry = lbl_80309E24; \
    s8 slot; \
    (result) = (group); \
    for (slot = 0; slot < 12; entry++, slot++) { \
        if (*entry != 0) { \
            bActorHelperWork *work = WORK(*entry); \
            if ((result) == bActorModelFileNameToPartyIndex(work->resource->fileName)) { \
                (result) = work->actor->slotId; \
                goto done; \
            } \
        } \
    } \
    (result) = -1; \
} while (0); done:

/* NON_MATCHING: bActorPickRandomPartyMember - Inlined group-lookup registers and loop initialization order differ after helper, local-order and register-qualifier probes. */
s8 bActorPickRandomPartyMember(u16 excludeFlagged)
{
    s32 exclusionMode = excludeFlagged;
    s8 partyIndex;
    s8 selectedSlotId;
    selectedSlotId = -1;
    partyIndex = 0;
    /* [V] There is no exhausted-candidate exit in the reference loop. */
    while (selectedSlotId < 0) {
        s8 slotId;
        do {
            UnkTask **entry = lbl_80309E24;
            s8 slot;
            slotId = partyIndex;
            for (slot = 0; slot < 12; entry++, slot++) {
                if (*entry != 0) {
                    bActorHelperWork *work = WORK(*entry);
                    if (slotId == bActorModelFileNameToPartyIndex(work->resource->fileName)) {
                        slotId = work->actor->slotId;
                        goto found;
                    }
                }
            }
            slotId = -1;
        } while (0);
        found:
        if (slotId >= 0 && rand() % 4 == 0) {
            if (exclusionMode != 1) selectedSlotId = slotId;
            else if (!(ACTOR(bActorGetTaskByIdOrDefault(slotId))->actionFlags & 0x100)) selectedSlotId = slotId;
        }
        partyIndex++;
        if (partyIndex == 6) partyIndex = 0;
    }
    return selectedSlotId;
}

/* NON_MATCHING: bActorStartPartyResultActions - Scan registers still differ after the timed permuter and three local-lifetime probes; signed scan tests and action argument widths are preserved. */
void bActorStartPartyResultActions(s32 selectedSlotId)
{
    s8 partyIndex, slotId;
    s32 useHpRatio;
    /* The first scan counter becomes the useHpRatio flag after the scan. */
    for (useHpRatio = 0; (s8)useHpRatio < 6; useHpRatio++) {
        FIND_GROUP(slotId, (s8)useHpRatio, foundFirst);
        if (slotId >= 0 && RECORD_BITS(slotId, 0xCD80) != 0) {
            useHpRatio = 0;
            goto scanned;
        }
    }
    useHpRatio = 1;
scanned:
    for (partyIndex = 0; partyIndex < 6; partyIndex++) {
        FIND_GROUP(slotId, partyIndex, foundSecond);
        if (slotId >= 0) {
            bActorHelperState *actor = ACTOR(bActorGetTaskByIdOrDefault(slotId));
            s8 poseIndex;
            actor->targetId = actor->slotId;
            if (slotId != (s8)selectedSlotId) actor->motionFlags |= 0x8000;
            else actor->motionFlags |= 0x20;
            if (actor->actionFlags & 0x100) {
                bActorRequestTargetedActionById(slotId, 15, slotId);
                continue;
            }
            if (useHpRatio != 0) {
                bActorStatusRecordView *record = lbl_80309DE4[slotId];
                f32 hpRatio = (f32)(s16)record->currentHp / (f32)(s16)record->maxHp;
                if (hpRatio >= 0.75f) poseIndex = 1;
                else poseIndex = 0;
            } else {
                if (RECORD_BITS(slotId, 0x8000) != 0) poseIndex = 2;
                else poseIndex = 0;
            }
            bActorRequestTargetedActionById(slotId, (s16)(poseIndex + 26), slotId);
        }
    }
}

/* NON_MATCHING: bActorFindSlotByPartyIndex - An extra table-base register copy survives pointer declaration, cast and loop-initialization probes. */
s8 bActorFindSlotByPartyIndex(s32 partyIndex)
{
    register UnkTask **entry = lbl_80309E24;
    s8 slot;
    for (slot = 0; slot < 12; entry++, slot++) {
        if (*entry != 0) {
            bActorHelperWork *work = WORK(*entry);
            if ((s8)partyIndex == bActorModelFileNameToPartyIndex(work->resource->fileName)) return work->actor->slotId;
        }
    }
    return -1;
}

/* NON_MATCHING: fn_80017778 - An extra table-base register copy survives pointer declaration, cast and loop-initialization probes. */
void fn_80017778(void)
{
    register UnkTask **entry = lbl_80309E24;
    s8 slotIndex;
    for (slotIndex = 0; slotIndex < 14; entry++, slotIndex++) {
        if (*entry != 0) ACTOR(*entry)->motionFlags &= ~0x400000;
    }
}

f32 bActorGetModelHeight(s32 slotId, bActorHelperVector *outPosition)
{
    s8 actorId = slotId;
    f32 zero;
    f32 height = 0.0f;
    UnkTask *task = bActorGetTaskByIdOrDefault(actorId);
    zero = 0.0f;
    /* [V] The reference reads this cache before its later task-null branch. */
    if (WORK(task)->resource->cachedHeight != zero) height = WORK(task)->resource->cachedHeight;
    else {
        if (bActorGetDescriptorHeight(actorId, &height) == 0) {
            bActorHelperState *actor;
            u8 *modelNode;
            s16 nodeIndex, vertexIndex;
            f32 nodeHeight;
            bActorHelperVector point;
            if (task == 0) {
                outPosition->z = outPosition->y = outPosition->x = 0.0f;
                return 0.0f;
            }
            actor = ACTOR(task);
            for (nodeIndex = 0; nodeIndex < WORK(task)->nodeCount; nodeIndex++) {
                modelNode = actor->modelNodes + nodeIndex * 0x34;
                nodeHeight = 0.0f;
                vertexIndex = 0;
                nodeSumPrecedingChildChainY(nodeIndex, actor->modelNodes, &nodeHeight);
                for (; nodeGetVertexPosition(&point, modelNode, vertexIndex) != 0; vertexIndex++) {
                    f32 vertexHeight = nodeHeight + point.y;
                    if (vertexHeight > height) height = vertexHeight;
                }
                if (nodeHeight > height) height = nodeHeight;
            }
        }
        WORK(task)->resource->cachedHeight = height;
    }
    vecCopy(&WORK(task)->position, outPosition);
    outPosition->y = height;
    return height;
}

s32 bActorTaskExistsById(s8 slotId) { return bActorFindTaskById((s8)slotId) != 0; }
s32 bActorIsTaskRegistered(s8 slotId) { return bActorFindTaskById((s8)slotId) != 0; }

s32 fn_80017A14(bActorHelperState *actor)
{
    if (actor->motionFlags & 0x800) return 1;
    if (bActorTestStatusFlags((u8)actor->slotId, 0x400) != 0 && (actor->actionFlags & 8)) return 2;
    return 0;
}
