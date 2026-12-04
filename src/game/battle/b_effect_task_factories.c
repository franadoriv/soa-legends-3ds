#include "game/battle/b_effect_task_factories.h"
#include "game/model/mld_model_instance_by_id.h"

extern UnkTask *lbl_803475A8;
extern bEffectContextView lbl_8030A10C;
extern s32 bActorMatchesActionCondition(bEffectRequestView *, void *);
extern void debugPrintf(char *, ...);
extern s32 memAllocFilled(void **, u32, u8);

extern void bEffectTargetSpriteEmitterTask(UnkTask *);
extern void bEffectSmokeBurstTask(UnkTask *);
extern void bEffectPutModelTask(UnkTask *);
extern void bEffectWavyRibbonTask(UnkTask *);
extern void bEffectTexturedQuadTask(UnkTask *);
extern void bEffectActorColorEnvelopeTask(UnkTask *);
extern void bEffectOverrideActorTexturesTask(UnkTask *);
extern void bEffectExpandingHitTask(UnkTask *);
extern void bEffectMotionCameraTask(UnkTask *);
extern void bEffectStageLightTask(UnkTask *);
extern void bEffectPointLightTask(UnkTask *);
extern void bEffectActorFadeTask(UnkTask *);
extern void bEffectActorArrangementTask(UnkTask *);
extern void bEffectStageFogTask(UnkTask *);
extern void bEffectDispatchTargetActionsTask(UnkTask *);
extern void bCameraSystemTask(UnkTask *);
extern void bEffectRangeHitTask(UnkTask *);
extern void bEffectTimedTargetActionSubtypeTask(UnkTask *);
extern void bEffectTimedTargetActionTask(UnkTask *);
extern void bEffectTemporaryActorOffsetTask(UnkTask *);
extern void bEffectRangeFadeTask(UnkTask *);
extern void bEffectSoundSequenceTask(UnkTask *);
extern void bEffectNoOpTask(UnkTask *);
extern void bEffectParticleFieldTask(UnkTask *);
extern void bEffectExpandingWedgeHitTask(UnkTask *);
extern void bEffectStatusPanelControlTask(UnkTask *);
extern void bEffectTargetMatrixBindTask(UnkTask *);
extern void bEffectTargetScaleBounceTask(UnkTask *);
extern void bEffectStaggeredAreaMotionTask(UnkTask *);
extern void bEffectSameSideOriginArrangementTask(UnkTask *);
extern void bEffectSmokeSpriteEmitterTask(UnkTask *);
extern void bEffectCallActorTask(UnkTask *);
extern void bEffectPlacedModelOrSpriteTask(UnkTask *);
extern void bEffectActorNodeUvScrollTask(UnkTask *);
extern void bEffectActorIdMotionBindTask(UnkTask *);
extern void bEffectActorMaterialAlphaTask(UnkTask *);
extern void bEffectTargetMotionBindTask(UnkTask *);
extern void bEffectDampedCameraShakeTask(UnkTask *);
extern void bEffectIdleMotionOverrideTask(UnkTask *);
extern void bEffectRandomActorPlacementTask(UnkTask *);
extern void bEffectPreparedActorStreamTask(UnkTask *);
extern void bEffectArrangeActorsInRingTask(UnkTask *);
extern void fn_8005CBA4(UnkTask *);
extern void bEffectTimedScreenFadeTask(UnkTask *);
extern void bCameraTimedRequestShotTask(UnkTask *);
extern void bEffectActorDrawOverrideTask(UnkTask *);
extern void bEffectScreenCaptureTransformTask(UnkTask *);
extern void bEffectRumbleTask(UnkTask *);
extern void bEffectHighShadowTask(UnkTask *);
extern void bEffectTimedModelOrSpriteTask(UnkTask *);
extern void bEffectActorGeometryOverrideTask(UnkTask *);
extern void bEffectStageLightSequenceTask(UnkTask *);
extern void bEffectArrangeActorsInOriginRingTask(UnkTask *);
extern void bEffectActorNodeTransparencyTask(UnkTask *);
extern void bCrewActionTask(UnkTask *);

extern void *memset(void *, s32, u32);
extern s32 bActorGetItemModelTemplate(UnkTask *, s32, bActorModelTemplate **);
extern s8 bActorGetWeaponModelVariant(u8);
extern void bEffectLinkedVisualAlphaAndCopiesTask(UnkTask *);
extern void bEffectTargetModelEmitterTask(UnkTask *);
extern void bEffectFadeModelTask(UnkTask *);
extern void bEffectSetCommandTask(UnkTask *);
extern void bEffectSparkEmitterTask(UnkTask *);
extern void bEffectMoveModelTask(UnkTask *);
extern void bEffectPutModelExTask(UnkTask *);
extern void bEffectScrollingOverlayTask(UnkTask *);
extern void bEffectScreenOverlayTask(UnkTask *);
extern void bEffectSceneFadeSequenceTask(UnkTask *);
extern void texAnimTaskUpdate(UnkTask *);
extern void bEffectOrbitingVisualTask(UnkTask *);
extern void bEffectActorAlphaTask(UnkTask *);
extern void bEffectSweptHitProbeTask(UnkTask *);
extern void bEffectActorFlagWindowTask(UnkTask *);
extern void trailRibbonTaskUpdate(UnkTask *);
extern void bEffectHandModelTask(UnkTask *);
extern void bEffectActorShadowTask(UnkTask *);
extern void bEffectActorFadeOutTask(UnkTask *);
extern void bEffectFreeAuxWorkTask(UnkTask *);
extern void bEffectScreenCaptureTask(UnkTask *);
extern void bEffectActorTextureCopyFadeTask(UnkTask *);
extern void bEffectScreenBlurTask(UnkTask *);
extern void bEffectResourceMotionPauseTask(UnkTask *);

extern void bEffectUpSmokeParticleTask(UnkTask *);
extern void bEffectUpCircleTask(UnkTask *);
extern void bEffectUpCircleExTask(UnkTask *);
extern void bEffectSmokeRingTask(UnkTask *);
extern void bEffectActorModelCopyTask(UnkTask *);
extern void bEffectItemModelTask(UnkTask *);
extern void bEffectDriftingSpriteParticleTask(UnkTask *);
extern s32 rand(void);
extern s32 bParseResourceFileName(char *, s32 *);

typedef struct bEffectFactoryText {
    char alignmentError[24], itemNameFormat[16], alternateItemNameFormat[16];
} bEffectFactoryText;

typedef struct mldFilePrefixTable { s8 characters[4]; } mldFilePrefixTable;
const mldFilePrefixTable mldModelFilePrefixes = { "ABG" };

const char bEffectTaskCreateError[] = "Error: tasSetTask";
const bEffectFactoryText bEffectTaskFactoryStrings = {
    "Error: tasSetTask align", "E99%02d%02d0", "E99%02d%02d1"
};
const char mldModelFileNameFormat[12] = "M%c%03d.MLD";
/* [V] The final format occupies18 bytes followed by six zero padding bytes. */
const char mldEffectFileNameFormat[24] = "E%02d%03d%02d.MLD";

extern bEffectActionSnapshot *lbl_803472EC;
extern UnkTask *lbl_80309E24[];
extern bEffectBattleControlView lbl_80309EC8;
extern bEffectFlagStateView lbl_80309E5C;
extern bEffectStateRootView lbl_80311A60;
extern s32 lbl_80347508, lbl_8034733C;
extern f32 lbl_80347510;
extern s32 bActorTestStatusFlags(s32, u32);
extern s32 bActorIsSelectedForAction(s16);
extern bEffectSceneControlCopy *bSceneControlGetParams(s16);
extern void vecCopy(bActorVector *, bActorVector *);
extern void copyAngles(bActorAngles *, bActorAngles *);
extern void memFree(void *);
extern void fadeCreateTask(void), fadeRequestTaskStop(void);
extern void fadeStartOut(f32), fadeStartIn(f32);
extern void bHudRequestSpiritDisplaySnap(void), bHudUpdateSpiritDisplay(void);
extern s32 bHudUpdateSpiritGaugeDisplayMode(void), bIsPresentationWorkIdle(void);
extern void drawColorRect(s16, s16, s16, s16, u32, f32, f32);
extern void bStageSetCameraFadeDisabled(s32);
extern s32 sprintf(char *, const char *, ...);

static inline UnkTask *create_task(UnkTaskCallback callback)
{
    UnkTask *child = taskCreateAfterCurrent(lbl_803475A8, callback);
    if (child == 0) {
        debugPrintf((char *)bEffectTaskCreateError);
    }
    if ((u32)child & 31) {
        debugPrintf((char *)bEffectTaskFactoryStrings.alignmentError);
    }
    return child;
}

static inline UnkTask *create_counted_task(UnkTaskCallback callback)
{
    UnkTask *child = create_task(callback);
    lbl_8030A10C.activeTaskCount++;
    return child;
}

static inline void clear_capture_flags(void)
{
    lbl_8030A10C.restoreFrame = 0;
    lbl_8030A10C.restoreFlags &= ~0x80;
    lbl_8030A10C.restoreFlags &= ~0x40;
    lbl_8030A10C.restoreFlags &= ~0x20;
    lbl_8030A10C.restoreFlags &= ~0x10;
}

/* NON_MATCHING: bEffectBeginActionSnapshot - Four source forms retain the full capture path; roster stride registers, copy-tail temporary and one pointer move differ. */
void bEffectBeginActionSnapshot(UnkTask *task)
{
    UnkTask **roster;
    s16 actorIndex;
    bEffectActorView *actor = ((bEffectActorWorkView *)task->unk24)->actor;
    UnkTask *child;
    bEffectActionRestoreWork *work;

    if (bActorTestStatusFlags((u8)actor->slotId, 0x00400000)) {
        clear_capture_flags();
    } else if (actor->actionKind == 24) {
        switch (actor->actionSubtype) {
        case 36:
        case 37:
        case 38:
        case 39:
        case 40:
        case 41:
        case 42:
        case 43:
        case 44:
        case 45:
        case 46:
        case 47:
        case 48:
        case 49:
        case 50:
        case 51:
        case 52:
        case 53:
        case 54:
        case 55:
        case 56:
        case 57:
        case 58:
        case 59:

        clear_capture_flags();
        child = taskCreateAfterCurrent(lbl_803475A8, bEffectActionRestoreTask);
        memAllocFilled(&child->unk24, 12, 0);
        work = child->unk24;
        work->owner = task;
        if (lbl_803472EC != 0) {
            memFree(lbl_803472EC);
        }
        memAllocFilled((void **)&lbl_803472EC, 0x184, 0);
        lbl_803472EC->sceneControl = *bSceneControlGetParams(0);
        roster = lbl_80309E24;
        for (actorIndex = 0; actorIndex < 12; roster++, actorIndex++) {
            if (*roster != 0) {
                actor = ((bEffectActorWorkView *)(*roster)->unk24)->actor;
                vecCopy(&actor->gridPosition, &lbl_803472EC->positions[actorIndex]);
                copyAngles(&actor->angles, &lbl_803472EC->angles[actorIndex]);
            }
        }
        break;
        default:
            break;
        }
    }
}

/* NON_MATCHING: bEffectActionRestoreTask - Four forms retain all eight states and branch destinations; two volatile registers differ and a dead second argument load is omitted. */
void bEffectActionRestoreTask(UnkTask *task)
{
    bEffectActionRestoreWork *work = task->unk24;
    UnkTask *owner = work->owner;
    bEffectActorView *actor = ((bEffectActorWorkView *)owner->unk24)->actor;

    switch (task->unk19[0]) {
    case 0:
        if (work->frame >= 5) {
            task->unk19[0] = 1;
        }
        break;
    case 1:
        if ((lbl_80311A60.state->flags & 0x1000) || work->frame == lbl_8030A10C.restoreTriggerFrame) {
            lbl_8030A10C.restoreFlags |= 0x80;
            lbl_8030A10C.restoreFrame = work->frame;
            task->unk19[0] = 2;
        } else {
            if (bActorIsSelectedForAction(actor->slotId) && !(lbl_8030A10C.restoreFlags & 0x10)) {
                if (!(actor->motionFrame > 2.0f * (((f32)actor->motion->frameCount - 1.0f) / 3.0f))) {
                    break;
                }
            }
            task->unk19[0] = 7;
        }
        break;
    case 2:
        if (lbl_8030A10C.restoreFlags & 0x10) {
            lbl_8030A10C.restoreFlags &= ~0x80;
            lbl_8030A10C.restoreFlags &= ~0x40;
            lbl_8030A10C.restoreFlags &= ~0x20;
            lbl_8030A10C.restoreFlags &= ~0x10;
            lbl_8030A10C.restoreFrame = 0;
            task->unk19[0] = 7;
        } else {
            task->unk19[0] = 3;
            fadeCreateTask();
            fadeStartOut(10.0f);
            lbl_80347508 = 1;
            lbl_80347510 = 0.0f;
        }
        break;
    case 3:
        if (work->delay > 10) {
            if (lbl_80347508 == 0) {
                work->delay = 0;
                task->unk19[0] = 4;
                lbl_8030A10C.restoreFlags |= 0x40;
                actor->motionFrame = (f32)actor->motion->frameCount - 1.0f;
                bHudRequestSpiritDisplaySnap();
                switch (bHudUpdateSpiritGaugeDisplayMode()) {
                case 3:
                    bHudUpdateSpiritDisplay();
                    break;
                default:
                    break;
                }
            }
        } else {
            work->delay++;
        }
        break;
    case 4:
        if (work->delay > 3) {
            bEffectRestoreActionSnapshot();
            task->unk19[0] = 5;
            lbl_80309EC8.flags |= 0x20000000;
            fadeStartIn(20.0f);
            lbl_80347508 = 1;
        } else {
            work->delay++;
        }
        drawColorRect(0, 0, 80, 4, 255, 8.0f, -1.0f);
        break;
    case 5:
        if (lbl_80347508 == 0) {
            fadeRequestTaskStop();
            lbl_8030A10C.restoreFlags |= 0x20;
            task->unk19[0] = 6;
        }
        break;
    case 6:
        if (bIsPresentationWorkIdle() && lbl_8034733C != 4) {
            lbl_80309EC8.flags &= ~0x20000000;
            if (bActorIsSelectedForAction(actor->slotId) && (lbl_8030A10C.restoreFlags & 0x80) &&
                lbl_8034733C != 3 && lbl_8034733C != 7 && lbl_8034733C != 1) {
                break;
            }
            task->unk19[0] = 7;
            clear_capture_flags();
        }
        break;
    case 7:
        task->unk18 |= 0x40;
        return;
    }
    work->frame++;
}

/* NON_MATCHING: bEffectRestoreActionSnapshot - One bounded permuter run and three compiled probes retain the complete restore and cached roster task; copy-tail registers and one roster-pointer move still differ. */
void bEffectRestoreActionSnapshot(void)
{
    UnkTask *member;
    UnkTask **roster;
    s16 actorIndex;
    bEffectActorView *actor;
    bEffectActorWorkView *work;

    bEffectSceneControlCopy *sceneControl;

    sceneControl = bSceneControlGetParams(0);
    *sceneControl = lbl_803472EC->sceneControl;
    roster = lbl_80309E24;
    for (actorIndex = 0; actorIndex < 12; roster++, actorIndex++) {
        member = *roster;
        if (member != 0) {
            actor = ((bEffectActorWorkView *)member->unk24)->actor;
            actor->motionFlags &= ~0x80000000;
            actor->unk164 = 0.0f;
            actor->unk208 = 0.0f;
            actor->unk194 = 0;
            if (actor->motionFlags & 0x40000080) {
                work = member->unk24;
                vecCopy(&lbl_803472EC->positions[actorIndex], &work->modelTemplate.position);
                copyAngles(&lbl_803472EC->angles[actorIndex], &work->modelTemplate.angles);
                actor->motionFlags &= ~0x40000080;
            }
        }
    }
    lbl_8030A10C.flags &= ~0x80000;
}

s32 bEffectCheckRestoreAbort(bEffectRequestView *request, u8 *state)
{
    if ((request->controlFlags & 0x2000) && (lbl_8030A10C.restoreFlags & 0x40) && (s32)*state != 250) {
        *state = 249;
        return 1;
    }
    return 0;
}

void bEffectResetStageFade(void)
{
    lbl_80309E5C.alternateFadeStep = 0.0f;
    lbl_80309E5C.flags &= ~0x20000000;
    lbl_80309E5C.flags &= ~0x10000000;
    lbl_80309E5C.flags &= ~0x80000000;
    lbl_80309E5C.flags &= ~0x40000000;
    lbl_80309E5C.fadeStep = 0.0f;
    bStageSetCameraFadeDisabled(0);
}

s32 bEffectStartReviveStop(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerFirstRequestWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(fn_8005CBA4);
        memAllocFilled(&child->unk24, 0xC, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    }
    return 1;
}

s32 bEffectStartAllFadeOut(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerFirstRequestWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectTimedScreenFadeTask);
        memAllocFilled(&child->unk24, 0xC, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    }
    return 1;
}

s32 bEffectStartSystemCamera2(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectSystemCamera2Work *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bCameraTimedRequestShotTask);
        memAllocFilled(&child->unk24, 0xB8, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    }
    return 1;
}

s32 bEffectStartExternalActor(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork24 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectActorDrawOverrideTask);
        memAllocFilled(&child->unk24, 0x24, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    }
    return 1;
}

s32 bEffectStartScreenEffect(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork40 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectScreenCaptureTransformTask);
        memAllocFilled(&child->unk24, 0x40, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    }
    return 1;
}

s32 bEffectStartHighShadow(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectHighShadowWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectHighShadowTask);
        memAllocFilled(&child->unk24, 0x3C, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartPutModelMinus(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectPutModelMinusWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectTimedModelOrSpriteTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x70, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartDuplicateMotion(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectDuplicateMotionWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectActorGeometryOverrideTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x18, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartStageLight2(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectStageLight2Work *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectStageLightSequenceTask);
        memAllocFilled(&child->unk24, 0xF4, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartMagicArrangement2(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectMagicArrangement2Work *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectArrangeActorsInOriginRingTask);
        memAllocFilled(&child->unk24, 0xA8, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartCrewAction(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectCrewActionWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bCrewActionTask);
        memAllocFilled(&child->unk24, 0x38, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartPartsSwitch(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork14 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectActorNodeTransparencyTask);
        memAllocFilled(&child->unk24, 0x14, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartCombinedActorArrangement(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectCombinedActorArrangementWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectSameSideOriginArrangementTask);
        memAllocFilled(&child->unk24, 0x50, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartUpSmokeDx(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectUpSmokeDxWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectSmokeSpriteEmitterTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x14, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartCallActor(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork24 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectCallActorTask);
        memAllocFilled(&child->unk24, 0x24, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartPutModelSpecial(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork6C *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectPlacedModelOrSpriteTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x6C, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartActorUv(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork10 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectActorNodeUvScrollTask);
        memAllocFilled(&child->unk24, 0x10, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartMotionBindPlus(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectBoundMotionWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectActorIdMotionBindTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x3C, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartEnvironmentTextureFade(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectEnvironmentTextureFadeWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectActorMaterialAlphaTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartTextureCopyModel(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectTextureCopyModelWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectActorTextureCopyFadeTask);
        memAllocFilled(&child->unk24, 0x64, 0);
        work = child->unk24;
        work->modelTemplate = definition;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartScreenBlur(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectScreenBlurWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        if (request->resourceId != 0) {
            mldLoadModelInstanceById(request->resourceId, &definition);
        }
        child = create_counted_task(bEffectScreenBlurTask);
        memAllocFilled(&child->unk24, 0xB8, 0);
        work = child->unk24;
        if (request->resourceId != 0) {
            work->modelTemplate = definition;
        } else {
            work->modelTemplate.model = 0;
        }
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartMotionPause2(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectMotionPause2Work *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectResourceMotionPauseTask);
        memAllocFilled(&child->unk24, 0x6C, 0);
        work = child->unk24;
        work->modelTemplate = definition;
        work->requestCopy = *(bEffectRequestCopy18 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartMotionBind(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectBoundMotionWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectTargetMotionBindTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x3C, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartCameraEffect(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectCameraEffectWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectDampedCameraShakeTask);
        memAllocFilled(&child->unk24, 0x28, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartRumble(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectRumbleWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectRumbleTask);
        memAllocFilled(&child->unk24, 0x3C, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartSpecialIdle(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork10 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectIdleMotionOverrideTask);
        memAllocFilled(&child->unk24, 0x10, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartDragonMove(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork0C *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectRandomActorPlacementTask);
        memAllocFilled(&child->unk24, 0xC, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartStream(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork0C *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectPreparedActorStreamTask);
        memAllocFilled(&child->unk24, 0xC, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartMagicArrangement(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectMagicArrangementWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectArrangeActorsInRingTask);
        memAllocFilled(&child->unk24, 0x94, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartTextureScreenEx(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectTextureScreenExWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        if (request->resourceId != 0) {
            mldLoadModelInstanceById(request->resourceId, &definition);
        } else {
            memset(&definition, 0, sizeof(definition));
        }
        child = create_counted_task(bEffectScrollingOverlayTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x18, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartOffsetMove(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOffsetMoveWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectTemporaryActorOffsetTask);
        memAllocFilled(&child->unk24, 0x18, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartRangeFade(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork24 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectRangeFadeTask);
        memAllocFilled(&child->unk24, 0x24, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartSoundEffect(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerAt8RequestWork10 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectSoundSequenceTask);
        memAllocFilled(&child->unk24, 0x10, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartDebugFrame(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork0C *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectNoOpTask);
        memAllocFilled(&child->unk24, 0xC, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartScreenZoom(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectScreenZoomWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectFreeAuxWorkTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        memAllocFilled(&resource->work, 0x10, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartParticleSprite(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork30 *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectParticleFieldTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x30, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartConeCollision(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectConeCollisionWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectExpandingWedgeHitTask);
        memAllocFilled(&child->unk24, 0x48, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartScreenCapture(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectScreenCaptureWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectScreenCaptureTask);
        memAllocFilled(&child->unk24, 0x90, 0);
        work = child->unk24;
        work->modelTemplate = definition;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

/* NON_MATCHING: bEffectStartRandomizedUpSmoke - One bounded permuter run and three compiled probes retain the original random calls, float precision and loops; float registers and integer addition scheduling still differ. */
s32 bEffectStartRandomizedUpSmoke(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectResourceWork *resource;
    bEffectRandomizedUpSmokeWork *work;
    s16 particleIndex, repeatIndex, frameJitter;
    u8 selector;
    s32 random;
    f32 xJitter, yJitter, randomFraction, scale, angle;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        for (particleIndex = 0; particleIndex < request->unk146; particleIndex++) {
            if (request->endFrame != 0) {
                frameJitter = rand() % request->endFrame;
            } else {
                frameJitter = 0;
            }
            random = rand();
            xJitter = (f32)random;
            xJitter = 0.000030517578125f * xJitter;
            xJitter = request->unk150 * xJitter;
            random = rand();
            yJitter = (f32)random;
            yJitter = 0.000030517578125f * yJitter;
            yJitter = request->unk154 * yJitter;
            randomFraction = 0.000030517578125f * (f32)rand();
            scale = 0.000030517578125f * (f32)rand();
            angle = 0.000030517578125f * (f32)rand();
            if (scale < 0.8f) {
                scale = 0.8f;
            }
            if (request->unk40 == 8) {
                selector = rand() % 4;
            } else {
                selector = request->unk40;
            }
            angle = 360.0f * angle;
            for (repeatIndex = 0; repeatIndex < request->unk1E; repeatIndex++) {
                child = create_counted_task(bEffectDriftingSpriteParticleTask);
                memAllocFilled(&child->unk24, 0x58, 0);
                resource = child->unk24;
                resource->modelTemplate = definition;
                memAllocFilled(&resource->work, 0x44, 0);
                work = resource->work;
                work->request = request;
                work->owner = owner;
                work->startFrame = request->unk20 * repeatIndex + request->startFrame + frameJitter;
                work->endFrame = request->unk20 * repeatIndex + request->unk18 + frameJitter;
                work->unk8 = request->unk148 + xJitter;
                work->unkC = request->unk14C + yJitter;
                work->unk30 = request->unk158 - request->unk15C;
                if (work->unk30 < 0.0f) {
                    work->unk30 *= -1.0f;
                }
                work->unk30 *= randomFraction;
                if (request->unk158 < request->unk15C) {
                    work->unk30 = work->unk30 + request->unk158;
                } else {
                    work->unk30 = work->unk30 + request->unk15C;
                }
                work->angle = angle;
                work->selector = selector;
                work->scale.x = request->unk34 * scale;
                work->scale.y = request->unk38 * scale;
                work->scale.z = request->unk3C * scale;
            }
        }
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartIconControl(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork0C *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectStatusPanelControlTask);
        memAllocFilled(&child->unk24, 0xC, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartModelBind(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectModelBindWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectTargetMatrixBindTask);
        memAllocFilled(&child->unk24, 0x2C, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartActorPress(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectActorPressWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectTargetScaleBounceTask);
        memAllocFilled(&child->unk24, 0x4C, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartRangePause(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectRangePauseWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectStaggeredAreaMotionTask);
        memAllocFilled(&child->unk24, 0x38, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartThunder(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork40 *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectWavyRibbonTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x40, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartTargetModel(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectTargetModelWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectTargetModelEmitterTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x8C, 0);
        work = resource->work;
        work->requestCopy = *(bEffectRequestCopy7C *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartFadeModel(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectFadeModelWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectFadeModelTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0xAC, 0);
        work = resource->work;
        work->requestCopy = *(bEffectRequestCopy90 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartActorShadow(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectActorShadowWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectActorShadowTask);
        lbl_8030A10C.activeTaskCount--;
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x1C, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartPutModel(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork6C *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectPutModelTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x6C, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartTextureScreen(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectTextureScreenWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        if (request->resourceId != 0) {
            mldLoadModelInstanceById(request->resourceId, &definition);
        } else {
            memset(&definition, 0, sizeof(definition));
        }
        child = create_counted_task(bEffectScreenOverlayTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x1C, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartSetCommand(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectSetCommandWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectSetCommandTask);
        memAllocFilled(&child->unk24, 0x2C, 0);
        work = child->unk24;
        work->requestCopy = *(bEffectRequestCopy1C *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartUpSmoke(bEffectCommandEntryView *entry, UnkTask *owner)
{
    s16 particleIndex;
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectResourceWork *resource;
    bEffectUpSmokeWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        for (particleIndex = 0; particleIndex < request->unk28; particleIndex++) {
            child = create_counted_task(bEffectUpSmokeParticleTask);
            memAllocFilled(&child->unk24, 0x58, 0);
            resource = child->unk24;
            resource->modelTemplate = definition;
            memAllocFilled(&resource->work, 0x6C, 0);
            work = resource->work;
            work->requestCopy = *(bEffectRequestCopy4C *)request;
            work->requestCopy.startFrame += particleIndex * request->unk2A;
            work->requestCopy.endFrame += particleIndex * request->unk2A;
            work->owner = owner;
        }
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartUpSmokeEx(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectUpSmokeExWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectSmokeBurstTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x90, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartUpCircle(bEffectCommandEntryView *entry, UnkTask *owner)
{
    s16 particleIndex;
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectResourceWork *resource;
    bEffectUpCircleWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        for (particleIndex = 0; particleIndex < request->unk28; particleIndex++) {
            child = create_counted_task(bEffectUpCircleTask);
            memAllocFilled(&child->unk24, 0x58, 0);
            resource = child->unk24;
            resource->modelTemplate = definition;
            memAllocFilled(&resource->work, 0x54, 0);
            work = resource->work;
            work->requestCopy = *(bEffectRequestCopy44 *)request;
            work->requestCopy.startFrame += particleIndex * request->unk2A;
            work->requestCopy.endFrame += particleIndex * request->unk2A;
            work->owner = owner;
        }
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartUpCircleEx(bEffectCommandEntryView *entry, UnkTask *owner)
{
    s16 particleIndex;
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectResourceWork *resource;
    bEffectUpCircleExWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        for (particleIndex = 0; particleIndex < request->unk2A; particleIndex++) {
            child = create_counted_task(bEffectUpCircleExTask);
            memAllocFilled(&child->unk24, 0x58, 0);
            resource = child->unk24;
            resource->modelTemplate = definition;
            memAllocFilled(&resource->work, 0x7C, 0);
            work = resource->work;
            work->requestCopy = *(bEffectRequestCopy58 *)request;
            work->requestCopy.startFrame += particleIndex * request->unk2C;
            work->requestCopy.endFrame += particleIndex * request->unk2C;
            work->owner = owner;
        }
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartSmoke(bEffectCommandEntryView *entry, UnkTask *owner)
{
    s16 particleIndex;
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectResourceWork *resource;
    bEffectSmokeWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        for (particleIndex = 0; particleIndex < request->unk2A; particleIndex++) {
            child = create_counted_task(bEffectSmokeRingTask);
            memAllocFilled(&child->unk24, 0x58, 0);
            resource = child->unk24;
            resource->modelTemplate = definition;
            memAllocFilled(&resource->work, 0x184, 0);
            work = resource->work;
            work->requestCopy = *(bEffectRequestCopy15C *)request;
            work->owner = owner;
            work->startFrame = request->startFrame + particleIndex * request->unk2C;
            work->endFrame = request->endFrame + particleIndex * request->unk2C;
        }
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartSpark(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectSparkWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectSparkEmitterTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x18C, 0);
        work = resource->work;
        work->requestCopy = *(bEffectRequestCopy164 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartCopyModel(bEffectCommandEntryView *entry, UnkTask *owner)
{
    s16 frame;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectCopyModelWork *work;
    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        for (frame = request->startFrame; frame < request->endFrame; frame++) {
            if (frame % request->unk4E == 0) {
                child = create_counted_task(bEffectActorModelCopyTask);
                memAllocFilled(&child->unk24, 0x64, 0);
                work = child->unk24;
                work->request = request;
                work->owner = owner;
                work->startFrame = frame;
                work->endFrame = work->startFrame + 1;
            }
        }
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartTextureChange(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectTextureChangeWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectOverrideActorTexturesTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x8, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartPolygonWall(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectPolygonWallWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectTexturedQuadTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x54, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartActorColor(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerAt8RequestWork10 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectActorColorEnvelopeTask);
        memAllocFilled(&child->unk24, 0x10, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectIgnoreFlareWingCommand(void)
{
    return 1;
}

s32 bEffectStartTargetSprite(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectTargetSpriteWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectTargetSpriteEmitterTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x38, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartFaceChange(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectFaceChangeWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        if (request->resourceId != 0) {
            mldLoadModelInstanceById(request->resourceId, &definition);
        }
        child = create_counted_task(texAnimTaskUpdate);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        if (request->resourceId != 0) {
            resource->modelTemplate = definition;
        }
        memAllocFilled(&resource->work, 0x124, 0);
        work = resource->work;
        work->requestCopy = *(bEffectRequestCopy11C *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartActorBreak(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectActorBreakWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectActorFadeOutTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        memAllocFilled(&resource->work, 0x18, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartHandModel(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate *definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectHandModelWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        bActorGetItemModelTemplate(owner, 1, &definition);
        child = create_counted_task(bEffectHandModelTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = *definition;
        memAllocFilled(&resource->work, 0x20, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartHitWeapon(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate *definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectHitWeaponWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        bActorGetItemModelTemplate(owner, 1, &definition);
        child = create_counted_task(bEffectOrbitingVisualTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = *definition;
        memAllocFilled(&resource->work, 0x1A0, 0);
        work = resource->work;
        work->requestCopy = *(bEffectRequestCopy174 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartMoveModel(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectMoveModelWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectMoveModelTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x1C0, 0);
        work = resource->work;
        work->requestCopy = *(bEffectRequestCopy1A0 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartSystemCamera(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectSystemCameraWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bCameraSystemTask);
        memAllocFilled(&child->unk24, 0x17C, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartRangeHit(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectRangeHitWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectRangeHitTask);
        memAllocFilled(&child->unk24, 0x24, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartCallEffect(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork0C *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectDispatchTargetActionsTask);
        memAllocFilled(&child->unk24, 0xC, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartAllHit(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork30 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectExpandingHitTask);
        memAllocFilled(&child->unk24, 0x30, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartCollisionBox(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectCollisionBoxWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectSweptHitProbeTask);
        memAllocFilled(&child->unk24, 0x5C, 0);
        work = child->unk24;
        work->requestCopy = *(bEffectRequestCopy38 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartStageFade(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectStageFadeWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectSceneFadeSequenceTask);
        memAllocFilled(&child->unk24, 0x2C, 0);
        work = child->unk24;
        work->requestCopy = *(bEffectRequestCopy28 *)request;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartActorArrangement(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectActorArrangementWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectActorArrangementTask);
        memAllocFilled(&child->unk24, 0x34, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartActorFade(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork24 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectActorFadeTask);
        memAllocFilled(&child->unk24, 0x24, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartStageColor(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork10 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectStageFogTask);
        memAllocFilled(&child->unk24, 0x10, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartWeaponControl(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectWeaponControlWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        if (bActorModelFileNameToPartyIndex(((bActorWork *)owner->unk24)->resource->fileName) == 2) {
            child = create_counted_task(bEffectActorAlphaTask);
        } else {
            child = create_counted_task(bEffectLinkedVisualAlphaAndCopiesTask);
        }
        memAllocFilled(&child->unk24, 0x3C, 0);
        work = child->unk24;
        work->requestCopy = *(bEffectRequestCopy28 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartMotionPause(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectMotionPauseWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectActorFlagWindowTask);
        memAllocFilled(&child->unk24, 0x6C, 0);
        work = child->unk24;
        work->requestCopy = *(bEffectRequestCopy18 *)request;
        work->owner = owner;
        work->requestCopy.controlFlags |= 0x2000;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartTrailRibbon(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectActorView *actor = ((bEffectActorWorkView *)owner->unk24)->actor;
    bEffectTrailRibbonWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, actor)) {
        if ((request->flags & 0x8000) && request->unk45 != 255 &&
            request->unk45 != (s8)bActorGetWeaponModelVariant(actor->slotId)) {
            return 0;
        }
        if (request->resourceId != 0) {
            mldLoadModelInstanceById(request->resourceId, &definition);
        } else {
            memset(&definition, 0, sizeof(definition));
        }
        child = create_counted_task(trailRibbonTaskUpdate);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x70, 0);
        work = resource->work;
        work->requestCopy = *(bEffectRequestCopy50 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

/* NON_MATCHING: bEffectStartItemModel - Five forms retain all three resource paths and the original frame/output slots; constant-pool bases, saved registers and scalar restores differ. */
s32 bEffectStartItemModel(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    const bEffectFactoryText *strings = &bEffectTaskFactoryStrings;
    char fileName[32];
    s32 resourceId;
    bEffectRequestView *request = entry->request;
    bEffectActorView *actor = ((bEffectActorWorkView *)owner->unk24)->actor;
    UnkTask *child;
    bEffectResourceWork *resource;
    bEffectItemModelWork *work;
    s8 partyIndex, modelVariant;

    if (bActorMatchesActionCondition(request, actor)) {
        partyIndex = bActorModelFileNameToPartyIndex(((bActorWork *)owner->unk24)->resource->fileName);
        modelVariant = bActorGetWeaponModelVariant(actor->slotId);
        if (request->resourceId % 10 == 0) {
            sprintf(fileName, strings->itemNameFormat, partyIndex, modelVariant);
            bParseResourceFileName(fileName, &resourceId);
            mldLoadModelInstanceById(resourceId, &definition);
        } else if (modelVariant == 16 || modelVariant == 17) {
            sprintf(fileName, strings->alternateItemNameFormat, partyIndex, modelVariant);
            bParseResourceFileName(fileName, &resourceId);
            mldLoadModelInstanceById(resourceId, &definition);
        } else {
            mldLoadModelInstanceById(request->resourceId, &definition);
        }
        child = create_counted_task(bEffectItemModelTask);
        lbl_8030A10C.activeTaskCount--;
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x50, 0);
        work = resource->work;
        work->requestCopy = *(bEffectRequestCopy30 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartMotionCamera(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectMotionCameraWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectMotionCameraTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0xC4, 0);
        work = resource->work;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartPutModelEx(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bActorModelTemplate definition;
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectPutModelExWork *work;
    bEffectResourceWork *resource;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        mldLoadModelInstanceById(request->resourceId, &definition);
        child = create_counted_task(bEffectPutModelExTask);
        memAllocFilled(&child->unk24, 0x58, 0);
        resource = child->unk24;
        resource->modelTemplate = definition;
        memAllocFilled(&resource->work, 0x1C4, 0);
        work = resource->work;
        work->requestCopy = *(bEffectRequestCopy1A8 *)request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartStageLight(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectStageLightWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectStageLightTask);
        memAllocFilled(&child->unk24, 0xF0, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartPauseEx(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork14 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectTimedTargetActionSubtypeTask);
        memAllocFilled(&child->unk24, 0x14, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartPause(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectOwnerRequestWork14 *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectTimedTargetActionTask);
        memAllocFilled(&child->unk24, 0x14, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartPointLight(bEffectCommandEntryView *entry, UnkTask *owner)
{
    bEffectRequestView *request = entry->request;
    UnkTask *child;
    bEffectPointLightWork *work;

    if (bActorMatchesActionCondition(request, ((bActorWork *)owner->unk24)->actor)) {
        child = create_counted_task(bEffectPointLightTask);
        memAllocFilled(&child->unk24, 0xAC, 0);
        work = child->unk24;
        work->request = request;
        work->owner = owner;
    } else {
        return 0;
    }
    return 1;
}

UnkTask *bEffectCreateTask(UnkTaskCallback callback)
{
    return create_task(callback);
}

UnkTask *bEffectCreateCountedTask(UnkTaskCallback callback)
{
    return create_counted_task(callback);
}

/* NON_MATCHING: mldBuildFileNameFromId - Five forms retain signed division, narrowing, prefix indexing and sentinel; division scheduling and quotient temporaries differ. */
s32 mldBuildFileNameFromId(s32 id, char *fileName)
{
    mldFilePrefixTable prefixes = mldModelFilePrefixes;
    s16 group, value, category;
    if (id == 9999999) {
        return 0;
    }
    if (id >= 10000000) {
        id -= 10000000;
        group = id / 1000;
        value = id % 1000;
        if (group >= 3) {
            group = 0;
        }
        sprintf(fileName, mldModelFileNameFormat, prefixes.characters[group], value);
    } else {
        group = id / 100000;
        value = id % 100000;
        category = value / 100;
        value = value % 100;
        sprintf(fileName, mldEffectFileNameFormat, group, category, value);
    }
    return 1;
}
