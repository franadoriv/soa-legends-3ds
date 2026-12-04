#include "game/battle/b_actor_animation.h"

/* [V] slw uses the low six count bits and returns zero when bit 5 is set.
 * Keep that behavior defined in C for negative and oversized signed IDs too. */
#define UNK80017_BIT(value) (((u32)(value) & 32) ? 0U : (1U << ((u32)(value) & 31)))

/* [V] Detached state is external; only the three small words/bytes below
 * belong to this split. Global offsets checked against all reference users. */
extern struct {
    u8 unk0[0xC]; void *sharedCommands, *reactionCommands; s8 actorGrid[9][9]; u8 unk65[3];
    void *loaderTask; u32 flags; u8 unk70[0x7C]; f32 movementSpeedScale;
    u8 unkF0[0x90]; void *sharedCommandNodes, *reactionCommandNodes;
} lbl_8030A10C;
extern u8 lbl_803097F0[];
extern s32 lbl_8034733C;
extern u32 lbl_80347364, lbl_80347394;
extern s16 lbl_80347378;
extern UnkTask *lbl_803475A8;
u8 bActorSecondaryDrawModeHighSelector;
u8 bActorSecondaryDrawModeLowSelector;
u32 bActorSavedObjectDrawFlags;

const struct { f32 v; } bActorHiddenAlpha = { -1.0f };
const struct { f32 v; } bActorOverlayAlpha = { -0.8f };
const struct { f32 v; } bActorAnimationUnit = { 1.0f };
const struct { f32 v; } bActorAnimationZero = { 0.0f };

extern void *memset(void *, s32, u32);
extern void vecCopy(bActorAnimVector *, bActorAnimVector *);
extern void copyAngles(void *, void *);
extern void bActorPlayCurrentDescriptorMotion(UnkTask *);
extern s32 bActorUsesActiveActionEffects(s32), bAreResourceRequestsLoaded(void);
extern void fn_80032C68(void);
extern s8 bActorResolveMotionTransition(UnkTask *, s32, s16 *, s32);
extern s16 bActorFindActionStartDelay(UnkTask *, void *);
extern void bActorDispatchActionEffects(UnkTask *);
extern s8 bActorPollActionCompletion(UnkTask *);
extern void fn_80299040(void *), njPushMatrixEx(void), fn_80286EE8(void);
extern void fn_8028B498(void), njPopMatrixEx(void);
extern void njTranslate(s32, f32, f32, f32), njScale(s32, f32, f32, f32);
extern void njRotateXYZ(s32, s32, s32, s32);
extern u32 drawGetObjectFlags(void);
extern void drawSetObjectFlags(u32);
extern void drawObjectMotionShape(void *, void *, void *, f32, s32);
extern void drawObjectMotionWrappedAngles(void *, void *, f32, s32);
extern void drawObjectMotion(void *, void *, f32, s32);
extern void drawStaticObject(void *, s32);
extern void bActorApplyModelNodeSelection(UnkTask *, s32);
extern void drawStateInitDefault(bActorDrawContext *), drawStateCopyCurrent(bActorDrawContext *);
extern void bModelForceAlphaBlendDrawState(void *, bActorDrawContext *);
extern s32 drawStatePush(bActorDrawContext *);
extern void drawStatePop(bActorDrawContext *), disableFog(void);
extern void getGroundHeight(f32 *, f32, f32);
extern s32 beginTurnTowardTarget(UnkTask *);
extern void memAllocFilled(void **, u32, s32);
extern s32 triangleContainsPointXZ(void *, void *, void *, bActorAnimVector *);
extern UnkTask *bActorFindTaskById(s8);
extern s8 bActorModelFileNameToPartyIndex(void *);
extern s16 bActionFindInitialDescriptorIndex(bActorAnimDescriptor *), bActorSelectActionDescriptor(bActorAnimationWork *, s32, s32, s32);
extern void bActorGetDescriptorHeight(s32, void *), bActorApplyDescriptorScale(s32);
extern void fn_8029D008(u32), njRotateY(s32, s32), njRotateZ(s32, s32);
extern void njRotateX(s32, s32);
extern void drawObjectMotionShapeLinks(void *, void *, void *, f32, s32);
extern void drawObjectMotionLinkDuplicate(void *, void *, f32, s32);
extern void renderApplyFog(bActorRenderParameters *);
extern void drawSetAlphaReference(s32), drawResetAlphaReference(void), njMultiMatrix(s32, void *);
extern void bActorUpdateMotionStartFlag(UnkTask *);
extern s8 bSoundPrepareActorActionAudio(UnkTask *, s32, s32, s32, s32), bSoundPollActorAudioReady(UnkTask *);
extern s32 fn_80014F50(UnkTask *);
extern s16 bCommandDispatchActionRanges(UnkTask *, s32, s32, void *, void *);
extern void bActorSetStatusPanelVisibility(s32, s32), bActorRequestStatusPanelFade(s32, s32, s32, s32);
extern s16 bGetMldFileRefCountTotal(s32);
extern void bActorRecordCompletedAction(bActorAnimationState *), bActorRestoreStatusPanel(s32, s32);
extern void bActorStartDescriptorMotion(UnkTask *, s16);
extern s32 bActorPlayMotionByAction(UnkTask *, s32, s32), bActorPollMotionBlendComplete(UnkTask *), rand(void);
extern s32 stepFloatToLimit(f32 *, f32, f32);
extern s32 bActorIsSelectedForAction(s32, UnkTask *);
extern void bActorFreeMotionBlendRotationKeys(UnkTask *);
extern s32 bCommandHasMatchingEntry(void *, s32, s32, s32, s32, s32, void *);
extern void bActorSetConditionalActionDelay(UnkTask *, s32, void *), bActorClearBusyIfFeedbackIdle(s32);
extern s32 bStatusPanelHasIconFlags(s32, s32);
extern void bActorAddStatusPanelIcons(s32, s32);
extern s32 bActorRetainsTaskAfterRemoval(UnkTask *), bIsPresentationWorkIdle(void);
extern s16 bStatusPanelGetAnimationState(s32), bActorResolveBaseModelId(s16);
extern void bActorDispatchHitReactionCommands(UnkTask *), bSoundPlayHitReactionSequence(UnkTask *);
extern s32 bActorTestStatusFlags(s32, u32), bActorUsesStatusReactionOverride(UnkTask *), bTextureListHasVariants(void *);
extern void bActorDispatchPendingActionFeedback(UnkTask *), bActorClearHitReactionFlags(UnkTask *);
extern s32 bActorIsLinkedActionComplete(bActorAnimationState *);
extern void bActorApplyInitialDescriptorDrawFlags(UnkTask *);
extern void *bCommandBuildRangeList(void *);
extern void bCommandDispatchRangeForAction(UnkTask *, s32, s32, void *, void *, s32);
extern s32 bStatusPanelExists(s32);
extern void bStatusPanelCreate(s32), bStatusPanelHide(s32), bActorFaceOriginIfRequested(UnkTask *);
extern u8 bActorGetWeaponModelVariant(s32), bActorGetWeaponElement(s32);
extern s32 bEffectTryPreloadTargetResources(UnkTask *), fn_80014CC0(UnkTask *), bIsResourceLoadGateOpen(void);
extern void sndStopHandle(u32);
extern u32 sndQueueMusicSequence(s32, s32, s32);
extern void bActorSelectTextureVariant(UnkTask *, s32), bActorApplyOriginalAction(UnkTask *);
extern s8 bCameraGetBattlePhaseMode(void);
extern s32 fn_8001EB6C(bActorAnimationState *);
extern void bSoundStartActorSharedMotionStream(UnkTask *);

void bActorLoopMotionAtOriginTask(UnkTask *actorTask)
{
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    switch (actor->actionPhase) {
    case 0:
        memset(&work->position, 0, 12);
        vecCopy(&work->position, &actor->homePosition);
        bActorPlayCurrentDescriptorMotion(actorTask);
        actor->actionPhase = 1;
    case 1:
        actor->actionComplete = 1;
        break;
    }
    bActorDrawAndStepUnblendedMotion(actorTask, actor->descriptorIndex);
}

void bActorStationaryActionTask(UnkTask *actorTask)
{
    s32 flag = 0;
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    s8 result;
    s16 index;
    if (bActorUsesActiveActionEffects(actor->slotId) != 0) flag = 1;
    switch (actor->actionPhase) {
    case 0:
        actor->motionFlags &= ~0x10000000;
        actor->actionPhase = 1;
    case 1:
        if (flag != 0 && lbl_8030A10C.loaderTask == 0) {
            if (bAreResourceRequestsLoaded() != 0) actor->actionPhase = 2;
            else { fn_80032C68(); break; }
        } else actor->actionPhase = 2;
    case 2:
        bActorResolveMotionTransition(actorTask, actor->actionKind, &index, actor->actionSubtype);
        bActorPlayCurrentDescriptorMotion(actorTask);
        actor->actionPhase = 3;
    case 3:
        actor->actionDelay = bActorFindActionStartDelay(actorTask, ((bActorAnimationWork *)actorTask->unk24)->resource->commands);
        actor->actionPhase = 4;
    case 4:
        if (actor->actionDelay != 0) { actor->actionDelay--; break; }
        actor->actionPhase = 5;
    case 5:
        actor->motionFlags |= 0x10000000;
        bActorDispatchActionEffects(actorTask);
        actor->actionPhase = 6;
    case 6:
        result = bActorPollActionCompletion(actorTask);
        switch (result) {
        case 1: case 2: actor->actionPhase = 7; actor->actionComplete = 1; break;
        }
        break;
    case 7: break;
    }
    switch (actor->actionPhase) { case 1: break; default: bActorDrawAndStepUnblendedMotion(actorTask, actor->descriptorIndex); break; }
}

void bActorDrawAndStepUnblendedMotion(UnkTask *actorTask, s16 descriptorIndex)
{
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    bActorDrawContext context;
    f32 height, alpha;
    fn_80299040(work->textures);
    actor->drawDescriptorIndex = descriptorIndex;
    alpha = actor->renderParameters.alphaDelta;
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    if (bActorPushRenderParameters(&actor->renderParameters) != 0) {
        njTranslate(0, work->position.x, work->position.y, work->position.z);
        njRotateXYZ(0, work->angles[0], work->angles[1], work->angles[2]);
        njScale(0, work->scale.x, work->scale.y, work->scale.z);
        bActorSavedObjectDrawFlags = drawGetObjectFlags();
        switch (work->nodeCount) {
        case 0x4D: drawSetObjectFlags(0x8000); break;
        case 0x2F: case 0x76: drawSetObjectFlags(0x20000000); break;
        }
        if (actor->motion != 0) {
            if (actor->shapeMotion != 0) {
                if (alpha > bActorHiddenAlpha.v)
                    drawObjectMotionShape(actor->modelNodes, actor->motion, actor->shapeMotion, actor->motionFrame, work->drawFlags);
            } else {
                if ((actor->descriptors[descriptorIndex].flags & 0x200000) || (actor->descriptors[actor->previousDescriptorIndex].flags & 0x200000)) {
                    if (alpha > bActorHiddenAlpha.v) drawObjectMotionWrappedAngles(actor->modelNodes, actor->motion, actor->motionFrame, work->drawFlags);
                } else if (alpha > bActorHiddenAlpha.v) drawObjectMotion(actor->modelNodes, actor->motion, actor->motionFrame, work->drawFlags);
                if (actor->actionFlags & 0x2000000) {
                    bActorApplyModelNodeSelection(actorTask, -1); drawStateInitDefault(&context);
                    bModelForceAlphaBlendDrawState(actor->modelNodes, &context); context.materialAlpha = bActorOverlayAlpha.v;
                    if (drawStatePush(&context)) {
                        drawObjectMotion(actor->modelNodes, actor->motion, actor->motionFrame, work->drawFlags);
                        drawStatePop(&context);
                    }
                }
            }
            if (!(actor->actionFlags & 0x20000000) || (actor->actionFlags & 0x10000000))
                actor->motionFrame += actor->descriptors[descriptorIndex].frameStepOrTurnRate;
            if ((actor->actionFlags & 0x20000000) && (actor->actionFlags & 0x8000000) && actor->motionFrame >= actor->descriptors[descriptorIndex].frameStepOrTurnRate)
                actor->motionFrame -= actor->descriptors[descriptorIndex].frameStepOrTurnRate;
            if (actor->motionFrame > (f32)actor->motion->frameCount - bActorAnimationUnit.v) {
                if (actor->descriptors[descriptorIndex].flags & 0x8000000) actor->motionFrame = (f32)actor->motion->frameCount - bActorAnimationUnit.v;
                else actor->motionFrame = bActorAnimationZero.v;
                actor->motionComplete = 1;
            }
            if (actor->descriptors[descriptorIndex].flags & 0x800000) actor->motionComplete = 1;
        } else { drawStaticObject(actor->modelNodes, work->drawFlags); actor->motionComplete = 1; }
        getGroundHeight(&height, work->position.x, work->position.z);
        if (actor->actionFlags & 0x200) { if (height > work->position.y) work->position.y = height; }
        else work->position.y = height;
        switch (work->nodeCount) { case 0x4D: case 0x2F: case 0x76: drawSetObjectFlags(bActorSavedObjectDrawFlags); break; }
        drawStatePop(0); disableFog();
    }
    njPopMatrixEx();
    if (actor->motionComplete != 0 && (actor->actionFlags & 1)) { actor->actionFlags &= ~1; bActorPlayCurrentDescriptorMotion(actorTask); }
}

void bActorCommandTripletTask(UnkTask *actorTask)
{
    bActorAnimationState *actor = ((bActorAnimationWork *)actorTask->unk24)->actor;
    UnkTask *sequenceTask;
    switch (actor->actionPhase) {
    case 0:
        beginTurnTowardTarget(actorTask);
        sequenceTask = taskCreateAfterCurrent(lbl_803475A8, bActorActionSequenceTask);
        memAllocFilled(&sequenceTask->unk24, 0x18, 0);
        ((bActorActionSequence *)sequenceTask->unk24)->actorTask = actorTask;
        ((bActorActionSequence *)sequenceTask->unk24)->unk8 = actorTask;
        ((bActorActionSequence *)sequenceTask->unk24)->actionKinds[0] = 30;
        ((bActorActionSequence *)sequenceTask->unk24)->actionSubtypes[0] = 2;
        ((bActorActionSequence *)sequenceTask->unk24)->actionKinds[1] = 30;
        ((bActorActionSequence *)sequenceTask->unk24)->actionSubtypes[1] = 3;
        ((bActorActionSequence *)sequenceTask->unk24)->actionKinds[2] = 30;
        ((bActorActionSequence *)sequenceTask->unk24)->actionSubtypes[2] = 4;
        actor->actionPhase = 1;
        break;
    case 1: break;
    }
    bActorDrawAndStepMotion(actorTask, actor->previousDescriptorIndex, 0, 0, actor->modelId);
}

const struct { f32 v; } bActorGridCellHalfSize = { 7.5f };
const struct { f32 v; } bActorGridCellSize = { 15.0f };
const struct { f32 v; } bActorGridMaximum = { 67.5f };

s32 bActorGridCollectTriangleIds(void *triangleA, void *triangleB, void *triangleC, s8 *actorIds)
{
    f32 x;
    s32 count = 0;
    f32 pointX;
    s8 gridZ, actorId, gridX, idIndex;
    bActorAnimVector point;
    for (gridZ = 0; gridZ < 14; gridZ++) actorIds[gridZ] = -1;
    for (gridZ = 0; gridZ < 9; gridZ++) {
        f32 z = (bActorGridCellSize.v * gridZ + bActorGridCellHalfSize.v) - bActorGridMaximum.v;
        for (gridX = 0; gridX < 9; gridX++) {
            actorId = lbl_8030A10C.actorGrid[gridX][gridZ];
            if (actorId >= 0) {
                x = (bActorGridCellSize.v * gridX + bActorGridCellHalfSize.v) - bActorGridMaximum.v;
                /* [V] The f32 copy retains the reference's FP register allocation. */
                pointX = x;
                point.z = z; point.y = bActorAnimationZero.v;
                point.x = pointX;
                if (triangleContainsPointXZ(triangleA, triangleB, triangleC, &point) != 0) {
                    for (idIndex = 0; idIndex < 14; idIndex++) {
                        if (actorIds[idIndex] < 0) { actorIds[idIndex] = actorId; count++; break; }
                        if (actorId == actorIds[idIndex]) break;
                    }
                }
            }
        }
    }
    return count;
}

/* NON_MATCHING: bActorGridGetIdAtPosition - Narrow/wide coordinate and pointer-update probes retain different address formation and branch scheduling; signed bounds, empty cells, missing actors and flag filtering were reviewed. */
s8 bActorGridGetIdAtPosition(bActorAnimVector *position, s8 includeRemovedActors)
{
    s32 x = (s32)((bActorGridMaximum.v + position->x) / bActorGridCellSize.v);
    s32 z = (s32)((bActorGridMaximum.v + position->z) / bActorGridCellSize.v);
    s8 *cell;
    UnkTask *occupantTask;
    if ((s16)x < 0 || (s16)z < 0 || (s16)x >= 9 || (s16)z >= 9) return -1;
    cell = (s8 *)&lbl_8030A10C + (s16)x * 9 + (s16)z;
    cell += 0x14;
    if (*cell < 0) return *cell;
    occupantTask = bActorFindTaskById(*cell);
    if (occupantTask == 0) return *cell;
    if (includeRemovedActors == 0) {
        if (((bActorAnimationWork *)occupantTask->unk24)->actor->actionFlags & 0x400000) return -1;
        return *cell;
    }
    return *cell;
}

const struct { f32 v; } bActorGridMinimum = { -67.5f };

/* NON_MATCHING: bActorGridContainsPosition - Direct/reversed comparisons and named-float probes retain different FP registers; all four inclusive boundary checks were reviewed. */
s32 bActorGridContainsPosition(bActorAnimVector *position)
{
    register f32 value = position->x;
    register f32 maximum = bActorGridMaximum.v;
    register f32 minimum;
    if (value > maximum) return 0;
    minimum = bActorGridMinimum.v;
    if (value < minimum) return 0;
    value = position->z;
    if (value > maximum) return 0;
    return !(value < minimum);
}

/* NON_MATCHING: bActorUpdateGridOccupancy - Coordinate-width and cast-placement probes retain different ID-load scheduling and address registers; unchecked central writes and all eight guarded neighbors were reviewed. */
void bActorUpdateGridOccupancy(UnkTask *actorTask)
{
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    s32 x, z;
    s16 gridX, gridZ;
    if ((actor->actionFlags & 0x100) && bActorModelFileNameToPartyIndex(work->resource->fileName) < 0) return;
    x = (s32)((bActorGridMaximum.v + work->position.x) / bActorGridCellSize.v);
    z = (s32)((bActorGridMaximum.v + work->position.z) / bActorGridCellSize.v);
    for (gridX = 0; gridX < 9; gridX++) for (gridZ = 0; gridZ < 9; gridZ++)
        if (lbl_8030A10C.actorGrid[gridX][gridZ] == actor->slotId) lbl_8030A10C.actorGrid[gridX][gridZ] = -1;
    /* [V] The central write has no bounds check in the reference. */
    lbl_8030A10C.actorGrid[(s16)x][(s16)z] = actor->slotId;
    if (actor->actionFlags & 0x200000) {
        if ((s16)x >= 1) {
            lbl_8030A10C.actorGrid[(s16)x - 1][(s16)z] = actor->slotId;
            if ((s16)z >= 1) lbl_8030A10C.actorGrid[(s16)x - 1][(s16)z - 1] = actor->slotId;
            if ((s16)z < 8) lbl_8030A10C.actorGrid[(s16)x - 1][(s16)z + 1] = actor->slotId;
        }
        if ((s16)z >= 1) lbl_8030A10C.actorGrid[(s16)x][(s16)z - 1] = actor->slotId;
        if ((s16)z < 8) lbl_8030A10C.actorGrid[(s16)x][(s16)z + 1] = actor->slotId;
        if ((s16)x < 8) {
            lbl_8030A10C.actorGrid[(s16)x + 1][(s16)z] = actor->slotId;
            if ((s16)z >= 1) lbl_8030A10C.actorGrid[(s16)x + 1][(s16)z - 1] = actor->slotId;
            if ((s16)z < 8) lbl_8030A10C.actorGrid[(s16)x + 1][(s16)z + 1] = actor->slotId;
        }
    }
}

void bActorGridRemoveId(s8 actorId)
{
    s16 gridX, gridZ;
    for (gridX = 0; gridX < 9; gridX++) for (gridZ = 0; gridZ < 9; gridZ++)
        if (lbl_8030A10C.actorGrid[gridX][gridZ] == actorId) lbl_8030A10C.actorGrid[gridX][gridZ] = -1;
}

/* NON_MATCHING: bActorGetSlotPositionXZ - Pointer/index and integer-address probes retain different r3/r6 allocation; the null path and both 0x10-stride field reads were reviewed. */
void bActorGetSlotPositionXZ(UnkTask *actorTask, f32 *outX, f32 *outZ)
{
    u8 *positionEntry;
    s32 slotId;
    if (actorTask != 0) {
        slotId = *(s16 *)actorTask->unk24;
        positionEntry = lbl_803097F0 + slotId * 16;
        *outX = *(f32 *)(positionEntry + 0x1C); *outZ = *(f32 *)(positionEntry + 0x20);
    }
}

void bActorLoadMovementParameters(UnkTask *actorTask)
{
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    bActorAnimDescriptor *table = actor->descriptors;
    s16 index = bActionFindInitialDescriptorIndex(table);
    f32 value;
    actor->turnRate = table[index].frameStepOrTurnRate;
    actor->moveSpeed = lbl_8030A10C.movementSpeedScale * table[index].blendDurationOrMoveSpeed;
    index = bActorSelectActionDescriptor(work, 1, -1, 1);
    value = table[index].blendDurationOrMoveSpeed;
    if (value != bActorAnimationZero.v) actor->returnSpeed = lbl_8030A10C.movementSpeedScale * value;
    else actor->returnSpeed = actor->moveSpeed;
    bActorGetDescriptorHeight((u8)actor->slotId, &actor->groundHeightBits);
    bActorApplyDescriptorScale((u8)actor->slotId);
}

void bActorDrawSecondaryModel(UnkTask *actorTask, s8 motionKind, f32 motionFrame)
{
    bActorAnimationWork *work;
    bActorAnimationState *actor;
    void *model;
    bActorDrawContext context;
    u16 highModeBits, lowModeBits;
    u8 highModeSelector;
    u32 options;
    if (motionKind < 0) return;
    work = actorTask->unk24; actor = work->actor; model = (void *)work->modelAddress;
    drawStateInitDefault(&context); bModelForceAlphaBlendDrawState(actor->modelNodes, &context);
    options = context.flags | 0x8000;
    highModeSelector = bActorSecondaryDrawModeHighSelector;
    context.materialAlpha = actor->secondaryAlpha; context.flags = options;
    switch (highModeSelector) {
    default: case 0: highModeBits = 0; break;
    case 1: highModeBits = 0x800; break; case 2: highModeBits = 0x1000; break;
    case 3: highModeBits = 0x1800; break; case 4: highModeBits = 0x2000; break;
    case 5: highModeBits = 0x2800; break; case 6: highModeBits = 0x3000; break; case 7: highModeBits = 0x3800; break;
    }
    switch (bActorSecondaryDrawModeLowSelector) {
    default: case 0: lowModeBits = 0; break; case 1: lowModeBits = 0x100; break;
    case 2: lowModeBits = 0x200; break; case 3: lowModeBits = 0x300; break;
    case 4: lowModeBits = 0x400; break; case 5: lowModeBits = 0x500; break;
    case 6: lowModeBits = 0x600; break; case 7: lowModeBits = 0x700; break;
    }
    fn_8029D008(lowModeBits | highModeBits);
    if (drawStatePush(&context)) {
        njTranslate(0, actor->secondaryPosition.x, actor->secondaryPosition.y, actor->secondaryPosition.z);
        switch (actor->secondaryRotationMode) {
        case 0: case 1: njRotateY(0, actor->secondaryYaw); njRotateZ(0, actor->secondaryRoll); break;
        case 3: case 4: njRotateX(0, actor->secondaryPitch); break;
        }
        njScale(0, actor->secondaryScale.x, actor->secondaryScale.y, actor->secondaryScale.z);
        switch (motionKind) {
        case 0: drawObjectMotionShapeLinks(model, actor->motionLink, actor->shapeMotionLink, motionFrame, 1); break;
        case 1: drawObjectMotionLinkDuplicate(model, actor->motionLink, motionFrame, 1); break;
        case 2: drawObjectMotionShape(model, actor->motion, actor->shapeMotion, motionFrame, 1); break;
        case 4: drawObjectMotionWrappedAngles(model, actor->motion, motionFrame, 1); break;
        case 3: drawObjectMotion(model, actor->motion, motionFrame, 1); break;
        }
        drawStatePop(&context);
    }
}

void bActorDrawAlphaOverlay(UnkTask *actorTask, bActorAnimationState *actor, bActorAnimationWork *work)
{
    bActorDrawContext context;
    bActorApplyModelNodeSelection(actorTask, -1); drawStateInitDefault(&context);
    bModelForceAlphaBlendDrawState(actor->modelNodes, &context); context.materialAlpha = bActorOverlayAlpha.v;
    if (drawStatePush(&context)) {
        drawObjectMotion(actor->modelNodes, actor->motion, actor->motionFrame, work->drawFlags);
        drawStatePop(&context);
    }
}

/* [V] The reference keeps this helper out of line in later callers too. */
#pragma dont_inline on
s32 bActorPushRenderParameters(bActorRenderParameters *parameters)
{
    bActorDrawContext context;
    drawStateCopyCurrent(&context);
    context.flags |= 0x800;
    context.materialAlpha = parameters->alphaDelta; context.materialRed = parameters->materialRed;
    context.materialGreen = parameters->materialGreen; context.materialBlue = parameters->materialBlue;
    if (lbl_80347394 != 0) context.attributeAndMask &= ~0x700;
    else context.attributeAndMask &= ~0x700;
    if (parameters->alphaDelta < bActorAnimationZero.v) context.attributeOrMask |= 0x800;
    else context.attributeAndMask &= ~0x500;
    if (parameters->unk28 != 1) context.flags &= ~0x40;
    context.sourceBlend = parameters->sourceBlend; context.destinationBlend = parameters->destinationBlend; context.fogEnabled = parameters->unk2C;
    if (drawStatePush(&context) == 0) return 0;
    if (parameters->fogEnabled != 0) renderApplyFog(parameters);
    return 1;
}

#pragma dont_inline reset

void bActorPopRenderParameters(void)
{
    drawStatePop(0); disableFog();
}

const struct { f32 v; } bActorAlternateDrawAlphaThreshold = { -0.1f };

/* NON_MATCHING: bActorDrawAndStepMotion - Permuter and declaration-order probes recover integer registers; eight FP register rows remain in the frame increment/clamp, with selectors, drawing, frame updates and cleanup reviewed against the original. */
void bActorDrawAndStepMotion(UnkTask *actorTask, s16 descriptorIndex, s16 useAlternateModel, bActorAnimationWork *alternateWork, s16 modelId)
{
    bActorAnimationWork *work;
    bActorAnimationState *actor;
    void *model;
    s32 flags;
    s8 motionKind = -1;
    u32 savedObjectFlags = drawGetObjectFlags();
    s32 useAlphaReference, useDirectAngles, directAngleModel;
    f32 alpha, height;
    bActorDrawContext context, extra;
    drawSetObjectFlags(savedObjectFlags & ~0x4000);
    useAlphaReference = 0;
    switch (modelId) {
    case 0x23: case 0x26: case 0x51: case 0x89: case 0x8A: case 0x8B:
        useAlphaReference = 1; drawSetAlphaReference(0xD0); break;
    }
    if (useAlphaReference) drawSetObjectFlags(0x10008000);
    switch (modelId) {
    case 0x9D: drawSetObjectFlags(0); break;
    case 0xA2: case 0xA7: case 0xAC: case 0xB1: drawSetObjectFlags(0x8000); break;
    }
    work = actorTask->unk24; actor = work->actor;
    /* [V] Other selector values do not initialize model/flags in the binary. */
    switch (useAlternateModel) {
    case 0:
        if (actor->alternateTextures != 0 && (actor->actionFlags & 0x400)) fn_80299040(actor->alternateTextures);
        else fn_80299040(work->textures);
        model = actor->modelNodes; flags = work->drawFlags; break;
    case 1:
        fn_80299040(alternateWork->textures); model = (void *)alternateWork->modelAddress; flags = alternateWork->drawFlags; break;
    }
    actor->drawDescriptorIndex = descriptorIndex; alpha = actor->renderParameters.alphaDelta;
    if (lbl_8034733C != 0 && alpha < bActorAlternateDrawAlphaThreshold.v) flags = 4;
    useDirectAngles = 0; directAngleModel = 0;
    switch (modelId) {
    case 0x1D: case 0x1E: case 0x29: case 0x3A: case 0x59: case 0x6D: case 0x79: case 0xFF:
        directAngleModel = 1; break;
    }
    if (directAngleModel) useDirectAngles = 1;
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    if (bActorPushRenderParameters(&actor->renderParameters)) {
        if (actor->drawMatrix != 0) njMultiMatrix(0, actor->drawMatrix);
        else {
            njTranslate(0, work->position.x, work->position.y, work->position.z);
            njRotateXYZ(0, work->angles[0], work->angles[1], work->angles[2]);
        }
        njScale(0, work->scale.x, work->scale.y, work->scale.z);
        if (actor->actionFlags & 0x80000000) {
            if (actor->shapeMotion != 0) {
                if (alpha > bActorHiddenAlpha.v) {
                    if (!(actor->flags & 0x2000000)) drawObjectMotionShapeLinks(model, actor->motionLink, actor->shapeMotionLink, actor->motionFrame, flags);
                    motionKind = 0;
                }
            } else if (alpha > bActorHiddenAlpha.v) {
                if (!(actor->flags & 0x2000000)) drawObjectMotionLinkDuplicate(model, actor->motionLink, actor->motionFrame, flags);
                motionKind = 1;
            }
            actor->motionFrame += actor->motionBlendStep;
            if (actor->motionFrame > bActorAnimationUnit.v) actor->motionFrame = bActorAnimationUnit.v;
        } else if (actor->motion != 0) {
            bActorUpdateMotionStartFlag(actorTask);
            if (actor->shapeMotion != 0) {
                if (alpha > bActorHiddenAlpha.v) {
                    if (!(actor->flags & 0x2000000)) drawObjectMotionShape(model, actor->motion, actor->shapeMotion, actor->motionFrame, flags);
                    motionKind = 2;
                }
            } else {
                if (((actor->descriptors[descriptorIndex].flags & 0x200000) || (actor->descriptors[actor->previousDescriptorIndex].flags & 0x200000)) && !useDirectAngles) {
                    if (alpha > bActorHiddenAlpha.v) {
                        if (!(actor->flags & 0x2000000)) drawObjectMotionWrappedAngles(model, actor->motion, actor->motionFrame, flags);
                        motionKind = 4;
                    }
                } else if (alpha > bActorHiddenAlpha.v) {
                    if (!(actor->flags & 0x2000000)) drawObjectMotion(model, actor->motion, actor->motionFrame, flags);
                    motionKind = 3;
                }
                if (actor->actionFlags & 0x2000000) {
                    bActorApplyModelNodeSelection(actorTask, -1); drawStateInitDefault(&context);
                    bModelForceAlphaBlendDrawState(actor->modelNodes, &context); context.materialAlpha = bActorOverlayAlpha.v;
                    if (drawStatePush(&context)) {
                        drawObjectMotion(actor->modelNodes, actor->motion, actor->motionFrame, work->drawFlags);
                        drawStatePop(&context);
                    }
                }
            }
            if (actor->motionFlags & 0x1000) {
                drawStateInitDefault(&extra); bModelForceAlphaBlendDrawState(actor->modelNodes, &extra);
                extra.materialAlpha = actor->extraPassAlpha; fn_80299040(actor->alternateTextures);
                if (drawStatePush(&extra)) {
                    njScale(0, bActorAnimationUnit.v, bActorAnimationUnit.v, bActorAnimationUnit.v);
                    if (actor->shapeMotion != 0) drawObjectMotionShape(actor->modelNodes, actor->motion, actor->shapeMotion, actor->motionFrame, work->drawFlags);
                    else drawObjectMotion(actor->modelNodes, actor->motion, actor->motionFrame, work->drawFlags);
                    drawStatePop(&extra);
                }
            }
            if ((!(actor->actionFlags & 0x20000000) && !(actor->motionFlags & 0x800)) || (actor->actionFlags & 0x10000000)) {
                if (!(actor->motionFlags & 0x2000)) actor->motionFrame += actor->descriptors[descriptorIndex].frameStepOrTurnRate;
            }
            if ((actor->actionFlags & 0x20000000) && (actor->actionFlags & 0x8000000) && actor->motionFrame >= actor->descriptors[descriptorIndex].frameStepOrTurnRate)
                actor->motionFrame -= actor->descriptors[descriptorIndex].frameStepOrTurnRate;
            if (actor->motionFrame > (f32)actor->motion->frameCount - bActorAnimationUnit.v) {
                if (actor->descriptors[descriptorIndex].flags & 0x8000000) actor->motionFrame = (f32)actor->motion->frameCount - bActorAnimationUnit.v;
                else actor->motionFrame = bActorAnimationZero.v;
                actor->motionComplete = 1;
            }
            if ((actor->descriptors[descriptorIndex].flags & 0x800000) || (actor->motionFlags & 0x800)) actor->motionComplete = 1;
        } else { drawStaticObject(model, flags); actor->motionComplete = 1; }
        if (actor->flags & 0x4000000) bActorDrawSecondaryModel(actorTask, motionKind, actor->motionFrame);
        actor->drawMotionKind = motionKind;
        getGroundHeight(&height, work->position.x, work->position.z);
        if (actor->actionFlags & 0x200) { if (height > work->position.y) work->position.y = height; }
        else work->position.y = height;
        drawStatePop(0); disableFog();
    }
    njPopMatrixEx();
    if (actor->motionComplete && (actor->actionFlags & 1)) { actor->actionFlags &= ~1; bActorPlayCurrentDescriptorMotion(actorTask); }
    if (!(actor->motionFlags & 0x40000000)) {
        bActorUpdateGridOccupancy(actorTask); vecCopy(&work->position, &actor->gridPosition);
        copyAngles(work->angles, actor->gridAngles);
    }
    drawSetObjectFlags(savedObjectFlags); drawResetAlphaReference();
}

/* NON_MATCHING: bActorRetireTask - ID-mask and shift-guard probes retain different bit construction; the C guard preserves slw for all signed byte IDs, and all states and countdown exits were reviewed. */
void bActorRetireTask(UnkTask *actorTask)
{
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    bActorAnimationResource *descriptor = work->resource;
    void *data = descriptor->commands;
    switch (actor->actionPhase) {
    case 0:
        if (bActorModelFileNameToPartyIndex(descriptor->fileName) >= 0) lbl_8030A10C.flags |= 0x400;
        if (bSoundPrepareActorActionAudio(actorTask, actor->effectActionKind, actor->effectActionSubtype, actor->effectOriginalKind, actor->effectOriginalSubtype) != -1) actor->actionPhase = 1;
        else actor->actionPhase = 2;
        break;
    case 1:
        if (bSoundPollActorAudioReady(actorTask) == 0) break;
        actor->actionPhase = 2;
    case 2:
        actor->actionPhase = 3; break;
    case 3:
        if (actor->motionFlags & 0x2000000) break;
        if (fn_80014F50(actorTask)) actor->actionPhase = 4;
        else { bActorPlayCurrentDescriptorMotion(actorTask); actor->sharedMotionTimer = 60; actor->actionPhase = 12; }
        if (bActorModelFileNameToPartyIndex(work->resource->fileName) >= 0) bCommandDispatchActionRanges(actorTask, 20, -1, data, actor->commandNodes);
        break;
    case 4:
        lbl_80347378 |= UNK80017_BIT(actor->slotId);
        actor->actionFlags |= 0x100; bActorPlayCurrentDescriptorMotion(actorTask);
        if (bActorModelFileNameToPartyIndex(work->resource->fileName) < 0) {
            bCommandDispatchActionRanges(actorTask, 20, -1, lbl_8030A10C.sharedCommands, lbl_8030A10C.sharedCommandNodes);
            bActorSetStatusPanelVisibility((u8)actor->slotId, 1); bActorRequestStatusPanelFade(actor->slotId, 3, 30, 1);
        }
        bActorGridRemoveId(actor->slotId);
        actor->actionPhase = 5; break;
    case 5:
        if (actor->actionFlags & 0x40000) break;
        if (bGetMldFileRefCountTotal(1) != 0) break;
        actor->actionPhase = 6; break;
    case 6:
        bActorSetStatusPanelVisibility((u8)actor->slotId, 0);
        if (actor->actionTask != 0) { lbl_80347378 &= ~UNK80017_BIT(actor->slotId); bActorRecordCompletedAction(actor); }
        actor->actionComplete = 1; actor->actionPhase = 9; break;
    case 9:
        if (bActorModelFileNameToPartyIndex(descriptor->fileName) < 0 && lbl_80347394 == 0) { actor->actionPhase = 11; actor->sharedMotionTimer = 3; }
        else actor->actionPhase = 12;
        break;
    case 11:
        if (actor->sharedMotionTimer == 0) actor->actionFlags |= 0x400000;
        else actor->sharedMotionTimer--;
        return;
    case 12:
        if (actor->sharedMotionTimer == 30) bActorRestoreStatusPanel((u8)actor->slotId, 0);
        if (actor->sharedMotionTimer == 0) {
            actor->actionComplete = 1; bActorRecordCompletedAction(actor);
            if (bActorModelFileNameToPartyIndex(work->resource->fileName) >= 0) lbl_8030A10C.flags &= ~0x400;
        } else actor->sharedMotionTimer--;
        break;
    }
    if (actor->actionDelay != 0) actor->actionDelay--;
    bActorDrawAndStepMotion(actorTask, actor->descriptorIndex, 0, 0, actor->modelId);
}

const struct { f32 v; } bActorAnimationDegreesToAngleUnits = { 182.04445f };

void bActorTurnAndCycleMotionsTask(UnkTask *actorTask)
{
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    s16 index;
    s8 result;
    switch (actor->actionPhase) {
    case 0:
        bActorLoadMovementParameters(actorTask); actor->motionFlags |= 0x20000000;
        if (beginTurnTowardTarget(actorTask)) {
            result = bActorResolveMotionTransition(actorTask, 3, &index, -1);
            switch (result) {
            case 2: bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 2; goto draw;
            case 1: bActorPlayMotionByAction(actorTask, 3, -1); break;
            }
            actor->actionPhase = 1;
        } else {
            result = bActorResolveMotionTransition(actorTask, actor->actionKind, &index, actor->actionSubtype);
            if (result == 2) { bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 3; }
            else { bActorPlayCurrentDescriptorMotion(actorTask); actor->actionPhase = 4; }
        }
        break;
    case 2:
        if (bActorPollMotionBlendComplete(actorTask)) { bActorPlayMotionByAction(actorTask, 3, -1); actor->actionPhase = 1; }
        break;
    case 1:
        if (stepFloatToLimit(&actor->turnCurrentDegrees, actor->turnTargetDegrees, actor->turnStepDegrees)) {
            work->angles[1] = (s32)(bActorAnimationDegreesToAngleUnits.v * actor->turnTargetDegrees);
            result = bActorResolveMotionTransition(actorTask, actor->actionKind, &index, actor->actionSubtype);
            switch (result) {
            case 2: bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 3; goto draw;
            case 1: bActorPlayCurrentDescriptorMotion(actorTask); break;
            }
            actor->actionPhase = 4;
        } else work->angles[1] = (s32)(bActorAnimationDegreesToAngleUnits.v * actor->turnCurrentDegrees);
        break;
    case 3:
        if (bActorPollMotionBlendComplete(actorTask)) { bActorPlayCurrentDescriptorMotion(actorTask); actor->actionPhase = 4; }
        break;
    case 4:
        actor->actionPhase = 5;
    case 5:
        result = bActorPollActionCompletion(actorTask);
        switch (result) {
        case 1: case 2:
            actor->actionFlags |= 1;
            if (bActorPlayMotionByAction(actorTask, 4, -1) == 0) actor->actionFlags &= ~1;
            actor->actionPhase = 7; break;
        }
        break;
    case 7:
        if (actor->motionComplete) {
            switch (rand() % 3) {
            case 0: bActorPlayMotionByAction(actorTask, 8, -1); break;
            case 1: bActorPlayMotionByAction(actorTask, 4, -1); break;
            case 2: bActorPlayMotionByAction(actorTask, 13, -1); break;
            }
        }
        break;
    }
draw:
    switch (actor->actionPhase) {
    case 7: bActorDrawAndStepMotion(actorTask, actor->secondaryDescriptorIndex, 0, 0, actor->modelId); break;
    default: bActorDrawAndStepMotion(actorTask, actor->descriptorIndex, 0, 0, actor->modelId); break;
    }
}

void bActorActionSequenceTask(UnkTask *sequenceTask)
{
    bActorActionSequence *work = sequenceTask->unk24;
    bActorAnimationState *actor = ((bActorAnimationWork *)work->actorTask->unk24)->actor;
    if (work->actionKinds[0] == 0) sequenceTask->unk19[0] = 4;
    switch (sequenceTask->unk19[0]) {
    case 0:
        actor->actionFlags |= 0x40010000; actor->actionComplete = 1;
        actor->forcedActionKind = work->actionKinds[work->nextIndex]; actor->forcedActionSubtype = work->actionSubtypes[work->nextIndex];
        work->nextIndex = 1; sequenceTask->unk19[0] = 1; break;
    case 1:
        actor->actionFlags |= 0x40000000;
        if (actor->actionKind == actor->forcedActionKind) sequenceTask->unk19[0] = 2;
        break;
    case 2:
        actor->actionFlags |= 0x40000000;
        if (work->actionKinds[work->nextIndex] == 0) { sequenceTask->unk19[0] = 4; break; }
        if (actor->actionComplete != 0) {
            actor->forcedActionKind = work->actionKinds[work->nextIndex]; actor->forcedActionSubtype = work->actionSubtypes[work->nextIndex];
            work->nextIndex++;
            if (work->nextIndex >= 3 || work->actionKinds[work->nextIndex] == 0) sequenceTask->unk19[0] = 3;
        }
        break;
    case 3:
        if ((work->actionKinds[1] == 5 || work->actionKinds[1] == 4) && work->actionKinds[0] == 11) actor->motionFlags |= 4;
        actor->actionFlags &= ~0x40010000; sequenceTask->unk19[0] = 4; break;
    case 4:
        if (actor->actionComplete != 0) {
            if (lbl_80347394 == 0) {
                if (lbl_8034733C != 5) break;
                actor->motionFlags &= ~4; sequenceTask->unk18 |= 0x40;
            } else { actor->motionFlags &= ~4; sequenceTask->unk18 |= 0x40; }
        }
        break;
    }
}

void fn_80019D7C(UnkTask *actorTask)
{
    bActorAnimationState *actor = ((bActorAnimationWork *)actorTask->unk24)->actor;
    UnkTask *sequenceTask;
    switch (actor->actionPhase) {
    case 0:
        sequenceTask = taskCreateAfterCurrent(lbl_803475A8, bActorActionSequenceTask); memAllocFilled(&sequenceTask->unk24, 0x18, 0);
        ((bActorActionSequence *)sequenceTask->unk24)->actorTask = actorTask;
        ((bActorActionSequence *)sequenceTask->unk24)->unk8 = actorTask;
        ((bActorActionSequence *)sequenceTask->unk24)->actionKinds[0] = 11;
        ((bActorActionSequence *)sequenceTask->unk24)->actionKinds[1] = 5;
        actor->actionPhase = 1; break;
    case 1: break;
    }
    bActorDrawAndStepMotion(actorTask, actor->previousDescriptorIndex, 0, 0, actor->modelId);
}

void fn_80019E44(UnkTask *actorTask)
{
    bActorAnimationState *actor = ((bActorAnimationWork *)actorTask->unk24)->actor;
    UnkTask *sequenceTask;
    switch (actor->actionPhase) {
    case 0:
        sequenceTask = taskCreateAfterCurrent(lbl_803475A8, bActorActionSequenceTask); memAllocFilled(&sequenceTask->unk24, 0x18, 0);
        ((bActorActionSequence *)sequenceTask->unk24)->actorTask = actorTask;
        ((bActorActionSequence *)sequenceTask->unk24)->unk8 = actorTask;
        ((bActorActionSequence *)sequenceTask->unk24)->actionKinds[0] = 11;
        ((bActorActionSequence *)sequenceTask->unk24)->actionKinds[1] = 4;
        actor->actionPhase = 1; break;
    case 1: break;
    }
    bActorDrawAndStepMotion(actorTask, actor->previousDescriptorIndex, 0, 0, actor->modelId);
}

/* NON_MATCHING: bActorRemovalActionTask - Work-pointer, switch and shift probes retain different register allocation and bit construction; effect fallback, wait states and early timeout returns were reviewed. */
void bActorRemovalActionTask(UnkTask *actorTask)
{
    bActorAnimationWork *current = actorTask->unk24;
    bActorAnimationState *actor = current->actor;
    bActorAnimationWork *work = current;
    void *data = current->resource->commands;
    s16 index, result;
    s8 status;
    bActorIsSelectedForAction(actor->slotId, actorTask);
    switch (actor->actionPhase) {
    case 11:
        if (bSoundPollActorAudioReady(actorTask)) actor->actionPhase = 1;
        break;
    case 0:
        lbl_80347378 |= UNK80017_BIT(actor->slotId);
        if (bAreResourceRequestsLoaded() == 0) break;
        if (bCommandHasMatchingEntry(data, 14, -1, 0x3B, 3, 2, actor->commandNodes)) {
            actor->motionFlags |= 0x20;
            if (bSoundPrepareActorActionAudio(actorTask, 14, -1, 14, -1) != -1) actor->actionPhase = 11;
            else actor->actionPhase = 1;
            break;
        }
        actor->actionPhase = 1;
    case 1:
        actor->actionFlags |= 0x100; actor->flags &= 0xFFFFFFF; actor->actionPhase = 5;
    case 5:
        if (actor->actionFlags & 2) {
            if (bActorResolveMotionTransition(actorTask, actor->actionKind, &index, actor->actionSubtype) == 2) {
                bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 8;
            } else { bActorPlayCurrentDescriptorMotion(actorTask); actor->actionPhase = 2; }
            break;
        }
        status = bActorResolveMotionTransition(actorTask, 7, &index, -1);
        switch (status) {
        case 2: bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 9; goto draw;
        case 1: bActorPlayMotionByAction(actorTask, 7, -1); actor->descriptorIndex = actor->secondaryDescriptorIndex; break;
        }
        actor->actionPhase = 2; break;
    case 8:
        if (bActorPollMotionBlendComplete(actorTask)) { bActorPlayCurrentDescriptorMotion(actorTask); actor->actionPhase = 2; }
        break;
    case 9:
        if (bActorPollMotionBlendComplete(actorTask)) { bActorPlayMotionByAction(actorTask, 7, -1); actor->descriptorIndex = actor->secondaryDescriptorIndex; actor->actionPhase = 2; }
        break;
    case 2:
        bActorFreeMotionBlendRotationKeys(actorTask);
        result = bCommandDispatchActionRanges(actorTask, actor->actionKind, actor->actionSubtype, ((bActorAnimationWork *)actorTask->unk24)->resource->commands, actor->commandNodes);
        if (bActorSelectActionDescriptor(work, 14, -1, 1) < 0 && result == 0) {
            if (bActorModelFileNameToPartyIndex(work->resource->fileName) < 0 && result == 0)
                bCommandDispatchActionRanges(actorTask, actor->actionKind, actor->actionSubtype, lbl_8030A10C.sharedCommands, lbl_8030A10C.sharedCommandNodes);
        }
        bActorSetConditionalActionDelay(actorTask, 1, ((bActorAnimationWork *)actorTask->unk24)->resource->commands);
        if (bActorModelFileNameToPartyIndex(work->resource->fileName) < 0) {
            bActorGridRemoveId(actor->slotId); bActorRequestStatusPanelFade(actor->slotId, 3, 30, 1);
        }
        actor->actionPhase = 3; break;
    case 3:
        if ((actor->motionComplete && actor->actionDelay == 0) || ((actor->actionFlags & 0x20000000) && actor->actionDelay == 0)) {
            if (!(actor->actionFlags & 0x40000)) actor->actionPhase = 4;
        }
        break;
    case 4:
        if (actor->actionTask != 0) {
            bActorClearBusyIfFeedbackIdle(actor->slotId); actor->motionFlags &= ~1; bActorRecordCompletedAction(actor);
        }
        actor->actionComplete = 1;
        if (bActorModelFileNameToPartyIndex(work->resource->fileName) >= 0 && lbl_80347394 == 0) {
            if (bStatusPanelHasIconFlags(actor->slotId, 2) == 0) {
                bActorAddStatusPanelIcons((u8)actor->slotId, 2); lbl_80347378 |= UNK80017_BIT(actor->slotId);
            }
        }
        actor->actionPhase = 7; break;
    case 7:
        if (bActorModelFileNameToPartyIndex(work->resource->fileName) < 0 && lbl_80347394 == 0) {
            actor->sharedMotionTimer = 3;
            if (bActorRetainsTaskAfterRemoval(actorTask)) actor->actionPhase = 12;
            else { actor->actionPhase = 10; return; }
        } else {
            if (lbl_80347394 != 0) break;
            if (bStatusPanelGetAnimationState(actor->slotId) != 3) bActorClearBusyIfFeedbackIdle(actor->slotId);
            actor->actionFlags &= ~0x2000;
        }
        break;
    case 10:
        if (actor->sharedMotionTimer == 0) {
            if (bIsPresentationWorkIdle()) actor->actionFlags |= 0x400000;
        } else actor->sharedMotionTimer--;
        return;
    case 12:
        if (actor->sharedMotionTimer == 0) {
            if (bIsPresentationWorkIdle()) {
                actor->actionFlags |= 0x400000;
                if (bActorRetainsTaskAfterRemoval(actorTask)) actor->flags |= 0x80000;
            }
        } else actor->sharedMotionTimer--;
        break;
    }
draw:
    if (actor->actionDelay != 0) actor->actionDelay--;
    bActorDrawAndStepMotion(actorTask, actor->descriptorIndex, 0, 0, actor->modelId);
}

/* NON_MATCHING: bActorHitReactionTask - Countdown/dispatch layout and shift probes retain different branches and guarded bit construction; all states, temporary animation replacement and final drawing selection were reviewed. */
void bActorHitReactionTask(UnkTask *actorTask)
{
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    s16 index, savedDescriptorIndex;
    s8 status;
    actor->motionFlags |= 0x80000;
    switch (actor->actionPhase) {
    case 0:
        actor->actionFlags &= ~0x10; actor->actionFlags &= ~0x100000; actor->actionDelay = 0;
        if (beginTurnTowardTarget(actorTask)) { actor->motionFlags |= 0x400; actor->motionFlags &= ~0x200; }
        else actor->motionFlags &= ~0x400;
        bActorLoadMovementParameters(actorTask); bActorDispatchHitReactionCommands(actorTask); bActorSetConditionalActionDelay(actorTask, 0, lbl_8030A10C.sharedCommands);
        actor->actionPhase = 3;
    case 3:
        actor->motionFlags &= ~0x80000;
        if (actor->actionDelay == 0) {
            bSoundPlayHitReactionSequence(actorTask); actor->actionPhase = 1;
            if (actor->motionFlags & 0x800) actor->actionPhase = 11;
            else if (bActorTestStatusFlags((u8)actor->slotId, 0x10)) actor->actionPhase = 4;
            else if (actor->actionFlags & 0x20) {
                actor->actionPhase = 4;
                if (bActorUsesStatusReactionOverride(actorTask)) bCommandDispatchActionRanges(actorTask, 30, 0x29, lbl_8030A10C.reactionCommands, lbl_8030A10C.reactionCommandNodes);
            } else if (actor->actionFlags & 0x40) {
                bActorPlayMotionByAction(actorTask, 12, -1);
                if (bTextureListHasVariants(work->textureVariants)) bCommandDispatchActionRanges(actorTask, 12, -1, ((bActorAnimationWork *)actorTask->unk24)->resource->commands, actor->commandNodes);
            } else if (actor->motionFlags & 0x4000000) {
                bActorPlayMotionByAction(actorTask, 11, -1);
                if (bTextureListHasVariants(work->textureVariants)) bCommandDispatchActionRanges(actorTask, 11, -1, ((bActorAnimationWork *)actorTask->unk24)->resource->commands, actor->commandNodes);
            } else {
                actor->motionFlags |= 0x80000; bActorPlayCurrentDescriptorMotion(actorTask); actor->motionFlags &= ~0x80000;
                if (bTextureListHasVariants(work->textureVariants) || bActorResolveBaseModelId(actor->modelId) == 0xE9) {
                    if (actor->actionKind == 11) bCommandDispatchActionRanges(actorTask, 11, -1, ((bActorAnimationWork *)actorTask->unk24)->resource->commands, actor->commandNodes);
                    else bCommandDispatchActionRanges(actorTask, 32, -1, ((bActorAnimationWork *)actorTask->unk24)->resource->commands, actor->commandNodes);
                }
                actor->secondaryDescriptorIndex = actor->descriptorIndex;
            }
            actor->actionDelay = 0; bActorSetConditionalActionDelay(actorTask, 1, lbl_8030A10C.sharedCommands); bActorDispatchPendingActionFeedback(actorTask);
        } else actor->actionDelay--;
        break;
    case 1:
        actor->motionFlags &= ~0x80000; savedDescriptorIndex = actor->descriptorIndex; actor->descriptorIndex = actor->secondaryDescriptorIndex;
        status = bActorPollActionCompletion(actorTask); actor->descriptorIndex = savedDescriptorIndex;
        if (actor->motionFlags & 0x20000) { if (status != 0) actor->actionPhase = 8; break; }
        switch (status) {
        case 2:
            bActorResolveMotionTransition(actorTask, 2, &index, -1); actor->motionFlags &= ~0x80000;
            bActorPlayMotionByAction(actorTask, 2, -1); actor->motionFlags |= 0x80000; actor->actionPhase = 4; break;
        case 1: actor->actionPhase = 9; break;
        }
        break;
    case 9:
        if (bActorResolveMotionTransition(actorTask, 2, &index, -1)) { bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 10; }
        else actor->actionPhase = 11;
        break;
    case 10:
        if (bActorPollMotionBlendComplete(actorTask)) {
            actor->motionFlags &= ~0x80000; bActorPlayMotionByAction(actorTask, 2, -1);
            actor->motionFlags |= 0x80000; actor->actionPhase = 2;
        }
        break;
    case 4:
        if (actor->actionDelay == 0) actor->actionPhase = 2;
        else actor->actionDelay--;
        break;
    case 2:
        if (bActorIsLinkedActionComplete(actor)) {
            if (!(actor->actionFlags & 0x40000000)) {
                bActorRecordCompletedAction(actor);
                if (actor->motionFlags & 0x4000000) { actor->motionFlags |= 1; lbl_80347378 |= UNK80017_BIT(actor->slotId); }
            }
            actor->actionComplete = 1; bActorClearHitReactionFlags(actorTask); actor->actionPhase = 6;
        }
        break;
    case 8: case 11:
        if (bActorIsLinkedActionComplete(actor)) {
            if (!(actor->actionFlags & 0x40000000)) {
                bActorRecordCompletedAction(actor);
                if (actor->motionFlags & 0x4000000) { lbl_80347378 |= UNK80017_BIT(actor->slotId); actor->motionFlags |= 1; }
            }
            actor->actionComplete = 1; bActorClearHitReactionFlags(actorTask); actor->actionPhase = 5;
        }
        break;
    }
    switch (actor->actionPhase) {
    default:
        if (actor->descriptorIndex != actor->secondaryDescriptorIndex) bActorDrawAndStepMotion(actorTask, actor->secondaryDescriptorIndex, 0, 0, actor->modelId);
        else bActorDrawAndStepMotion(actorTask, actor->descriptorIndex, 0, 0, actor->modelId);
        break;
    case 2: case 4: case 6: bActorDrawAndStepMotion(actorTask, actor->secondaryDescriptorIndex, 0, 0, actor->modelId); break;
    }
    switch (actor->actionPhase) {
    default: actor->motionFlags |= 0x80000; break;
    case 5: case 6: actor->motionFlags &= ~0x80000; break;
    }
}

const struct { f32 v; } bActorAppearAlphaStep = { 0.05f };

/* NON_MATCHING: bActorAppearTask - Inline-coordinate, local-order and final-switch probes retain different address/FP registers; all setup failures, early returns and same-call fade fallthroughs were reviewed. */
void bActorAppearTask(UnkTask *actorTask)
{
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    void *data = work->resource->commands;
    s16 result, index;
    s8 historyIndex, status;
    switch (actor->actionPhase) {
    case 7:
        if (!(lbl_8030A10C.flags & 0x40000)) actor->actionPhase = 3;
        return;
    case 1:
        if (lbl_8030A10C.flags & 0x400000) return;
        actor->motionFlags |= 0x20;
        if (bSoundPrepareActorActionAudio(actorTask, 30, 0, -1, -1) == 1) {
            actor->actionPhase = 2; lbl_8030A10C.flags |= 0x800000;
        } else { actor->actionPhase = 3; actor->motionFlags &= ~0x20; }
        return;
    case 2:
        if (bSoundPollActorAudioReady(actorTask) == 1) actor->actionPhase = 3;
        return;
    case 0:
        bActorApplyInitialDescriptorDrawFlags(actorTask); actor->commandNodes = bCommandBuildRangeList(data);
        if (bCommandHasMatchingEntry(data, 30, 0, 0x57, 3, 2, actor->commandNodes)) actor->renderParameters.alphaDelta = bActorHiddenAlpha.v;
        if (bCommandHasMatchingEntry(data, 30, 0, 0x3B, 3, 2, actor->commandNodes)) {
            lbl_8030A10C.flags |= 0x400000; actor->actionPhase = 1; return;
        }
        if (bCommandHasMatchingEntry(data, 30, 0, 0x58, 3, 2, actor->commandNodes)) {
            lbl_8030A10C.flags |= 0x40000; actor->actionPhase = 7; return;
        }
        actor->actionPhase = 3;
    case 3:
        bActorGetSlotPositionXZ(actor->actionTask, &work->position.x, &work->position.z);
        vecCopy(&work->position, &actor->homePosition);
        for (historyIndex = 0; historyIndex < 10; historyIndex++) actor->actionHistory[historyIndex] = -1;
        if (actor->actionTask != 0) work->angles[1] = *(s32 *)(lbl_803097F0 + actor->slotId * 16 + 0x24);
        bActorPlayCurrentDescriptorMotion(actorTask);
        if (bActorModelFileNameToPartyIndex(((bActorAnimationWork *)actorTask->unk24)->resource->fileName) < 0) {
            bCommandDispatchActionRanges(actorTask, 1, -1, data, actor->commandNodes);
            result = bCommandDispatchActionRanges(actorTask, 30, 0, data, actor->commandNodes);
        } else {
            result = 0;
            if (actor->commandNodes != 0) bCommandDispatchActionRanges(actorTask, 1, -1, data, actor->commandNodes);
            else bCommandDispatchRangeForAction(actorTask, 1, -1, data, 0, 1);
        }
        bActorLoadMovementParameters(actorTask);
        if (bStatusPanelExists(actor->slotId) == 0) bStatusPanelCreate(actor->slotId);
        bStatusPanelHide(actor->slotId); actor->motionFlags |= 0x10000000;
        if (lbl_80347394 != 0) { actor->actionPhase = 6; break; }
        if (result == 0) {
            bActorPlayMotionByAction(actorTask, 2, -1); actor->actionPhase = 5;
            actor->motionFlags |= 0x80000000; actor->renderParameters.alphaDelta = bActorHiddenAlpha.v;
        } else {
            actor->motionFlags |= 0x10000000; actor->actionPhase = 6;
            actor->motionFlags |= 0x80000000; actor->renderParameters.alphaDelta = bActorAnimationZero.v;
            if (bCommandHasMatchingEntry(data, 30, 0, 0x57, 3, 2, actor->commandNodes)) actor->renderParameters.alphaDelta = bActorHiddenAlpha.v;
            lbl_8030A10C.flags |= 0x800000; actor->actionFlags |= 0x10;
        }
        actor->unk1F0 = bActorGetWeaponModelVariant((u8)actor->slotId); actor->unk1F1 = bActorGetWeaponElement((u8)actor->slotId);
    case 5:
        actor->renderParameters.alphaDelta += bActorAppearAlphaStep.v;
        if (actor->renderParameters.alphaDelta >= bActorAnimationZero.v) {
            actor->renderParameters.alphaDelta = bActorAnimationZero.v; actor->motionFlags &= 0x7FFFFFFF;
            status = bActorResolveMotionTransition(actorTask, 1, &index, -1);
            switch (status) {
            case 2: bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 4; goto draw;
            case 0: break;
            default: bActorPlayCurrentDescriptorMotion(actorTask); break;
            }
            actor->actionPhase = 6;
        }
        break;
    case 4:
        if (bActorPollMotionBlendComplete(actorTask)) { bActorPlayCurrentDescriptorMotion(actorTask); actor->actionPhase = 6; }
        break;
    case 6:
        if (actor->motionComplete) {
            if (actor->actionFlags & 0x10) { lbl_8030A10C.flags &= ~0x800000; actor->actionFlags &= ~0x10; }
            actor->actionComplete = 1; actor->flags |= 0x8000000;
        }
        break;
    case 8: break;
    }
draw:
    bActorFaceOriginIfRequested(actorTask);
    switch (actor->actionPhase) {
    case 5: bActorDrawAndStepMotion(actorTask, actor->secondaryDescriptorIndex, 0, 0, actor->modelId); break;
    default: bActorDrawAndStepMotion(actorTask, actor->descriptorIndex, 0, 0, actor->modelId); break;
    }
}

void bActorExecuteActionTask(UnkTask *actorTask)
{
    bActorAnimationWork *work = actorTask->unk24;
    bActorAnimationState *actor = work->actor;
    s32 flag = bActorIsSelectedForAction(actor->slotId, actorTask);
    s8 status;
    s16 index;
    switch (actor->actionPhase) {
    case 16:
        if (bAreResourceRequestsLoaded() == 0) break;
        if (bSoundPrepareActorActionAudio(actorTask, actor->effectActionKind, actor->effectActionSubtype, actor->effectOriginalKind, actor->effectOriginalSubtype) != -1) actor->actionPhase = 2;
        else { actor->audioWaitFrames++; if (actor->audioWaitFrames > 90) actor->actionPhase = 2; }
        break;
    case 0:
        actor->actionFlags &= ~0x10; actor->motionFlags &= 0xEFFFFFBF; actor->motionFlags &= ~0x10;
        actor->actionPhase = 1;
    case 1:
        if (flag != 0 && lbl_8030A10C.loaderTask == 0) {
            if (bAreResourceRequestsLoaded()) {
                if (bEffectTryPreloadTargetResources(actorTask)) actor->actionPhase = 16;
                else if (bSoundPrepareActorActionAudio(actorTask, actor->effectActionKind, actor->effectActionSubtype, actor->effectOriginalKind, actor->effectOriginalSubtype) != -1) actor->actionPhase = 2;
                else { actor->audioWaitFrames++; if (actor->audioWaitFrames > 90) actor->actionPhase = 2; }
                if (fn_80014CC0(actorTask) && actor->actionPhase == 2) {
                    sndStopHandle(1); lbl_80347364 = sndQueueMusicSequence(0, 1, 18);
                }
            }
        } else {
            if (bIsResourceLoadGateOpen() == 0) break;
            actor->actionPhase = 2;
        }
        if (lbl_80347394 != 0) flag = 0;
        else {
            switch (actor->actionKind) { case 7: case 2: flag = 0; break; default: flag = 1; break; }
        }
        if (flag != 0) break;
    case 2:
        actor->audioWaitFrames = 0;
        if (bSoundPollActorAudioReady(actorTask) == 0) break;
        actor->actionPhase = 3;
    case 3:
        if (actor->motionFlags & 0x2000000) break;
        bActorLoadMovementParameters(actorTask);
        if (actor->motionFlags & 0x800) flag = 1;
        else if (bActorTestStatusFlags((u8)actor->slotId, 0x400) && (actor->actionFlags & 8)) flag = 2;
        else flag = 0;
        if ((s8)flag != 0) actor->actionPhase = 8;
        else if (beginTurnTowardTarget(actorTask)) {
            bActorSelectTextureVariant(actorTask, 0); status = bActorResolveMotionTransition(actorTask, 3, &index, -1);
            switch (status) {
            case 2: bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 5; break;
            case 1: bActorPlayMotionByAction(actorTask, 3, -1);
            default: actor->actionPhase = 4; break;
            }
            actor->motionFlags |= 0x400; actor->motionFlags &= ~0x200;
        } else {
            actor->motionFlags &= ~0x400;
            status = bActorResolveMotionTransition(actorTask, actor->actionKind, &index, actor->actionSubtype);
            switch (status) {
            case 2: bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 6; break;
            case 1: default: bActorPlayCurrentDescriptorMotion(actorTask);
            case 0:
                actor->actionPhase = 8;
                break;
            }
        }
        if (actor->actionPhase != 3) actor->motionFlags |= 0x40;
        break;
    case 5:
        if (bActorPollMotionBlendComplete(actorTask)) { bActorPlayMotionByAction(actorTask, 3, -1); actor->actionPhase = 4; }
        break;
    case 4:
        if (stepFloatToLimit(&actor->turnCurrentDegrees, actor->turnTargetDegrees, actor->turnStepDegrees)) {
            work->angles[1] = (s32)(bActorAnimationDegreesToAngleUnits.v * actor->turnTargetDegrees);
            status = bActorResolveMotionTransition(actorTask, actor->actionKind, &index, actor->actionSubtype);
            switch (status) {
            case 2: bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 6; goto draw;
            case 1: bActorPlayCurrentDescriptorMotion(actorTask); break;
            }
            actor->actionPhase = 8;
        } else work->angles[1] = (s32)(bActorAnimationDegreesToAngleUnits.v * actor->turnCurrentDegrees);
        break;
    case 6:
        if (bActorPollMotionBlendComplete(actorTask)) { bActorPlayCurrentDescriptorMotion(actorTask); actor->actionPhase = 8; }
        break;
    case 8:
        actor->actionDelay = bActorFindActionStartDelay(actorTask, ((bActorAnimationWork *)actorTask->unk24)->resource->commands);
        actor->actionPhase = 9;
    case 9:
        if (actor->actionDelay != 0) { actor->actionDelay--; break; }
        actor->actionPhase = 10;
    case 10:
        actor->motionFlags |= 0x10000000; actor->actionPhase = 11;
        bActorDispatchActionEffects(actorTask); bActorSelectTextureVariant(actorTask, -1);
        if (bActorUsesStatusReactionOverride(actorTask)) break;
    case 11:
        status = bActorPollActionCompletion(actorTask);
        if (actor->motionFlags & 0x800) flag = 1;
        else if (bActorTestStatusFlags((u8)actor->slotId, 0x400) && (actor->actionFlags & 8)) flag = 2;
        else flag = 0;
        if ((s8)flag != 0 && status == 2) status = 1;
        switch (status) {
        case 2:
            if (actor->motionFlags & 0x40000) actor->actionPhase = 17;
            else if (bCameraGetBattlePhaseMode() != 5) {
                status = bActorResolveMotionTransition(actorTask, 2, &index, -1);
                switch (status) {
                case 1: case 2: bActorPlayMotionByAction(actorTask, 2, -1); actor->actionPhase = 12; break;
                default: actor->actionPhase = 17; break;
                }
            } else actor->actionPhase = 17;
            break;
        case 1: actor->actionPhase = 17; break;
        }
        break;
    case 12: case 17:
        if (!(actor->actionFlags & 0x80000)) bActorApplyOriginalAction(actorTask);
        else actor->actionFlags &= ~0x80000;
        if (!(actor->actionFlags & 0x40000)) {
            if (!(actor->actionFlags & 0x40000000)) { bActorRecordCompletedAction(actor); actor->motionFlags |= 0x10; }
            else actor->motionFlags |= 0x10;
            if (bCameraGetBattlePhaseMode() != 5) {
                actor->actionComplete = 1;
                if (fn_8001EB6C(actor)) {
                    if (actor->actionPhase == 12) actor->actionPhase = 14;
                    else actor->actionPhase = 15;
                } else actor->actionPhase = 13;
            } else actor->actionPhase = 13;
        } else { actor->actionFlags |= 0x10; actor->actionPhase = 15; }
        bSoundStartActorSharedMotionStream(actorTask);
        if (actor->actionPhase != 15) break;
    case 15:
        if (bActorResolveMotionTransition(actorTask, 2, &index, -1)) { bActorStartDescriptorMotion(actorTask, index); actor->actionPhase = 7; }
        else actor->actionPhase = 14;
        break;
    case 7:
        if (bActorPollMotionBlendComplete(actorTask)) { bActorPlayMotionByAction(actorTask, 2, -1); actor->actionPhase = 14; }
        break;
    case 13: case 14:
        actor->actionFlags |= 0x20000;
        if (actor->flags & 0x100000) { actor->flags &= ~0x100000; actor->actionPhase = 11; }
        break;
    }
draw:
    switch (actor->actionPhase) { case 11: bActorFaceOriginIfRequested(actorTask); break; }
    switch (actor->actionPhase) {
    case 1: bActorDrawAndStepMotion(actorTask, actor->previousDescriptorIndex, 0, 0, actor->modelId); break;
    default:
        if (actor->actionFlags & 1) bActorDrawAndStepMotion(actorTask, actor->secondaryDescriptorIndex, 0, 0, actor->modelId);
        else bActorDrawAndStepMotion(actorTask, actor->descriptorIndex, 0, 0, actor->modelId);
        break;
    case 4: case 12: case 14: bActorDrawAndStepMotion(actorTask, actor->secondaryDescriptorIndex, 0, 0, actor->modelId); break;
    }
}
