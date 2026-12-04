#include "game/battle/b_follow_model.h"

/* [V] The reference retains calls between these exported entry points. */
#pragma dont_inline on

extern UnkTask *bActorGetTaskByIdOrDefault(s8 index);
extern void bActorPlayMotionByAction(UnkTask *task, s32 mode, s32 value);
extern f32 njSin(s32 angle);
extern UnkTask *bActorGetTargetTask(UnkTask *task);
extern s32 bActorHasLargeFootprint(u8 index);
extern void taskFaceTarget(u8 index, u8 other);
extern void vecCopy(void *src, void *dst);
extern void rotatePointByEulerXYZ(void *src, void *dst, void *angles);
extern void bActorGetModelNodeWorldPosition(UnkTask *task, void *out);
extern f32 bActorGetModelHeight(u8 index, void *out);
extern void vecMidpoint(void *a, void *b, void *out);
extern void *fn_801E1C7C(u32 size);
extern void memFree(void *ptr);
extern void matrixBuildTranslateRotY(void *matrix, void *position, void *angles, s32 mode);
extern f32 vecDistance3D(void *a, void *b);
extern void bActorApplyActionWithTemporaryKey(UnkTask *task, s16 a, s16 b, s32 mode);
extern void bActorFlushPendingActionCompletion(bFollowModelActorView *actor);
extern s32 actorCalcYawToPointXZ(void *work, f32 x, f32 z);
extern void njTranslate(void *matrix, f32 x, f32 y, f32 z);
extern void njRotateXYZ(void *matrix, s32 x, s32 y, s32 z);
extern f64 acos(f64 value);
extern s16 lbl_80347378;

typedef struct bFollowModelBattleView {
    u8 unk0[0x68];
    void *unk68;
    u8 unk6C[0x158];
    s32 activeEffectCount;
    u32 unk1C8, unk1CC;
} bFollowModelBattleView;
extern bFollowModelBattleView lbl_8030A10C;

bFollowModelControl *bFollowModelState;
u32 unk_80346BDC;

extern bFollowModelTargetInputView *lbl_80309DE4[];
extern s32 bTextureFindIndexByPrefix(void *model, char *name);
typedef struct bFollowModelResourceNameList {
    char *names[16];
} bFollowModelResourceNameList;
typedef struct bFollowModelNameTable {
    bFollowModelResourceNameList resources;
    char texturePrefixes[6][12];
} bFollowModelNameTable;
extern const bFollowModelNameTable bFollowModelResourceNames;
typedef struct bFollowModelNamePoolView {
    u8 unk0[0x100];
    char texturePrefixes[6][12];
} bFollowModelNamePoolView;
extern bFollowModelNamePoolView lbl_802B04C8;
extern void *lbl_80347394;
extern u32 lbl_803472F4;
extern UnkTask *lbl_80309E24[];
extern s16 lbl_80309DCC[];
extern UnkTask *lbl_803475A8;
extern void fn_80299040(void *model);
extern void copyAngles(void *src, void *dst);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern s32 bActorPushRenderParameters(f32 *value);
extern void njMultiMatrix(void *matrix, void *src);
extern void njRotateY(void *matrix, s32 angle);
extern void njRotateZ(void *matrix, s32 angle);
extern void njScale(void *matrix, f32 x, f32 y, f32 z);
extern void drawObjectMotionShapeLinks(void *a, void *b, f32 frame, void *c, u8 flags);
extern void drawObjectMotionLink(void *a, void *b, f32 frame, u8 flags);
extern void drawObjectMotionLinkDuplicate(void *a, void *b, f32 frame, u8 flags);
extern void drawObjectMotionShape(void *a, void *b, void *c, f32 frame, u8 flags);
extern void drawObjectMotion(void *a, void *b, f32 frame, u8 flags);
extern void bActorDrawAlphaOverlay(UnkTask *task, bFollowModelActorView *actor, bFollowModelTaskWork *work);
extern void drawStaticObject(void *model, u8 flags);
extern void bActorPopRenderParameters(void);
extern void njPopMatrixEx(void);
extern void bActorPlayCurrentDescriptorMotion(UnkTask *task);
extern void bCommandDispatchAll(UnkTask *task, void *data);
extern void bActorGetSlotPositionXZ(void *object, void *xy, void *z);
extern s16 bCommandDispatchAllForAction(UnkTask *task, s32 a, s32 b, void *data);
extern void bActorLoadMovementParameters(UnkTask *task);
extern s8 bActorResolveMotionTransition(UnkTask *task, s32 mode, s16 *out, s32 value);
extern void bActorStartDescriptorMotion(UnkTask *task, s16 value);
extern s32 bActorPollMotionBlendComplete(UnkTask *task);
extern s32 bActorUsesActiveActionEffects(s8 index);
extern s32 bAreResourceRequestsLoaded(void);
extern void fn_80032C68(void);
extern s32 bActorCopyMovementAndTurnState(UnkTask *a, UnkTask *b);
extern f64 ceil(f64 value);
extern s32 stepFloatToLimit(f32 *value, f32 limit, f32 step);
extern s16 bActorFindActionStartDelay(UnkTask *task, void *data);
extern void bStdSetCommandCategoryFilter(s32 value);
extern s8 bActorPollActionCompletion(UnkTask *task);
extern s8 bCameraGetBattlePhaseMode(void);
extern void bIsPresentationWorkIdle(void);
extern s32 bActorUsesStatusReactionOverride(UnkTask *task);
extern s16 fn_8001552C(bFollowModelActorView *actor);
extern s16 bActorGetStatusActionSubtype(bFollowModelActorView *actor);
extern s32 sprintf(char *out, char *format, ...);
extern char lbl_802B0610[];
extern void bActorSubstituteSharedMotionAction(s16 *a, s16 *b, UnkTask *task);
extern void nodeCloneTree(void *data, void **out);
extern void fn_802A75B0(f32 a, f32 b);
extern s32 memAllocFilled(void *out, u32 size, u8 fill);
extern s32 strcmp(char *a, char *b);
extern void bActorGetWorldPositionById(void *position, s8 index);
extern void bActorGetAnglesById(void *angles, s8 index);
extern void bActorUnregisterTask(UnkTask *);
extern s16 bActionFindInitialDescriptorIndex(bFollowModelActionDescriptor *motions);
extern void bStageCreateGroupModels(bModelStdTableView *command);
extern void bStageSpawnRequestTasks(bModelStdTableView *command);
extern void bStageCreateNodeWaveTask(bModelStdTableView *command);
extern void bStageCreateNodeUvScrollTask(bModelStdTableView *command);
typedef struct bFollowModelRecord {
    u8 unk0[8];
    s8 unk8;
    u8 unk9[7];
} bFollowModelRecord;
extern bFollowModelRecord lbl_80309730[];
/* [V] bFollowModelAppearActionTask reads base + index * 0x10 + 0x24. */
typedef struct bFollowModelBank { u32 unk0; s32 unk4; u32 unk8, unkC; } bFollowModelBank;
extern bFollowModelBank lbl_803097F0[];
extern void bTaskNoOpSlot0(UnkTask *task);
extern void bStageDrawFadedModelTask(UnkTask *task);
extern void bStageDrawCameraFadedModelTask(UnkTask *task);
extern void bEffectLoopModelMotionTask(UnkTask *task);
extern void bStageDeformModelWaveTask(UnkTask *task);
extern void bStageScrollModelUvTask(UnkTask *task);
extern void bTaskNoOpSlot6(UnkTask *task);
extern void fn_80019E44(UnkTask *task);
extern void fn_80019D7C(UnkTask *task);
extern void bActorRemovalActionTask(UnkTask *task);
extern void bActorTurnAndCycleMotionsTask(UnkTask *task);
extern void bTaskNoOpLast(UnkTask *task);
UnkTaskCallback bModelActionCallbacks[] = {
    bTaskNoOpSlot0, bStageDrawFadedModelTask, bStageDrawCameraFadedModelTask, bEffectLoopModelMotionTask, bStageDeformModelWaveTask, bStageScrollModelUvTask,
    bTaskNoOpSlot6, bFollowModelTask, bFollowModelMirrorActionTask, bFollowModelAppearActionTask, bFollowModelMirrorActionTask, fn_80019E44,
    fn_80019D7C, bActorRemovalActionTask, bActorTurnAndCycleMotionsTask, bFollowModelSimpleActionTask, bTaskNoOpLast, 0
};

void bFollowModelFadeTask(UnkTask *task)
{
    bFollowModelFadeWork *work;
    bFollowModelActorView *actor;
    if (bFollowModelState == 0) {
        task->unk19[0] = 250;
    } else {
        work = task->unk24;
        actor = ((bFollowModelTaskWork *)bActorGetTaskByIdOrDefault((s8)bFollowModelState->modelActorId)->unk24)->actor;
    }
    switch (task->unk19[0]) {
    case 0:
        switch (work->params->direction) {
        case 0:
            actor->stateFlags |= 0x80000000;
            break;
        default:
            break;
        }
        if (work->params->fadeFrames > 0) {
            work->fadeStep = 1.0f / work->params->fadeFrames;
        } else {
            work->fadeStep = 1.0f;
        }
        if (work->params->holdFrames != 0) {
            work->frameCounter = 0;
            task->unk19[0] = 1;
        } else {
            work->frameCounter = 0;
            task->unk19[0] = 3;
        }
        break;
    case 1:
        if ((lbl_8030A10C.unk1CC & 0x80) && !(lbl_8030A10C.unk1CC & 0x10)) {
            if (work->params->holdFrames > work->frameCounter + 30) {
                work->frameCounter = 30;
                task->unk19[0] = 2;
            }
        }
        if (work->frameCounter >= work->params->holdFrames - 1) {
            work->frameCounter = 0;
            task->unk19[0] = 3;
        }
        work->frameCounter++;
        break;
    case 2:
        work->frameCounter--;
        if (work->frameCounter == 0) {
            task->unk19[0] = 3;
        }
        break;
    case 3:
        if (work->params->direction == 0) {
            bFollowModelState->fade -= work->fadeStep;
            if (bFollowModelState->fade <= -1.0f) {
                bFollowModelState->fade = -1.0f;
            }
        } else {
            bFollowModelState->fade += work->fadeStep;
            if (bFollowModelState->fade >= 0.0f) {
                bFollowModelState->fade = 0.0f;
            }
        }
        if (work->frameCounter >= work->params->fadeFrames) {
            task->unk19[0] = 4;
        }
        work->frameCounter++;
        break;
    case 4:
        if (work->params->direction == 1) {
            actor->stateFlags &= 0x7FFFFFFF;
        }
        task->unk19[0] = 250;
        /* fall through */
    case 250:
        task->unk18 |= 0x40;
        lbl_8030A10C.activeEffectCount--;
        break;
    }
}

void bFollowModelResetOrbitYawTask(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        bFollowModelState->orbitAngles[1] -= 10.0f;
        if (bFollowModelState->orbitAngles[1] <= 0.0f) {
            bFollowModelState->orbitAngles[1] = 0.0f;
            task->unk19[0] = 3;
        }
        break;
    case 2:
        task->unk19[0] = 3;
        break;
    case 3:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelConfigurePlaybackTask(UnkTask *task)
{
    bFollowModelPlaybackWork *work = task->unk24;
    bFollowModelActorView *actor = ((bFollowModelTaskWork *)work->ownerTask->unk24)->actor;
    if (task->unk19[0] != 3 && actor->actionKind != work->watchedActionKind) {
        task->unk19[0] = 2;
    }
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        bFollowModelState->playbackMode = work->playbackMode;
        bFollowModelState->loopStartFrame = work->loopStartFrame;
        bFollowModelState->loopEndFrame = work->loopEndFrame;
        switch (work->playbackMode) {
        case 2:
            actor->motionFrame = actor->motion->frameCount - 1.0f;
            break;
        case 3:
            actor->motionFrame = work->loopStartFrame;
            break;
        }
        break;
    case 2:
        bFollowModelState->playbackMode = 0;
        task->unk19[0] = 3;
        break;
    case 3:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelShortMotionLoopTask(UnkTask *task)
{
    bFollowModelPlaybackWork *work = task->unk24;
    bFollowModelActorView *actor = ((bFollowModelTaskWork *)work->ownerTask->unk24)->actor;
    if (actor->actionKind != work->watchedActionKind) {
        task->unk19[0] = 2;
    }
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        bActorPlayMotionByAction(work->ownerTask, 32, -1);
        bFollowModelState->playbackMode = 1;
        bFollowModelState->loopStartFrame = 0;
        bFollowModelState->loopEndFrame = 15;
        break;
    case 2:
    case 3:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelDipAndRiseTask(UnkTask *task)
{
    bFollowModelHeightWork *work = task->unk24;
    UnkTask *owner = work->ownerTask;
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        work->heightStep = (bFollowModelState->baseHeight + bFollowModelState->offsetY) / work->dipFramesOrLoopEnd;
        work->returnStepOrYawDelta = (bFollowModelState->baseHeight + bFollowModelState->offsetY) / (work->totalFramesOrLoopStart - work->dipFramesOrLoopEnd);
        /* fall through */
    case 1:
        bFollowModelState->height -= work->heightStep;
        if (bFollowModelState->height + bFollowModelState->offsetY <= 0.0f) {
            bFollowModelState->height = -bFollowModelState->offsetY;
            task->unk19[0] = 2;
            bActorPlayMotionByAction(owner, 15, -1);
        }
        break;
    case 2:
        bFollowModelState->height += work->returnStepOrYawDelta;
        if (bFollowModelState->height >= bFollowModelState->baseHeight) {
            bFollowModelState->height = bFollowModelState->baseHeight;
            task->unk19[0] = 3;
        }
        break;
    case 3:
        task->unk19[0] = 4;
        break;
    case 4:
        task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: bFollowModelAnimateStatusTask - Nested mode dispatch uses branches rather than one jump table after switch/if and explicit-case probes. */
void bFollowModelAnimateStatusTask(UnkTask *task)
{
    bFollowModelStatusWork *work = task->unk24;
    UnkTask *owner = work->ownerTask;
    bFollowModelActorView *actor = ((bFollowModelTaskWork *)owner->unk24)->actor;
    s32 count;

    switch (work->status) {
    case 3:
        switch (actor->actionKind) {
        case 26: case 27: case 28:
            bFollowModelState->flags &= ~0x40000000;
            actor->stateFlags |= 0x80000000;
            bFollowModelState->playbackMode = 0;
            bFollowModelState->flags &= ~0x08000000;
            task->unk19[0] = 6;
            break;
        default:
            if (bFollowModelState->targetStatus != work->status) {
                bFollowModelState->flags &= ~0x40000000;
                if (actor->actionKind != work->watchedActionKind && task->unk19[0] != 6) {
                    task->unk19[0] = 5;
                } else {
                    task->unk19[0] = 0;
                    bFollowModelState->playbackMode = 0;
                }
            }
            break;
        }
        break;
    default:
        switch (actor->actionKind) {
        case 11: case 12: case 13: case 32:
            bFollowModelState->bobPhase = 0;
            bFollowModelState->offsetY = 0.0f;
            bFollowModelState->offsetZ = 0.0f;
            bFollowModelState->localAngles[2] = 0.0f;
            bFollowModelState->localAngles[1] = 0.0f;
            bFollowModelState->playbackMode = 0;
            bFollowModelState->flags &= ~0x08000000;
            task->unk19[0] = 6;
            break;
        case 26: case 27: case 28:
            actor->stateFlags |= 0x80000000;
            bFollowModelState->playbackMode = 0;
            bFollowModelState->flags &= ~0x08000000;
            task->unk19[0] = 6;
            break;
        default:
            if (actor->actionKind != work->watchedActionKind && task->unk19[0] != 6) {
                task->unk19[0] = 5;
            }
            break;
        }
        break;
    }
    switch (task->unk19[0]) {
    case 1:
        task->unk19[0] = 0;
        bFollowModelState->offsetY = 0.0f;
        bFollowModelState->localAngles[2] = 0.0f;
        bFollowModelState->localAngles[1] = 0.0f;
        bFollowModelState->playbackMode = 0;
        bFollowModelState->flags &= ~0x08000000;
        break;
    case 2:
        switch (bFollowModelState->targetStatus) {
        case 4:
            count = 0;
            bFollowModelState->offsetY -= 0.2f;
            if (bFollowModelState->offsetY <= -3.2f) {
                bFollowModelState->offsetY = -3.2f;
                count = 1;
            }
            bFollowModelState->offsetZ += 0.2f;
            if (bFollowModelState->offsetZ >= 3.2f) {
                bFollowModelState->offsetZ = 3.2f;
                count++;
            }
            bFollowModelState->orbitAngles[1] -= 10.0f;
            if (bFollowModelState->orbitAngles[1] <= 0.0f) {
                bFollowModelState->orbitAngles[1] = 0.0f;
                count++;
            }
            if (count == 3) {
                task->unk19[0] = 3;
            }
            break;
        default:
            task->unk19[0] = 4;
            break;
        }
        break;
    case 3:
        switch (bFollowModelState->targetStatus) {
        case 4:
            bFollowModelState->offsetX = 4.0f;
            bFollowModelState->localAngles[1] -= 10.0f;
            if (bFollowModelState->localAngles[1] <= -90.0f) {
                bFollowModelState->localAngles[1] = -90.0f;
                bActorPlayMotionByAction(owner, 29, bFollowModelState->targetStatus);
                task->unk19[0] = 3;
            }
            break;
        default:
            task->unk19[0] = 4;
            break;
        }
        break;
    case 0:
        bFollowModelState->playbackMode = 0;
        bFollowModelState->offsetY = 0.0f;
        work->status = bFollowModelState->targetStatus;
        switch (bFollowModelState->targetStatus) {
        case 4:
            task->unk19[0] = 2;
            bActorPlayMotionByAction(owner, 2, -1);
            break;
        case -1:
            task->unk19[0] = 4;
            bActorPlayMotionByAction(owner, 2, -1);
            break;
        case 3:
            bFollowModelState->flags |= 0x40000000;
            bFollowModelState->playbackMode = 4;
            /* fall through */
        case 1: case 7:
            bFollowModelState->flags |= 0x08000000;
            /* fall through */
        default:
            bActorPlayMotionByAction(owner, 29, bFollowModelState->targetStatus);
            task->unk19[0] = 4;
            break;
        }
        /* fall through */
    case 4:
        if (bFollowModelState->targetStatus != work->status) {
            task->unk19[0] = 1;
        }
        switch (bFollowModelState->targetStatus) {
        case -1: case 6:
            bFollowModelState->orbitAngles[1] -= 5.0f;
            while (bFollowModelState->orbitAngles[1] < 0.0f) {
                bFollowModelState->orbitAngles[1] += 360.0f;
            }
            bFollowModelState->offsetY = 0.5f * njSin(bFollowModelState->bobPhase);
            bFollowModelState->bobPhase += 0x5B0;
            break;
        case 1: case 7:
            bFollowModelState->orbitAngles[1] -= 2.5f;
            while (bFollowModelState->orbitAngles[1] < 0.0f) {
                bFollowModelState->orbitAngles[1] += 360.0f;
            }
            bFollowModelState->offsetY = 2.0f * njSin(bFollowModelState->bobPhase);
            bFollowModelState->bobPhase += 0x2D8;
            bFollowModelState->localAngles[2] -= 2.0f;
            if (bFollowModelState->localAngles[2] < 0.0f) {
                bFollowModelState->localAngles[2] += 360.0f;
            }
            break;
        case 0: case 2: case 3: case 4: case 5:
        default:
            break;
        }
        break;
    case 5:
        switch (work->status) {
        case 3:
            bFollowModelState->playbackMode = 0;
            task->unk19[0] = 6;
            break;
        case 1: case 7:
            count = 0;
            if (bFollowModelState->offsetY == 0.0f || actor->actionKind == 12) {
                count = 1;
            } else if (bFollowModelState->offsetY > 0.0f) {
                bFollowModelState->offsetY = 2.0f * njSin(bFollowModelState->bobPhase);
                bFollowModelState->bobPhase += 0x71C;
                if (bFollowModelState->offsetY <= 0.0f) {
                    bFollowModelState->bobPhase = 0;
                    bFollowModelState->offsetY = 0.0f;
                    count = 1;
                }
            } else {
                bFollowModelState->offsetY = 2.0f * njSin(bFollowModelState->bobPhase);
                bFollowModelState->bobPhase += 0x71C;
                if (bFollowModelState->offsetY >= 0.0f) {
                    bFollowModelState->bobPhase = 0;
                    bFollowModelState->offsetY = 0.0f;
                    count = 1;
                }
            }
            if (bFollowModelState->localAngles[2] <= 0.0f) {
                bFollowModelState->localAngles[2] = 0.0f;
                count++;
            } else {
                bFollowModelState->localAngles[2] -= 10.0f;
            }
            if (count == 2) {
                bFollowModelState->playbackMode = 0;
                bFollowModelState->flags &= ~0x08000000;
                task->unk19[0] = 6;
            }
            break;
        case 4:
            if (actor->actionKind == 12) {
                bFollowModelState->playbackMode = 0;
                task->unk19[0] = 6;
                break;
            }
            count = 0;
            bFollowModelState->offsetY += 0.2f;
            if (bFollowModelState->offsetY >= 0.0f) {
                bFollowModelState->offsetY = 0.0f;
                count = 1;
            }
            bFollowModelState->offsetZ -= 0.2f;
            if (bFollowModelState->offsetZ <= 0.0f) {
                bFollowModelState->offsetZ = 0.0f;
                count++;
            }
            bFollowModelState->localAngles[1] += 10.0f;
            if (bFollowModelState->localAngles[1] >= 0.0f) {
                bFollowModelState->localAngles[1] = 0.0f;
                count++;
            }
            if (count == 3) {
                task->unk19[0] = 6;
                bFollowModelState->playbackMode = 0;
            }
            break;
        default:
            bFollowModelState->playbackMode = 0;
            task->unk19[0] = 6;
            break;
        }
        break;
    case 6:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelRestoreHeightTask(UnkTask *task)
{
    bFollowModelRestoreHeightWork *work = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        bFollowModelState->playbackMode = 0;
        work->heightStep = (bFollowModelState->baseHeight - bFollowModelState->height) / work->duration;
        /* fall through */
    case 1:
        bFollowModelState->height += work->heightStep;
        if (bFollowModelState->height >= bFollowModelState->baseHeight) {
            bFollowModelState->height = bFollowModelState->baseHeight;
            task->unk19[0] = 2;
        }
        break;
    case 2:
        task->unk19[0] = 3;
        break;
    case 3:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelLowerAndTurnTask(UnkTask *task)
{
    bFollowModelHeightWork *work = task->unk24;
    bFollowModelActorView *actor = ((bFollowModelTaskWork *)work->ownerTask->unk24)->actor;
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        bFollowModelState->playbackMode = 1;
        bFollowModelState->loopStartFrame = 0;
        bFollowModelState->loopEndFrame = work->dipFramesOrLoopEnd;
        if (bFollowModelState->orbitAngles[1] >= 180.0f) {
            work->yawRestMode = 1;
            work->returnStepOrYawDelta = bFollowModelState->orbitAngles[1] - 180.0f;
        } else {
            work->yawRestMode = 2;
            work->returnStepOrYawDelta = bFollowModelState->orbitAngles[1];
        }
        work->heightStep = (bFollowModelState->baseHeight + bFollowModelState->offsetY) / work->durationOrActionKind;
        /* fall through */
    case 1:
        if (work->yawRestMode != 0) {
            bFollowModelState->orbitAngles[1] -= work->returnStepOrYawDelta / work->durationOrActionKind;
            switch (work->yawRestMode) {
            case 2:
                if (bFollowModelState->orbitAngles[1] <= 0.0f) {
                    bFollowModelState->orbitAngles[1] = 0.0f;
                    work->yawRestMode = 0;
                }
                break;
            case 1:
                if (bFollowModelState->orbitAngles[1] <= 180.0f) {
                    bFollowModelState->orbitAngles[1] = 180.0f;
                    work->yawRestMode = 0;
                }
                break;
            }
        }
        bFollowModelState->height -= work->heightStep;
        if (bFollowModelState->height + bFollowModelState->offsetY <= 0.0f) {
            bFollowModelState->height = -bFollowModelState->offsetY;
            task->unk19[0] = 3;
            bFollowModelState->loopStartFrame = work->totalFramesOrLoopStart;
            bFollowModelState->loopEndFrame = actor->motion->frameCount;
        }
        break;
    case 2:
        if (actor->actionKind != work->watchedActionKind) {
            bFollowModelState->playbackMode = 0;
            task->unk19[0] = 3;
        }
        break;
    case 3:
        task->unk19[0] = 4;
        break;
    case 4:
        task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: bFollowModelMoveRelativeToTargetTask - Pointer setup registers and switch-table relocations differ; vector arithmetic and clamp stores follow the reference. */
void bFollowModelMoveRelativeToTargetTask(UnkTask *task)
{
    f32 middle[3], point[3];
    s32 angles[3];
    bFollowModelTaskWork *model;
    bFollowModelMovementWork *work;
    UnkTask *ownerTask;
    UnkTask *modelTask;
    UnkTask *targetTask;
    bFollowModelActorView *actor;
    bFollowModelActorView *modelActor;
    bFollowModelActorView *target;
    bFollowModelTaskWork *owner;
    s32 i;
    f32 distance;

    work = task->unk24;
    ownerTask = work->ownerTask;
    owner = ownerTask->unk24;
    actor = owner->actor;
    targetTask = bActorGetTaskByIdOrDefault((s8)bFollowModelState->targetActorId);
    target = ((bFollowModelTaskWork *)targetTask->unk24)->actor;
    modelTask = bActorGetTargetTask(targetTask);
    model = modelTask->unk24;
    modelActor = model->actor;

    bFollowModelState->flags &= ~0x02000000;
    switch (task->unk19[0]) {
    case 0:
        bFollowModelState->flags |= 0x02000000;
        task->unk19[0] = 1;
        bFollowModelState->movementActive = 1;
        bFollowModelState->unk86 = work->movementFrames;
        work->frameCounter = 0;
        target->actionFlags |= 0x80000;
        target->actionFlags |= 0x40000;
        work->savedActionKind = target->actionKind;
        work->savedActionSubtype = target->actionSubtype;
        bFollowModelState->playbackMode = 0;
        actor->stateFlags |= 0x80000000;
        if (bFollowModelState->flags & 0x80000000) {
            work->affectTarget = 1;
        } else {
            work->affectTarget = 0;
        }
        lbl_80347378 |= 1 << bFollowModelState->targetActorId;
        if (work->movementMode == 1) {
            if (bActorHasLargeFootprint(actor->targetId) == 1) {
                taskFaceTarget(actor->targetId, target->actorId);
            }
            break;
        }
        /* fall through */
    case 1:
        bFollowModelState->flags |= 0x02000000;
        switch (work->movementMode) {
        case 0: case 3: case 5: case 6:
            task->unk19[0] = 3;
            break;
        default:
            task->unk19[0] = 2;
            break;
        }
        bFollowModelState->unk82 = 0;
        vecCopy(owner->position, work->startPosition);
        angles[0] = (s32)(182.04445f * bFollowModelState->orbitAngles[0]) + owner->angles[0];
        angles[1] = (s32)(182.04445f * bFollowModelState->orbitAngles[1]) + owner->angles[1];
        angles[2] = (s32)(182.04445f * bFollowModelState->orbitAngles[2]) + owner->angles[2];
        rotatePointByEulerXYZ(&bFollowModelState->offsetX, work->rotatedOffset, angles);
        switch (work->movementMode) {
        default:
            if (work->movementMode != 6) {
                bActorGetModelNodeWorldPosition(modelTask, work->targetPosition);
                work->targetPosition[0] -= work->rotatedOffset[0];
                work->targetPosition[2] -= work->rotatedOffset[2];
                if (work->movementMode != 3) {
                    work->targetPosition[1] -= bFollowModelState->height - bFollowModelState->offsetY;
                } else {
                    work->targetPosition[1] -= (bFollowModelState->height - bFollowModelState->offsetY) - work->heightOffset;
                }
            } else {
                bActorGetModelHeight(actor->targetId, work->targetPosition);
                work->targetPosition[0] -= work->rotatedOffset[0];
                work->targetPosition[1] -= (bFollowModelState->height + bFollowModelState->offsetY) - work->heightOffset;
                work->targetPosition[2] -= work->rotatedOffset[2];
            }
            for (i = 0; i < 3; i++) {
                work->displacement[i] = work->targetPosition[i] - work->startPosition[i];
                if (work->displacement[i] == 0.0f) {
                    work->positionStep[i] = 0.0f;
                } else {
                    work->positionStep[i] = work->displacement[i] / work->movementFrames;
                }
                if ((f32)__fabs(work->positionStep[i]) <= 0.01f) {
                    work->positionStep[i] = 0.0f;
                }
            }
            vecMidpoint(work->startPosition, work->targetPosition, work->midpoint);
            break;
        case 4:
            bActorGetModelHeight(actor->targetId, work->targetPosition);
            work->targetPosition[0] -= work->rotatedOffset[0];
            work->targetPosition[1] -= (bFollowModelState->height + bFollowModelState->offsetY) - work->heightOffset;
            work->targetPosition[2] -= work->rotatedOffset[2];
            middle[0] = 10.0f;
            middle[1] = 0.0f;
            middle[2] = 0.0f;
            rotatePointByEulerXYZ(middle, work->displacement, owner->angles);
            work->positionStep[0] = work->displacement[0] / 10.0f;
            if ((f32)__fabs(work->positionStep[0]) <= 0.01f) {
                work->positionStep[0] = 0.0f;
            }
            work->positionStep[1] = 0.0f;
            work->positionStep[2] = work->displacement[2] / 10.0f;
            if ((f32)__fabs(work->positionStep[2]) <= 0.01f) {
                work->positionStep[2] = 0.0f;
            }
            work->displacement[0] += work->targetPosition[0];
            work->displacement[1] += work->targetPosition[1];
            work->displacement[2] += work->targetPosition[2];
            vecMidpoint(work->targetPosition, work->displacement, work->midpoint);
            break;
        case 5:
            if (work->affectTarget == 1) {
                work->targetMatrix = fn_801E1C7C(0x40);
                matrixBuildTranslateRotY(work->targetMatrix, model->position, model->angles, 0);
                modelActor->stateFlags |= 0x40000000;
                modelActor->matrixOverride = work->targetMatrix;
            }
            vecCopy(model->position, work->targetPosition);
            work->targetPosition[0] -= work->rotatedOffset[0];
            work->targetPosition[2] -= work->rotatedOffset[2];
            for (i = 0; i < 3; i++) {
                work->displacement[i] = work->targetPosition[i] - work->startPosition[i];
                work->positionStep[i] = work->displacement[i] / 37.0f;
                if ((f32)__fabs(work->positionStep[i]) <= 0.01f) {
                    work->positionStep[i] = 0.0f;
                }
                work->savedTargetScale[i] = model->scale[i];
            }
            vecMidpoint(work->startPosition, work->targetPosition, work->midpoint);
            work->savedTargetValue = modelActor->unk208;
            break;
        }
        middle[0] = work->midpoint[0];
        middle[1] = 0.0f;
        middle[2] = work->midpoint[2];
        point[0] = work->targetPosition[0];
        point[1] = 0.0f;
        point[2] = work->targetPosition[2];
        work->halfDistanceXZ = vecDistance3D(middle, point);
        work->frameCounter = 0;
        work->movementPhase = 0;
        if (work->movementMode == 3 || work->movementMode == 6) {
            bActorPlayMotionByAction(ownerTask, 29, 0);
            work->savedActionKind = actor->actionKind;
            work->savedActionSubtype = actor->actionSubtype;
        } else if (work->movementMode == 2) {
            bFollowModelState->playbackMode = 1;
            bFollowModelState->loopStartFrame = 0;
            bFollowModelState->loopEndFrame = (s32)(actor->motion->frameCount - 1.0f);
        }
        break;
    case 2:
        bFollowModelState->flags |= 0x02000000;
        work->frameCounter++;
        switch (work->movementMode) {
        case 2:
            bFollowModelState->offsetY += work->heightOffset / work->firstPhaseFrames;
            break;
        }
        if (work->frameCounter >= work->firstPhaseFrames) {
            task->unk19[0] = 3;
            work->frameCounter = 0;
        }
        break;
    case 3:
        bFollowModelState->flags |= 0x02000000;
        switch (work->movementMode) {
        case 1:
            bFollowModelState->roll += 30.0f;
            /* fall through */
        case 0:
            work->frameCounter++;
            for (i = 0; i < 3; i++) {
                owner->position[i] += work->positionStep[i];
                if ((s32)work->targetPosition[i] != (s32)work->startPosition[i] &&
                    !((f32)__fabs(work->positionStep[i]) <= 0.01f)) {
                    if (work->targetPosition[i] >= work->startPosition[i]) {
                        if (owner->position[i] > work->targetPosition[i] && work->affectTarget == 1) {
                            owner->position[i] = work->targetPosition[i];
                        }
                    } else if (owner->position[i] < work->targetPosition[i] && work->affectTarget == 1) {
                        owner->position[i] = work->targetPosition[i];
                    }
                }
            }
            if (work->frameCounter >= work->movementFrames) {
                if (work->affectTarget == 1) {
                    task->unk19[0] = 4;
                    work->frameCounter = 0;
                    vecCopy(owner->position, work->returnPosition);
                    bActorApplyActionWithTemporaryKey(targetTask, work->savedActionKind, work->savedActionSubtype, 0);
                } else {
                    if (work->frameCounter == work->movementFrames) {
                        bActorApplyActionWithTemporaryKey(targetTask, work->savedActionKind, work->savedActionSubtype, 0);
                    }
                    bFollowModelState->fade -= 0.2f;
                    if (bFollowModelState->fade <= -1.0f) {
                        bFollowModelState->fade = -1.0f;
                        task->unk19[0] = 5;
                        work->frameCounter = 0;
                        vecCopy(work->startPosition, owner->position);
                        bFollowModelState->roll = 0.0f;
                        if (bFollowModelState->targetStatus == -1) {
                            bActorPlayMotionByAction(ownerTask, 2, -1);
                        } else {
                            bActorPlayMotionByAction(ownerTask, 29, bFollowModelState->targetStatus);
                        }
                        bFollowModelState->unk82 = -1;
                    }
                }
                bActorFlushPendingActionCompletion(target);
            }
            break;
        case 2: case 7:
            work->frameCounter++;
            if (work->frameCounter > 20 && work->frameCounter < work->applyActionFrame) {
                bFollowModelState->offsetY -= (10.0f + work->heightOffset) / (work->applyActionFrame - 20);
            } else if (work->frameCounter == work->applyActionFrame) {
                bActorApplyActionWithTemporaryKey(targetTask, work->savedActionKind, work->savedActionSubtype, 0);
            }
            if (work->frameCounter > work->movementFrames) {
                bActorFlushPendingActionCompletion(target);
                task->unk19[0] = 4;
                work->frameCounter = 0;
                bFollowModelState->unk82 = -1;
            }
            break;
        case 3: case 6:
            switch (work->movementPhase) {
            case 0:
                work->frameCounter++;
                if (work->frameCounter > 7) {
                    bFollowModelState->fade -= 0.125f;
                }
                if (work->frameCounter > 15) {
                    work->movementPhase++;
                    work->frameCounter = 0;
                    bFollowModelState->fade = -1.0f;
                    owner->position[0] = work->targetPosition[0] - work->rotatedOffset[0] * work->approachScale;
                    owner->position[1] = work->targetPosition[1];
                    owner->position[2] = work->targetPosition[2] - work->rotatedOffset[2] * work->approachScale;
                    bActorPlayMotionByAction(ownerTask, work->savedActionKind, work->savedActionSubtype);
                    bFollowModelState->playbackMode = 4;
                }
                break;
            case 1:
                bFollowModelState->fade += 1.0f / work->firstPhaseFrames;
                if (bFollowModelState->fade >= 0.0f) {
                    work->movementPhase++;
                    bFollowModelState->fade = 0.0f;
                    if (work->movementMode != 6 || work->affectTarget != 0) {
                        bFollowModelState->playbackMode = 0;
                    } else {
                        bFollowModelState->playbackMode = 1;
                        bFollowModelState->loopStartFrame = 0;
                        bFollowModelState->loopEndFrame = 27;
                    }
                }
                break;
            default:
                work->frameCounter++;
                if (work->frameCounter == work->applyActionFrame) {
                    bActorApplyActionWithTemporaryKey(targetTask, work->savedActionKind, work->savedActionSubtype, 0);
                }
                if (work->frameCounter > work->movementFrames) {
                    bActorFlushPendingActionCompletion(target);
                    task->unk19[0] = 4;
                }
                break;
            }
            break;
        case 4:
            switch (work->frameCounter) {
            case 0:
                bFollowModelState->fade -= 1.0f / work->firstPhaseFrames;
                if (bFollowModelState->fade <= -1.0f) {
                    work->frameCounter++;
                    actor->fade = -1.0f;
                    bFollowModelState->fade = -1.0f;
                    owner->position[0] = work->targetPosition[0];
                    owner->position[1] = 32.0f + work->targetPosition[1];
                    owner->position[2] = work->targetPosition[2];
                }
                break;
            case 1:
                bFollowModelState->fade = 0.0f;
                /* fall through */
            default:
                owner->position[1] = (32.0f + work->targetPosition[1]) - 0.5f * (work->frameCounter * work->frameCounter);
                work->frameCounter++;
                if (work->affectTarget == 1) {
                    if (owner->position[1] <= work->targetPosition[1]) {
                        owner->position[1] = work->targetPosition[1];
                        work->frameCounter = 0;
                        vecCopy(owner->position, work->returnPosition);
                        task->unk19[0] = 4;
                        bActorApplyActionWithTemporaryKey(targetTask, work->savedActionKind, work->savedActionSubtype, 0);
                        bActorFlushPendingActionCompletion(target);
                    }
                } else {
                    if (work->frameCounter == 8) {
                        bActorApplyActionWithTemporaryKey(targetTask, work->savedActionKind, work->savedActionSubtype, 0);
                        bActorFlushPendingActionCompletion(target);
                    }
                    if (owner->position[1] <= work->heightOffset - bFollowModelState->height) {
                        owner->position[1] = work->heightOffset - bFollowModelState->height;
                        work->frameCounter = 0;
                        task->unk19[0] = 4;
                    }
                }
                break;
            }
            break;
        case 5:
            if (work->frameCounter <= 17) {
                owner->position[1] += 0.5f;
                owner->scale[0] += 0.2f;
                owner->scale[1] += 0.2f;
                owner->scale[2] += 0.2f;
            } else if (work->frameCounter <= 54) {
                if (work->frameCounter == 18) {
                    bFollowModelTaskWork *followerWork = ownerTask->unk24;
                    bFollowModelTaskWork *targetWork = modelTask->unk24;
                    s32 angle = actorCalcYawToPointXZ(targetWork, followerWork->position[0], followerWork->position[2]);
                    targetWork = modelTask->unk24;
                    targetWork->angles[1] = angle;
                }
                if (work->affectTarget == 1) {
                    matrixBuildTranslateRotY(work->targetMatrix, model->position, model->angles, 0);
                    work->returnPosition[0] = 0.0f;
                    work->returnPosition[1] = 26.0f;
                    work->returnPosition[2] = 0.0f;
                    njTranslate(work->targetMatrix, work->returnPosition[0], work->returnPosition[1], work->returnPosition[2]);
                    work->returnPosition[0] = 0.0f;
                    work->returnPosition[1] = 26.0f * ((work->frameCounter - 18.0f) / 36.0f) + -26.0f;
                    work->returnPosition[2] = (work->halfDistanceXZ * (work->frameCounter - 18)) / 18.0f;
                    work->targetAngles[0] = 0;
                    work->targetAngles[1] = 0;
                    work->targetAngles[2] += (s32)(182.04445f * (work->frameCounter - 18.0f));
                    njRotateXYZ(work->targetMatrix, work->targetAngles[0], work->targetAngles[1], work->targetAngles[2]);
                    njTranslate(work->targetMatrix, work->returnPosition[0], work->returnPosition[1], work->returnPosition[2]);
                    model->scale[0] = work->savedTargetScale[0] - work->savedTargetScale[0] * ((work->frameCounter - 18.0f) / 37.0f);
                    model->scale[1] = work->savedTargetScale[1] - work->savedTargetScale[1] * ((work->frameCounter - 18.0f) / 37.0f);
                    model->scale[2] = work->savedTargetScale[2] - work->savedTargetScale[2] * ((work->frameCounter - 18.0f) / 37.0f);
                    modelActor->unk208 -= (1.0f + work->savedTargetValue) / 10.0f;
                    if (modelActor->unk208 <= -1.0f) {
                        modelActor->unk208 = -1.0f;
                    }
                } else if (work->frameCounter == 19) {
                    bActorApplyActionWithTemporaryKey(targetTask, work->savedActionKind, work->savedActionSubtype, 0);
                }
            } else if (work->frameCounter > 81) {
                if (work->frameCounter <= 88) {
                    if (work->affectTarget == 1) {
                        matrixBuildTranslateRotY(work->targetMatrix, model->position, model->angles, 0);
                        work->returnPosition[0] = 0.0f;
                        work->returnPosition[1] = 26.0f - 26.0f * ((work->frameCounter - 82.0f) / 6.0f);
                        work->returnPosition[2] = 2.0f * work->halfDistanceXZ - (work->halfDistanceXZ * (work->frameCounter - 82)) / 3.0f;
                        njTranslate(work->targetMatrix, work->returnPosition[0], work->returnPosition[1], work->returnPosition[2]);
                        model->scale[0] = work->savedTargetScale[0] * ((work->frameCounter - 82.0f) / 7.0f);
                        model->scale[1] = work->savedTargetScale[1] * ((work->frameCounter - 82.0f) / 7.0f);
                        model->scale[2] = work->savedTargetScale[2] * ((work->frameCounter - 82.0f) / 7.0f);
                        modelActor->unk208 += (1.0f + work->savedTargetValue) / 5.0f;
                        if (modelActor->unk208 >= work->savedTargetValue) {
                            modelActor->unk208 = work->savedTargetValue;
                        }
                    }
                } else {
                    bActorFlushPendingActionCompletion(target);
                    task->unk19[0] = 4;
                    work->frameCounter = 0;
                    bFollowModelState->unk82 = -1;
                    modelActor->stateFlags &= ~0x40000000;
                    model->scale[0] = work->savedTargetScale[0];
                    model->scale[1] = work->savedTargetScale[1];
                    model->scale[2] = work->savedTargetScale[2];
                    modelActor->matrixOverride = 0;
                    if (work->affectTarget == 1) {
                        bActorApplyActionWithTemporaryKey(targetTask, work->savedActionKind, work->savedActionSubtype, 0);
                    }
                }
            }
            work->frameCounter++;
            break;
        }
        break;
    case 4:
        bFollowModelState->flags |= 0x02000000;
        switch (work->movementMode) {
        case 0:
            for (i = 0; i < 3; i++) {
                work->returnPosition[i] -= work->positionStep[i];
                owner->position[i] = work->returnPosition[i];
                if ((s32)work->startPosition[i] != (s32)work->targetPosition[i] && !((f32)__fabs(work->positionStep[i]) <= 0.01f)) {
                    if (work->startPosition[i] < work->targetPosition[i]) {
                        if (owner->position[i] < work->startPosition[i]) {
                            owner->position[i] = work->returnPosition[i] = work->startPosition[i];
                        }
                    } else if (owner->position[i] > work->startPosition[i]) {
                        owner->position[i] = work->returnPosition[i] = work->startPosition[i];
                    }
                }
            }
            work->frameCounter++;
            middle[0] = work->midpoint[0];
            middle[1] = 0.0f;
            middle[2] = work->midpoint[2];
            point[0] = owner->position[0];
            point[1] = 0.0f;
            point[2] = owner->position[2];
            distance = vecDistance3D(middle, point);
            distance = acos(distance / work->halfDistanceXZ);
            distance = work->halfDistanceXZ * njSin((s32)(10430.381f * distance));
            owner->position[1] = 0.5f * distance + owner->position[1];
            if (work->frameCounter >= work->movementFrames) {
                task->unk19[0] = 6;
                bFollowModelState->unk82 = -1;
            }
            break;
        case 1:
            bFollowModelState->roll += 30.0f;
            /* fall through */
        case 3: case 6:
            work->frameCounter++;
            if (work->frameCounter > work->firstPhaseFrames) {
                bFollowModelState->fade -= 1.0f / work->movementFrames;
                if (bFollowModelState->fade <= -1.0f) {
                    bFollowModelState->fade = -1.0f;
                    owner->position[0] = work->startPosition[0];
                    owner->position[1] = work->startPosition[1];
                    owner->position[2] = work->startPosition[2];
                    task->unk19[0] = 5;
                    work->frameCounter = 0;
                    if (bFollowModelState->targetStatus == -1) {
                        bActorPlayMotionByAction(ownerTask, 2, -1);
                    } else {
                        bActorPlayMotionByAction(ownerTask, 29, bFollowModelState->targetStatus);
                    }
                    bFollowModelState->playbackMode = 0;
                    bFollowModelState->unk82 = -1;
                    bFollowModelState->roll = 0.0f;
                }
            }
            break;
        case 2: case 7:
            work->frameCounter++;
            bFollowModelState->offsetY += 10.0f / work->firstPhaseFrames;
            if (bFollowModelState->offsetY >= 0.0f) {
                bFollowModelState->offsetY = 0.0f;
            }
            if (work->frameCounter > work->firstPhaseFrames) {
                task->unk19[0] = 6;
                bFollowModelState->playbackMode = 0;
            }
            break;
        case 4:
            if (work->affectTarget == 1) {
                work->returnPosition[0] += work->positionStep[0];
                owner->position[0] = work->returnPosition[0];
                work->returnPosition[1] += work->positionStep[1];
                owner->position[1] = work->returnPosition[1];
                work->returnPosition[2] += work->positionStep[2];
                owner->position[2] = work->returnPosition[2];
                bFollowModelState->roll -= 10.0f;
                middle[0] = work->midpoint[0];
                middle[1] = 0.0f;
                middle[2] = work->midpoint[2];
                point[0] = owner->position[0];
                point[1] = 0.0f;
                point[2] = owner->position[2];
                distance = vecDistance3D(middle, point);
                owner->position[1] += 5.0f - (0.2f * distance) * distance;
            }
            if (work->frameCounter > 10) {
                bFollowModelState->fade -= 0.2f;
                if (bFollowModelState->fade <= -1.0f) {
                    bFollowModelState->fade = -1.0f;
                    owner->position[0] = work->startPosition[0];
                    owner->position[1] = work->startPosition[1];
                    owner->position[2] = work->startPosition[2];
                    bFollowModelState->roll = 0.0f;
                    task->unk19[0] = 5;
                    work->frameCounter = 0;
                    if (bFollowModelState->targetStatus == -1) {
                        bActorPlayMotionByAction(ownerTask, 2, -1);
                    } else {
                        bActorPlayMotionByAction(ownerTask, 29, bFollowModelState->targetStatus);
                    }
                    bFollowModelState->unk82 = -1;
                }
            }
            work->frameCounter++;
            break;
        case 5:
            owner->position[1] -= 0.9f;
            owner->scale[0] -= 0.36f;
            owner->scale[1] -= 0.36f;
            owner->scale[2] -= 0.36f;
            work->frameCounter++;
            if (work->frameCounter >= 10) {
                modelActor->matrixOverride = 0;
                owner->position[0] = work->startPosition[0];
                owner->position[1] = work->startPosition[1];
                owner->position[2] = work->startPosition[2];
                owner->scale[0] = 1.0f;
                owner->scale[1] = 1.0f;
                owner->scale[2] = 1.0f;
                task->unk19[0] = 6;
                work->frameCounter = 0;
            }
            break;
        default:
            owner->position[0] = work->startPosition[0];
            owner->position[1] = work->startPosition[1];
            owner->position[2] = work->startPosition[2];
            bFollowModelState->unk82 = -1;
            break;
        }
        break;
    case 5:
        bFollowModelState->flags |= 0x02000000;
        bFollowModelState->fade += 1.0f / work->firstPhaseFrames;
        if (bFollowModelState->fade >= 0.0f) {
            bFollowModelState->fade = 0.0f;
            task->unk19[0] = 6;
        }
        break;
    case 6:
        bFollowModelState->flags |= 0x02000000;
        bFollowModelState->localAngles[1] -= 9.0f;
        if (bFollowModelState->localAngles[1] <= 0.0f) {
            bFollowModelState->localAngles[1] = 0.0f;
            task->unk19[0] = 7;
        }
        break;
    case 7:
        actor->stateFlags &= 0x7FFFFFFF;
        lbl_80347378 &= ~(1 << bFollowModelState->targetActorId);
        if (work->targetMatrix != 0) {
            memFree(work->targetMatrix);
            work->targetMatrix = 0;
        }
        bFollowModelState->movementActive = 0;
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelSpinOrbitTask(UnkTask *task)
{
    bFollowModelControl *work = task->unk24;
    bFollowModelActorView *actor = ((bFollowModelTaskWork *)work->ownerTask->unk24)->actor;
    s32 i;
    if (task->unk19[0] != 3 && actor->actionKind != work->watchedActionKind) {
        task->unk19[0] = 2;
    }
    if (bFollowModelState->flags & 0x40000000) {
        return;
    }
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        for (i = 0; i < 3; i++) {
            bFollowModelState->orbitAngles[i] += work->orbitAngles[i];
            if (work->orbitAngles[i] > 0.0f) {
                while (bFollowModelState->orbitAngles[i] >= 360.0f) {
                    bFollowModelState->orbitAngles[i] -= 360.0f;
                }
            } else {
                while (bFollowModelState->orbitAngles[i] < 0.0f) {
                    bFollowModelState->orbitAngles[i] += 360.0f;
                }
            }
        }
        break;
    case 2:
        task->unk19[0] = 3;
        break;
    case 3:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelSetBaseOffsetTask(UnkTask *task)
{
    bFollowModelControl *work = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        bFollowModelState->offsetX = work->baseOffsetX;
        bFollowModelState->baseOffsetX = work->baseOffsetX;
        bFollowModelState->offsetY = work->baseHeight;
        bFollowModelState->baseHeight = work->baseHeight;
        bFollowModelState->offsetZ = work->baseOffsetZ;
        bFollowModelState->baseOffsetZ = work->baseOffsetZ;
        bFollowModelState->offsetY = 0.0f;
        bFollowModelState->height = work->baseHeight;
        task->unk19[0] = 2;
        /* fall through */
    case 2:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelSpinLocalTask(UnkTask *task)
{
    bFollowModelControl *work = task->unk24;
    bFollowModelActorView *actor = ((bFollowModelTaskWork *)work->ownerTask->unk24)->actor;
    s32 count, i;
    if (task->unk19[0] != 3 && actor->actionKind != work->watchedActionKind) {
        if (work->watchedActionKind != 7) {
            task->unk19[0] = 2;
        } else {
            bFollowModelState->localAngles[0] = 0.0f;
            bFollowModelState->localAngles[1] = 0.0f;
            bFollowModelState->localAngles[2] = 0.0f;
            task->unk19[0] = 3;
        }
    }
    if (bFollowModelState->flags & 0x40000000) {
        return;
    }
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        bFollowModelState->localAngles[0] += work->localAngles[0];
        bFollowModelState->localAngles[1] += work->localAngles[1];
        bFollowModelState->localAngles[2] += work->localAngles[2];
        break;
    case 2:
        count = 0;
        for (i = 0; i < 3; i++) {
            if (bFollowModelState->localAngles[i] > 0.0f) {
                bFollowModelState->localAngles[i] += 10.0f;
                if (bFollowModelState->localAngles[i] >= 360.0f) {
                    bFollowModelState->localAngles[i] = 0.0f;
                    count++;
                }
            } else {
                bFollowModelState->localAngles[i] -= 10.0f;
                if (bFollowModelState->localAngles[i] <= 0.0f) {
                    bFollowModelState->localAngles[i] = 0.0f;
                    count++;
                }
            }
        }
        if (count == 3) {
            task->unk19[0] = 3;
        }
        break;
    case 3:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelTiltLocalTask(UnkTask *task)
{
    bFollowModelControl *work = task->unk24;
    bFollowModelActorView *actor = ((bFollowModelTaskWork *)work->ownerTask->unk24)->actor;
    s32 count, i;
    if (task->unk19[0] != 3 && actor->actionKind != work->watchedActionKind) {
        task->unk19[0] = 2;
    }
    switch (task->unk19[0]) {
    case 0:
        count = 0;
        for (i = 0; i < 3; i++) {
            if (bFollowModelState->localAngles[i] > work->localAngles[i]) {
                bFollowModelState->localAngles[i] -= 5.0f;
                if (bFollowModelState->localAngles[i] <= work->localAngles[i]) {
                    bFollowModelState->localAngles[i] = work->localAngles[i];
                    count++;
                }
            } else {
                bFollowModelState->localAngles[i] += 5.0f;
                if (bFollowModelState->localAngles[i] >= work->localAngles[i]) {
                    bFollowModelState->localAngles[i] = work->localAngles[i];
                    count++;
                }
            }
        }
        if (count == 3) {
            task->unk19[0] = 1;
        }
        break;
    case 2:
        count = 0;
        for (i = 0; i < 3; i++) {
            if (bFollowModelState->localAngles[i] > 0.0f) {
                bFollowModelState->localAngles[i] -= 5.0f;
                if (bFollowModelState->localAngles[i] <= 0.0f) {
                    bFollowModelState->localAngles[i] = 0.0f;
                    count++;
                }
            } else {
                bFollowModelState->localAngles[i] += 5.0f;
                if (bFollowModelState->localAngles[i] >= 0.0f) {
                    bFollowModelState->localAngles[i] = 0.0f;
                    count++;
                }
            }
        }
        if (count == 3) {
            task->unk19[0] = 3;
        }
        break;
    case 3:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelBobTask(UnkTask *task)
{
    bFollowModelControl *work = task->unk24;
    bFollowModelActorView *actor = ((bFollowModelTaskWork *)work->ownerTask->unk24)->actor;
    if (actor->actionKind != work->watchedActionKind && task->unk19[0] != 3) {
        if (work->watchedActionKind != 7) {
            task->unk19[0] = 2;
        } else {
            bFollowModelState->offsetY = 0.0f;
            bFollowModelState->bobPhase = 0;
            task->unk19[0] = 3;
        }
    }
    if (bFollowModelState->flags & 0x40000000) {
        return;
    }
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        bFollowModelState->offsetY = work->bobAmplitude * njSin(bFollowModelState->bobPhase);
        bFollowModelState->bobPhase += (s32)(182.04445f * work->bobSpeed);
        break;
    case 2:
        if (bFollowModelState->offsetY > 0.0f) {
            bFollowModelState->offsetY = work->bobAmplitude * njSin(bFollowModelState->bobPhase);
            bFollowModelState->bobPhase += 0x71C;
            if (bFollowModelState->offsetY <= 0.0f) {
                bFollowModelState->offsetY = 0.0f;
                bFollowModelState->bobPhase = 0;
                task->unk19[0] = 3;
            }
        } else {
            bFollowModelState->offsetY = work->bobAmplitude * njSin(bFollowModelState->bobPhase);
            bFollowModelState->bobPhase += 0x71C;
            if (bFollowModelState->offsetY >= 0.0f) {
                bFollowModelState->offsetY = 0.0f;
                bFollowModelState->bobPhase = 0;
                task->unk19[0] = 3;
            }
        }
        break;
    case 3:
        task->unk18 |= 0x40;
        break;
    }
}

void bFollowModelOverrideTransformTask(UnkTask *task)
{
    bFollowModelControl *work = task->unk24;
    bFollowModelActorView *actor = ((bFollowModelTaskWork *)work->ownerTask->unk24)->actor;
    s32 i;
    if (task->unk19[0] != 3) {
        if (!(bFollowModelState->flags & 0x04000000)) {
            if (actor->actionKind != work->watchedActionKind || (bFollowModelState->flags & 0x20000000)) {
                bFollowModelState->flags &= ~0x20000000;
                task->unk19[0] = 2;
            }
        } else {
            bFollowModelState->flags &= ~0x04000000;
            bFollowModelState->flags &= ~0x20000000;
            bFollowModelState->offsetX = 0.0f;
            bFollowModelState->orbitAngles[0] = 0.0f;
            bFollowModelState->localAngles[0] = 0.0f;
            bFollowModelState->offsetY = 0.0f;
            bFollowModelState->orbitAngles[1] = 0.0f;
            bFollowModelState->localAngles[1] = 0.0f;
            bFollowModelState->offsetZ = 0.0f;
            bFollowModelState->orbitAngles[2] = 0.0f;
            bFollowModelState->localAngles[2] = 0.0f;
            bFollowModelState->offsetX = bFollowModelState->baseOffsetX;
            bFollowModelState->height = bFollowModelState->baseHeight;
            bFollowModelState->bobPhase = 0;
            task->unk19[0] = 3;
        }
    }
    switch (task->unk19[0]) {
    case 0:
        bFollowModelState->offsetX = work->offsetX;
        bFollowModelState->orbitAngles[0] = work->orbitAngles[0];
        bFollowModelState->localAngles[0] = work->localAngles[0];
        bFollowModelState->offsetY = work->offsetY;
        bFollowModelState->orbitAngles[1] = work->orbitAngles[1];
        bFollowModelState->localAngles[1] = work->localAngles[1];
        bFollowModelState->offsetZ = work->offsetZ;
        bFollowModelState->orbitAngles[2] = work->orbitAngles[2];
        bFollowModelState->localAngles[2] = work->localAngles[2];
        bFollowModelState->height = work->height;
        task->unk19[0] = 1;
        work->releaseFrame = 0;
        break;
    case 2:
        if (work->releaseFrame < 5) {
            for (i = 0; i < 3; i++) {
                if (i == 0) {
                    (&bFollowModelState->offsetX)[i] -= ((&work->offsetX)[i] - (&bFollowModelState->baseOffsetX)[i]) / 5.0f;
                } else {
                    (&bFollowModelState->offsetX)[i] -= (&work->offsetX)[i] / 5.0f;
                }
                bFollowModelState->orbitAngles[i] -= work->orbitAngles[i] / 5.0f;
                bFollowModelState->localAngles[i] -= work->localAngles[i] / 5.0f;
            }
            bFollowModelState->height -= (work->height - bFollowModelState->baseHeight) / 5.0f;
        } else if (work->releaseFrame == 5) {
            bFollowModelState->bobPhase = 0;
            task->unk19[0] = 3;
        }
        work->releaseFrame++;
        break;
    case 3:
        task->unk18 |= 0x40;
        break;
    }
}

s32 fn_80065490(void)
{
    return 1;
}

/* NON_MATCHING: bFollowModelSyncTargetYaw - Owner and target pointer registers remain exchanged after a timed permuter search and three angle-pointer/declaration probes; signed angle arithmetic and wrap limits are retained. */
void bFollowModelSyncTargetYaw(UnkTask *task, UnkTask *other)
{
    bFollowModelTaskWork *target = other->unk24;
    bFollowModelTaskWork *owner = task->unk24;
    s32 *targetAngles;
    f32 targetYawDegrees, savedYawDegrees;
    s32 resetTransform;
    targetAngles = target->angles;
    switch (owner->actor->actionKind) {
    case 26: case 27: case 28:
        resetTransform = 1;
        break;
    default:
        resetTransform = 0;
        break;
    }
    if (resetTransform == 1) {
        bFollowModelState->offsetX = 0.0f;
        bFollowModelState->orbitAngles[0] = 0.0f;
        bFollowModelState->localAngles[0] = 0.0f;
        bFollowModelState->offsetY = 0.0f;
        bFollowModelState->orbitAngles[1] = 0.0f;
        bFollowModelState->localAngles[1] = 0.0f;
        bFollowModelState->offsetZ = 0.0f;
        bFollowModelState->orbitAngles[2] = 0.0f;
        bFollowModelState->localAngles[2] = 0.0f;
        bFollowModelState->height = 0.0f;
    } else if (owner->angles[1] != targetAngles[1]) {
        targetYawDegrees = 0.0054931640625f * targetAngles[1];
        savedYawDegrees = 0.0054931640625f * bFollowModelState->savedYaw;
        if (targetYawDegrees > savedYawDegrees) {
            bFollowModelState->orbitAngles[1] -= targetYawDegrees - savedYawDegrees;
            while (bFollowModelState->orbitAngles[1] < 0.0f) {
                bFollowModelState->orbitAngles[1] += 360.0f;
            }
        } else {
            bFollowModelState->orbitAngles[1] += savedYawDegrees - targetYawDegrees;
            while (bFollowModelState->orbitAngles[1] > 360.0f) {
                bFollowModelState->orbitAngles[1] -= 360.0f;
            }
        }
        owner->angles[1] = targetAngles[1];
    }
}

void bFollowModelUpdateTargetStatus(void)
{
    u32 flags = lbl_80309DE4[bFollowModelState->targetActorId]->statusFlags;
    if (flags & 0x4000) {
        bFollowModelState->targetStatus = 3;
    } else if (flags & 0x800) {
        bFollowModelState->targetStatus = 5;
    } else if (flags & 0x400) {
        bFollowModelState->targetStatus = 4;
    } else if (flags & 0x200) {
        bFollowModelState->targetStatus = 6;
    } else if (flags & 0x1000) {
        bFollowModelState->targetStatus = 7;
    } else if (flags & 0x80) {
        bFollowModelState->targetStatus = 1;
    } else {
        bFollowModelState->targetStatus = -1;
    }
}

void bFollowModelSelectTextureVariant(s16 variantIndex)
{
    bFollowModelNamePoolView *pool = &lbl_802B04C8;
    bFollowModelTextureWorkView *work = bFollowModelState->ownerTask->unk24;
    s32 textureIndex;
    switch (variantIndex) {
    case 0:
        textureIndex = bTextureFindIndexByPrefix(work->textureVariants, pool->texturePrefixes[0]);
        break;
    case 1:
        textureIndex = bTextureFindIndexByPrefix(work->textureVariants, pool->texturePrefixes[1]);
        break;
    case 2:
        textureIndex = bTextureFindIndexByPrefix(work->textureVariants, pool->texturePrefixes[2]);
        break;
    case 3:
        textureIndex = bTextureFindIndexByPrefix(work->textureVariants, pool->texturePrefixes[3]);
        break;
    case 4:
        textureIndex = bTextureFindIndexByPrefix(work->textureVariants, pool->texturePrefixes[4]);
        break;
    case 5:
    default:
        textureIndex = bTextureFindIndexByPrefix(work->textureVariants, pool->texturePrefixes[5]);
        break;
    }
    if (work->textureVariants != 0) {
        work->textureList->entries->texture = work->textureVariants->entries[(s16)textureIndex].texture;
    }
}

void bFollowModelAdvanceFrame(UnkTask *task, s16 index)
{
    bFollowModelTaskWork *owner = task->unk24;
    bFollowModelActorView *actor = owner->actor;
    f32 step = actor->descriptors[index].frameStepOrTurnRate;
    if (bFollowModelState->flags & 0x08000000) {
        step *= 0.5f;
    }
    switch (bFollowModelState->playbackMode) {
    case 2: case 3:
        if (!(actor->actionFlags & 0x20000000) || (actor->actionFlags & 0x10000000)) {
            actor->motionFrame -= step;
        }
        if ((actor->actionFlags & 0x20000000) && (actor->actionFlags & 0x08000000)) {
            if (actor->motionFrame <= actor->descriptors[index].frameStepOrTurnRate) {
                actor->motionFrame += actor->descriptors[index].frameStepOrTurnRate;
            }
        }
        break;
    case 4:
        break;
    default:
        if (!(actor->actionFlags & 0x20000000) || (actor->actionFlags & 0x10000000)) {
            actor->motionFrame += step;
        }
        if ((actor->actionFlags & 0x20000000) && (actor->actionFlags & 0x08000000)) {
            if (actor->motionFrame >= actor->descriptors[index].frameStepOrTurnRate) {
                actor->motionFrame -= actor->descriptors[index].frameStepOrTurnRate;
            }
        }
        break;
    }
    switch (bFollowModelState->playbackMode) {
    case 1:
        if (actor->motionFrame > bFollowModelState->loopEndFrame - 1.0f) {
            if (actor->descriptors[index].flags & 0x08000000) {
                actor->motionFrame = bFollowModelState->loopEndFrame - 1.0f;
            } else {
                actor->motionFrame = bFollowModelState->loopStartFrame;
            }
            actor->motionFinished = 1;
        }
        break;
    case 3:
        if (actor->motionFrame < 1.0f + bFollowModelState->loopEndFrame) {
            if (actor->descriptors[index].flags & 0x08000000) {
                actor->motionFrame = 1.0f + bFollowModelState->loopEndFrame;
            } else {
                actor->motionFrame = bFollowModelState->loopStartFrame;
            }
            actor->motionFinished = 1;
        }
        break;
    case 2:
        if (actor->motionFrame < 0.0f) {
            if (actor->descriptors[index].flags & 0x08000000) {
                actor->motionFrame = 0.0f;
            } else {
                actor->motionFrame = actor->motion->frameCount - 1.0f;
            }
            actor->motionFinished = 1;
        }
        break;
    case 0:
    default:
        if (actor->motionFrame > actor->motion->frameCount - 1.0f) {
            if (actor->descriptors[index].flags & 0x08000000) {
                actor->motionFrame = actor->motion->frameCount - 1.0f;
            } else {
                actor->motionFrame = 0.0f;
            }
            actor->motionFinished = 1;
        }
        break;
    }
    if (actor->descriptors[index].flags & 0x00800000) {
        actor->motionFinished = 1;
    }
}

#pragma dont_inline reset
static inline s32 bFollowModelMode26(s16 mode)
{
    switch (mode) {
    case 26: case 27: case 28:
        return 1;
    }
    return 0;
}

static inline s32 bFollowModelMode4(s16 mode)
{
    switch (mode) {
    case 4: case 5: case 8:
        return 1;
    }
    return 0;
}
#pragma dont_inline reset

void bFollowModelDrawAndAdvanceMotion(UnkTask *task, s16 index)
{
    f32 position[3];
    s32 angles[3];
    UnkTask *otherTask;
    bFollowModelTaskWork *work = task->unk24;
    bFollowModelTaskWork *owners[2];
    bFollowModelActorView *actor = work->actor;
    bFollowModelActorView *target;
    f32 alpha;

    otherTask = bActorGetTaskByIdOrDefault((s8)bFollowModelState->targetActorId);
    owners[1] = otherTask->unk24;
    target = owners[1]->actor;

    if (bFollowModelState->targetStatus & 3) {
        if (target->unk1F4 != 0) {
            fn_80299040(target->unk1F4);
        } else {
            fn_80299040(work->textureList);
        }
    } else {
        fn_80299040(work->textureList);
    }
    actor->drawDescriptorIndex = index;
    if (target->fade < 0.0f && !(bFollowModelState->flags & 0x10000000)) {
        actor->fade = target->fade;
    } else {
        actor->fade = bFollowModelState->fade;
    }
    owners[0] = work;
    alpha = actor->fade;
    if (!(bFollowModelState->flags & 0x02000000)) {
        vecCopy(owners[1]->position, position);
    } else {
        vecCopy(owners[0]->position, position);
    }
    if (bFollowModelMode26(actor->actionKind) == 1) {
        copyAngles(owners[1]->angles, work->angles);
    } else if (actor->actionKind != 6 && actor->actionKind != 19) {
        if (bFollowModelMode4(actor->actionKind) != 1) {
            bFollowModelSyncTargetYaw(task, otherTask);
        }
    }
    copyAngles(work->angles, angles);
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    if (bActorPushRenderParameters(&actor->fade) != 0) {
        if (actor->matrixOverride != 0) {
            njMultiMatrix(0, actor->matrixOverride);
        } else {
            njTranslate(0, position[0], position[1], position[2]);
            njRotateXYZ(0, angles[0], angles[1], angles[2]);
            njTranslate(0, 0.0f, bFollowModelState->height, 0.0f);
            njRotateY(0, (s32)(182.04445f * bFollowModelState->orbitAngles[1]));
            njTranslate(0, bFollowModelState->offsetX, bFollowModelState->offsetY, bFollowModelState->offsetZ);
            njRotateXYZ(0, (s32)(182.04445f * bFollowModelState->localAngles[0]),
                           (s32)(182.04445f * bFollowModelState->localAngles[1]),
                           (s32)(182.04445f * bFollowModelState->localAngles[2]));
            njRotateZ(0, (s32)(182.04445f * bFollowModelState->roll));
        }
        njScale(0, work->scale[0], work->scale[1], work->scale[2]);
        if (actor->actionFlags & 0x80000000) {
            if (actor->shapeMotion != 0) {
                if (alpha > -1.0f) {
                    drawObjectMotionShapeLinks(actor->drawNodes, actor->motionLinks, actor->motionFrame, &actor->motionLinks[4], work->drawFlags);
                }
            } else if ((actor->descriptors[index].flags & 0x00200000) ||
                       (actor->descriptors[actor->previousDescriptorIndex].flags & 0x00200000)) {
                if (alpha > -1.0f) {
                    drawObjectMotionLink(actor->drawNodes, actor->motionLinks, actor->motionFrame, work->drawFlags);
                }
            } else {
                if (alpha > -1.0f) {
                    drawObjectMotionLinkDuplicate(actor->drawNodes, actor->motionLinks, actor->motionFrame, work->drawFlags);
                }
            }
            actor->motionFrame += actor->blendStep;
            if (actor->motionFrame > 1.0f) {
                actor->motionFrame = 1.0f;
            }
        } else {
            if (actor->motion != 0) {
                if (actor->shapeMotion != 0) {
                    if (alpha > -1.0f) {
                        drawObjectMotionShape(actor->drawNodes, actor->motion, actor->shapeMotion, actor->motionFrame, work->drawFlags);
                    }
                } else {
                    if (alpha > -1.0f) {
                        drawObjectMotion(actor->drawNodes, actor->motion, actor->motionFrame, work->drawFlags);
                    }
                    if (actor->actionFlags & 0x02000000) {
                        bActorDrawAlphaOverlay(task, actor, work);
                    }
                }
                bFollowModelAdvanceFrame(task, index);
            } else {
                drawStaticObject(actor->drawNodes, work->drawFlags);
                actor->motionFinished = 1;
            }
        }
        bActorPopRenderParameters();
    }
    njPopMatrixEx();
    if (actor->motionFinished != 0 && (actor->actionFlags & 1)) {
        actor->actionFlags &= ~1;
        bActorPlayCurrentDescriptorMotion(task);
    }
}

#pragma dont_inline on
/* NON_MATCHING: bFollowModelSimpleActionTask - Instructions match, but the earlier nested-switch layout shifts this dispatch table's strict relocations. */
void bFollowModelSimpleActionTask(UnkTask *task)
{
    bFollowModelTaskWork *work = task->unk24;
    bFollowModelActorView *actor = work->actor;
    switch (actor->actionState) {
    case 0:
        actor->actionState = 1;
        break;
    case 1:
        actor->actionState = 2;
        break;
    case 2:
        bActorPlayCurrentDescriptorMotion(task);
        work = task->unk24;
        bCommandDispatchAll(task, work->config->commands);
        actor->actionState = 3;
        break;
    case 3:
        if (!(actor->actionFlags & 0x40000)) {
            actor->actionState = 4;
        }
        break;
    case 4:
        actor->actionComplete = 1;
        actor->actionState = 7;
        break;
    case 9:
        if (actor->unk1F8 == 0) {
            actor->actionFlags |= 0x00400000;
        } else {
            actor->unk1F8--;
        }
        return;
    }
    if (actor->actionStartDelay != 0) {
        actor->actionStartDelay--;
    }
    bFollowModelDrawAndAdvanceMotion(task, actor->descriptorIndex);
}

void bFollowModelAppearActionTask(UnkTask *task)
{
    s16 value;
    bFollowModelTaskWork *work = task->unk24;
    bFollowModelActorView *actor = work->actor;
    UnkTask *otherTask = bActorGetTaskByIdOrDefault((s8)bFollowModelState->targetActorId);
    bFollowModelActorView *target = ((bFollowModelTaskWork *)otherTask->unk24)->actor;
    s16 result;
    switch (actor->actionState) {
    case 0:
        bActorGetSlotPositionXZ(target->unk1DC, work->position, &work->position[2]);
        vecCopy(work->position, actor->savedPosition);
        if (target->unk1DC != 0) {
            work->angles[1] = lbl_803097F0[(s8)target->actorId + 2].unk4;
        }
        bActorPlayCurrentDescriptorMotion(task);
        work = task->unk24;
        bCommandDispatchAll(task, work->config->commands);
        work = task->unk24;
        result = bCommandDispatchAllForAction(task, 30, 0, work->config->commands);
        bActorLoadMovementParameters(task);
        if (lbl_80347394 != 0) {
            actor->actionState = 2;
            break;
        }
        if (result == 0) {
            if (bFollowModelState->targetStatus == -1) {
                bActorPlayMotionByAction(task, 2, -1);
            } else {
                bActorPlayMotionByAction(task, 29, bFollowModelState->targetStatus);
            }
            actor->actionState = 2;
            actor->stateFlags |= 0x80000000;
        } else {
            actor->stateFlags |= 0x10000000;
            actor->actionState = 2;
            actor->stateFlags |= 0x80000000;
        }
        /* fall through */
    case 2:
        bFollowModelState->fade += 0.05f;
        if (bFollowModelState->fade >= 0.0f) {
            bFollowModelState->fade = 0.0f;
            actor->stateFlags &= 0x7FFFFFFF;
            bFollowModelState->flags &= ~0x10000000;
            if (bActorResolveMotionTransition(task, 1, &value, -1) == 2) {
                bActorStartDescriptorMotion(task, value);
                actor->actionState = 1;
            } else {
                bActorPlayCurrentDescriptorMotion(task);
                actor->actionState = 3;
            }
        }
        break;
    case 1:
        if (bActorPollMotionBlendComplete(task) != 0) {
            bActorPlayCurrentDescriptorMotion(task);
            actor->actionState = 3;
        }
        break;
    case 3:
        actor->actionComplete = 1;
        break;
    case 4:
    default:
        break;
    }
    switch (actor->actionState) {
    case 2:
        bFollowModelDrawAndAdvanceMotion(task, actor->transitionDescriptorIndex);
        break;
    default:
        bFollowModelDrawAndAdvanceMotion(task, actor->descriptorIndex);
        break;
    }
}

/* NON_MATCHING: bFollowModelMirrorActionTask - State dispatch and temporary scheduling differ after typed-motion, result-cast, inline and single-precision expression probes; all states were reviewed. */
void bFollowModelMirrorActionTask(UnkTask *task)
{
    s16 transitionIndex;
    bFollowModelTaskWork *work = task->unk24;
    bFollowModelActorView *actor = work->actor;
    s32 controlled = 0;
    UnkTask *otherTask;
    bFollowModelTaskWork *other;
    bFollowModelActorView *target;
    s32 eligible, result;
    s16 turnFrames;
    f32 delta, currentYawDegrees, savedYawDegrees;

    if (bActorUsesActiveActionEffects((s8)actor->actorId) != 0) {
        controlled = 1;
    }
    otherTask = bActorGetTaskByIdOrDefault((s8)bFollowModelState->targetActorId);
    other = otherTask->unk24;
    target = other->actor;
    switch (actor->actionState) {
    case 0:
        actor->stateFlags &= ~0x10000000;
        actor->stateFlags &= ~0x40;
        if (controlled != 0 && lbl_8030A10C.unk68 == 0) {
            if (bAreResourceRequestsLoaded() != 0) {
                actor->actionState = 1;
            } else {
                fn_80032C68();
                break;
            }
        } else {
            actor->actionState = 1;
        }
        /* fall through */
    case 1:
        if (target->stateFlags & 0x02000000) {
            break;
        }
        actor->targetId = target->targetId;
        switch (actor->actionKind) {
        case 4: case 5: case 8:
            if (lbl_80347394 == 0) {
                if (lbl_80309730[(s8)target->targetId].unk8 != 0) {
                    bFollowModelState->flags |= 0x80000000;
                } else {
                    bFollowModelState->flags &= 0x7FFFFFFF;
                }
            }
            break;
        }
        actor->actionState = 2;
        break;
    case 2:
        eligible = 0;
        if (target->stateFlags & 0x40) {
            switch (actor->actionKind) {
            case 11: case 12: case 32:
                if (target->actionStartDelay == 0) {
                    eligible = 1;
                }
                break;
            case 15:
                if (!(target->actionFlags & 0x20000000)) {
                    eligible = 1;
                }
                break;
            default:
                eligible = 1;
                break;
            }
        }
        if ((s8)eligible != 1) {
            break;
        }
        bFollowModelState->savedYaw = work->angles[1];
        bActorLoadMovementParameters(task);
        if (bActorCopyMovementAndTurnState(otherTask, task) != 0) {
            if (actor->turnStep > 0.0f) {
                delta = actor->targetTurnYaw - actor->turnYaw;
            } else {
                delta = actor->turnYaw - actor->targetTurnYaw;
            }
            turnFrames = (s32)(f32)ceil(delta / (f32)__fabs(actor->turnStep));
            if (turnFrames > 0) {
                bFollowModelState->orbitYawStep = bFollowModelState->orbitAngles[1] / turnFrames;
            } else {
                bFollowModelState->orbitYawStep = 0.0f;
            }
            switch (bActorResolveMotionTransition(task, 3, &transitionIndex, -1)) {
            case 2:
                bActorStartDescriptorMotion(task, transitionIndex);
                actor->actionState = 6;
                break;
            case 1:
                bActorPlayMotionByAction(task, 3, -1);
                /* fall through */
            default:
                actor->actionState = 3;
                break;
            }
        } else {
            switch (actor->actionKind) {
            case 2: case 11: case 13: case 16: case 32:
                currentYawDegrees = 0.0054931640625f * work->angles[1];
                savedYawDegrees = 0.0054931640625f * bFollowModelState->savedYaw;
                if (currentYawDegrees > savedYawDegrees) {
                    bFollowModelState->orbitAngles[1] -= currentYawDegrees - savedYawDegrees;
                    while (bFollowModelState->orbitAngles[1] < 0.0f) {
                        bFollowModelState->orbitAngles[1] += 360.0f;
                    }
                } else {
                    bFollowModelState->orbitAngles[1] += savedYawDegrees - currentYawDegrees;
                    while (bFollowModelState->orbitAngles[1] > 360.0f) {
                        bFollowModelState->orbitAngles[1] -= 360.0f;
                    }
                }
                break;
            }
            switch (actor->actionKind) {
            case 4: case 5: case 8:
                if (0.0f <= bFollowModelState->orbitAngles[1] && bFollowModelState->orbitAngles[1] < 270.0f) {
                    bFollowModelState->unk34 = 90.0f + bFollowModelState->orbitAngles[1];
                } else if (270.0f <= bFollowModelState->orbitAngles[1] && bFollowModelState->orbitAngles[1] <= 360.0f) {
                    bFollowModelState->unk34 = bFollowModelState->orbitAngles[1] - 270.0f;
                } else {
                    while (bFollowModelState->orbitAngles[1] > 360.0f) {
                        bFollowModelState->orbitAngles[1] -= 360.0f;
                    }
                    while (bFollowModelState->orbitAngles[1] < 0.0f) {
                        bFollowModelState->orbitAngles[1] += 360.0f;
                    }
                    if (0.0f <= bFollowModelState->orbitAngles[1] && bFollowModelState->orbitAngles[1] < 270.0f) {
                        bFollowModelState->unk34 = 90.0f + bFollowModelState->orbitAngles[1];
                    } else if (270.0f <= bFollowModelState->orbitAngles[1] && bFollowModelState->orbitAngles[1] <= 360.0f) {
                        bFollowModelState->unk34 = bFollowModelState->orbitAngles[1] - 270.0f;
                    }
                }
                actor->actionState = 4;
                goto draw;
            }
            if (!(actor->actionKind >= 26 && actor->actionKind <= 28)) {
                if (actor->actionKind != 2 || bFollowModelState->targetStatus == -1) {
                    result = bActorResolveMotionTransition(task, actor->actionKind, &transitionIndex, actor->actionSubtype);
                } else {
                    result = bActorResolveMotionTransition(task, 29, &transitionIndex, bFollowModelState->targetStatus);
                }
            } else {
                result = 1;
            }
            if ((s8)result == 2) {
                bActorStartDescriptorMotion(task, transitionIndex);
                actor->actionState = 7;
            } else {
                if (actor->actionKind != 2 || bFollowModelState->targetStatus != -1) {
                    bActorPlayCurrentDescriptorMotion(task);
                    if (actor->actionKind >= 26 && actor->actionKind <= 28) {
                        bFollowModelState->offsetX = 0.0f;
                        bFollowModelState->orbitAngles[0] = 0.0f;
                        bFollowModelState->localAngles[0] = 0.0f;
                        bFollowModelState->offsetY = 0.0f;
                        bFollowModelState->orbitAngles[1] = 0.0f;
                        bFollowModelState->localAngles[1] = 0.0f;
                        bFollowModelState->offsetZ = 0.0f;
                        bFollowModelState->orbitAngles[2] = 0.0f;
                        bFollowModelState->localAngles[2] = 0.0f;
                        bFollowModelState->height = 0.0f;
                    }
                }
                actor->actionState = 9;
            }
        }
        if (actor->actionKind != 12) {
            break;
        }
        bActorPlayCurrentDescriptorMotion(task);
        actor->actionState = 9;
        goto state9;
    case 6:
        if (bActorPollMotionBlendComplete(task) != 0) {
            bActorPlayMotionByAction(task, 3, -1);
            actor->actionState = 3;
        }
        break;
    case 3:
        result = stepFloatToLimit(&actor->turnYaw, actor->targetTurnYaw, actor->turnStep);
        if (bFollowModelState->orbitYawStep != 0.0f) {
            stepFloatToLimit(&bFollowModelState->orbitAngles[1], 0.0f, -bFollowModelState->orbitYawStep);
        }
        if (result == 1) {
            work->angles[1] = (s32)(182.04445f * actor->targetTurnYaw);
            bFollowModelState->orbitAngles[1] = 0.0f;
            switch (actor->actionKind) {
            case 4: case 5: case 8:
                bFollowModelState->unk34 = 90.0f;
                actor->actionState = 4;
                goto draw;
            }
            switch (bActorResolveMotionTransition(task, actor->actionKind, &transitionIndex, actor->actionSubtype)) {
            case 2:
                bActorStartDescriptorMotion(task, transitionIndex);
                actor->actionState = 7;
                break;
            case 1:
                bActorPlayCurrentDescriptorMotion(task);
                /* fall through */
            default:
                actor->actionState = 9;
                break;
            }
        } else {
            work->angles[1] = (s32)(182.04445f * actor->turnYaw);
        }
        break;
    case 4:
        if (bFollowModelState->unk34 <= 0.0f) {
            bFollowModelState->unk34 = 360.0f;
        }
        if (0.0f <= bFollowModelState->orbitAngles[1] && bFollowModelState->orbitAngles[1] < 270.0f) {
            bFollowModelState->orbitAngles[1] -= bFollowModelState->unk34 / 10.0f;
            if (bFollowModelState->orbitAngles[1] <= 0.0f) {
                bFollowModelState->orbitAngles[1] += 360.0f;
            }
        } else {
            bFollowModelState->orbitAngles[1] -= bFollowModelState->unk34 / 10.0f;
            if (bFollowModelState->orbitAngles[1] <= 270.0f) {
                bFollowModelState->orbitAngles[1] = 270.0f;
                actor->actionState = 5;
            }
        }
        break;
    case 5:
        bFollowModelState->localAngles[1] += 9.0f;
        if (bFollowModelState->localAngles[1] >= 90.0f) {
            bFollowModelState->localAngles[1] = 90.0f;
            result = bActorResolveMotionTransition(task, actor->actionKind, &transitionIndex, actor->actionSubtype);
            bFollowModelState->playbackMode = 4;
            switch ((s8)result) {
            case 2:
                bActorStartDescriptorMotion(task, transitionIndex);
                actor->actionState = 7;
                break;
            case 1:
                bActorPlayCurrentDescriptorMotion(task);
                /* fall through */
            default:
                actor->actionState = 9;
                break;
            }
        }
        break;
    case 7:
        if (bActorPollMotionBlendComplete(task) != 0) {
            bActorPlayCurrentDescriptorMotion(task);
            actor->actionState = 9;
        }
        break;
    case 9:
state9:
        actor->actionStartDelay = target->actionStartDelay;
        work = task->unk24;
        actor->actionStartDelay = bActorFindActionStartDelay(task, work->config->commands);
        actor->actionState = 10;
        /* fall through */
    case 10:
        if (actor->actionStartDelay != 0) {
            actor->actionStartDelay--;
            break;
        }
        actor->actionState = 11;
        /* fall through */
    case 11:
        actor->stateFlags |= 0x10000000;
        actor->actionState = 12;
        switch (actor->actionKind) {
        case 12:
            work->angles[1] = other->angles[1];
            break;
        case 6: case 19:
            bFollowModelState->unk34 = bFollowModelState->orbitAngles[1] / 5.0f;
            break;
        }
        if (!(bFollowModelState->flags & 0x80000000) &&
            bFollowModelState->resourceIndex >= 9 && bFollowModelState->resourceIndex <= 14) {
            bStdSetCommandCategoryFilter(5);
        }
        work = task->unk24;
        bCommandDispatchAll(task, work->config->commands);
        bStdSetCommandCategoryFilter(0);
        /* fall through */
    case 12:
        if (actor->actionFlags & 0x80000000) {
            actor->actionFlags &= 0x7FFFFFFF;
            bActorPlayCurrentDescriptorMotion(task);
        }
        if (bFollowModelState->unk82 != -1) {
            break;
        }
        switch (actor->actionKind) {
        case 6: case 19:
            bFollowModelState->orbitAngles[1] -= bFollowModelState->unk34;
            if (bFollowModelState->orbitAngles[1] <= 0.0f) {
                bFollowModelState->orbitAngles[1] = 0.0f;
            }
            break;
        case 2:
            if (bFollowModelState->targetStatus == 4) {
                work->angles[1] = other->angles[1];
                bFollowModelState->orbitAngles[1] = 0.0f;
            }
            break;
        default:
            bFollowModelSyncTargetYaw(task, otherTask);
            break;
        }
        result = bActorPollActionCompletion(task);
        if ((s8)result != 0 && actor->actionKind == 12) {
            bFollowModelState->flags |= 0x20000000;
        }
        switch ((s8)result) {
        case 2:
            if (bFollowModelState->targetStatus == -1) {
                result = bActorResolveMotionTransition(task, 2, &transitionIndex, -1);
            } else {
                result = bActorResolveMotionTransition(task, 29, &transitionIndex, bFollowModelState->targetStatus);
            }
            switch ((s8)result) {
            case 1: case 2:
                if (bFollowModelState->targetStatus == -1) {
                    bActorPlayMotionByAction(task, 2, -1);
                } else {
                    bActorPlayMotionByAction(task, 29, bFollowModelState->targetStatus);
                }
                actor->actionState = 13;
                break;
            default:
                actor->actionState = 17;
                break;
            }
            break;
        case 1:
            actor->actionState = 17;
            break;
        }
        break;
    case 13: case 17:
        if (!(actor->actionFlags & 0x80000)) {
            if (actor->stateFlags & 0x4000) {
                actor->stateFlags &= ~0x4000;
            }
        } else {
            actor->actionFlags &= ~0x80000;
        }
        if (!(actor->actionFlags & 0x40000)) {
            if (bCameraGetBattlePhaseMode() != 5) {
                actor->actionComplete = 1;
                switch (actor->actionKind) {
                case 4: case 5: case 8: case 16:
                    if (actor->actionState == 13) {
                        actor->actionState = 15;
                    } else {
                        actor->actionState = 16;
                    }
                    goto draw;
                }
                actor->actionState = 14;
            } else {
                actor->actionState = 14;
            }
        } else {
            actor->actionFlags |= 0x10;
            actor->actionState = 16;
        }
        break;
    case 16:
        if (bFollowModelState->targetStatus == -1) {
            result = bActorResolveMotionTransition(task, 2, &transitionIndex, -1);
        } else {
            result = bActorResolveMotionTransition(task, 29, &transitionIndex, bFollowModelState->targetStatus);
        }
        if ((s8)result != 0) {
            bActorStartDescriptorMotion(task, transitionIndex);
            actor->actionState = 8;
        } else {
            actor->actionState = 14;
        }
        break;
    case 8:
        if (bActorPollMotionBlendComplete(task) != 0) {
            if (bFollowModelState->targetStatus == -1) {
                bActorPlayMotionByAction(task, 2, -1);
            } else {
                bActorPlayMotionByAction(task, 29, bFollowModelState->targetStatus);
            }
            actor->actionState = 15;
        }
        break;
    case 14: case 15:
        actor->actionFlags |= 0x20000;
        break;
    }
draw:
    switch (actor->actionState) {
    case 0:
        bFollowModelDrawAndAdvanceMotion(task, actor->previousDescriptorIndex);
        break;
    case 3: case 13: case 15:
        bFollowModelDrawAndAdvanceMotion(task, actor->transitionDescriptorIndex);
        break;
    default:
        if (actor->actionFlags & 1) {
            bFollowModelDrawAndAdvanceMotion(task, actor->transitionDescriptorIndex);
        } else {
            bFollowModelDrawAndAdvanceMotion(task, actor->descriptorIndex);
        }
        break;
    }
    if ((lbl_803472F4 & 0x10000000) && controlled != 0) {
        bIsPresentationWorkIdle();
    }
}

/* NON_MATCHING: bFollowModelFindActionDescriptor - Parallel table scans and callback dispatch allocate differently after loop-counter, return-width and duplicated-case probes. */
s32 bFollowModelFindActionDescriptor(bFollowModelTaskWork *work, s16 actionKind, s16 actionSubtype, s8 queryOnly)
{
    bFollowModelActorView *actor = work->actor;
    bFollowModelActionDescriptor *motions = actor->descriptors;
    bFollowModelActionDescriptor *entry = motions;
    s32 descriptorIndex = 0;
    for (; entry->category != 3; entry++, descriptorIndex++) {
        if (actionKind == motions[descriptorIndex].actionKind) {
            switch (actionKind) {
            case 24: case 25: case 29: case 30:
                if (actionSubtype != motions[descriptorIndex].actionSubtype) {
                    break;
                }
                if (queryOnly == 0) {
                    actor->actionCallback = bModelActionCallbacks[motions[(s16)descriptorIndex].callbackKind];
                }
                return descriptorIndex;
            default:
                if (queryOnly == 0) {
                    actor->actionCallback = bModelActionCallbacks[motions[(s16)descriptorIndex].callbackKind];
                }
                return descriptorIndex;
            }
        }
    }
    if (actionKind == 14 && queryOnly == 0) {
        actor->actionCallback = bModelActionCallbacks[13];
        return 0;
    }
    if (actionKind == 37 && queryOnly == 0) {
        actor->actionCallback = bModelActionCallbacks[14];
        return 0;
    }
    return -1;
}

#pragma dont_inline reset
/* NON_MATCHING: bFollowModelTryMirrorTargetAction - Mode dispatch and stack temporaries differ after range/switch-predicate and inline probes; transition rejection and fallback paths are retained. */
s32 bFollowModelTryMirrorTargetAction(UnkTask *task)
{
    s16 actionSubtype = -1, actionKind;
    char message[0x40];
    bFollowModelTaskWork *work = task->unk24;
    bFollowModelActorView *actor = work->actor;
    UnkTask *otherTask = bActorGetTaskByIdOrDefault((s8)bFollowModelState->targetActorId);
    bFollowModelActorView *target = ((bFollowModelTaskWork *)otherTask->unk24)->actor;
    s16 index, result;
    s32 shouldChange;

    if (actor->actionKind == 12 && target->unk20 == 51 && !(bFollowModelState->flags & 0x04000000)) {
        index = bFollowModelFindActionDescriptor(work, 2, 0, 0);
        bFollowModelState->flags |= 0x04000000;
        if (index >= 0) {
            actor->previousActionKind = actor->actionKind;
            actor->actionKind = 2;
            actor->actionState = 0;
            actor->previousDescriptorIndex = actor->descriptorIndex;
            actor->descriptorIndex = index;
            actor->actionComplete = 0;
            actor->actionFlags &= 0x7FFFFFFF;
            bActorPlayCurrentDescriptorMotion(task);
        }
        return 0;
    }
    if (bFollowModelMode26(target->actionKind) == 1 && bFollowModelMode26(actor->actionKind) == 0) {
        bFollowModelState->flags &= ~0x04000000;
    } else {
        bFollowModelState->flags &= ~0x04000000;
        if (actor->actionComplete == 0 || bFollowModelState->movementActive == 1) {
            return 0;
        }
        if (actor->actionKind == target->actionKind && target->actionComplete != 0) {
            return 0;
        }
        if (actor->actionKind == 12 && (target->actionKind == 11 || target->actionKind == 32)) {
            return 0;
        }
        if (bFollowModelState->flags & 0x40000000) {
            if (target->actionKind != 14 && bFollowModelMode26(target->actionKind) != 1) {
                return 0;
            }
        }
    }
    if (actor->actionFlags & 0x40000000) {
        actionKind = target->actionKind;
        switch (actionKind) {
        case 21: case 22: case 23: case 24: case 25:
            actionKind = 16;
            actionSubtype = -1;
            break;
        case 29: case 30:
            actionSubtype = target->unk1A;
            break;
        default:
            actionSubtype = -1;
            break;
        }
    } else {
        actionKind = target->actionKind;
        if ((actor->actionKind == 11 || actor->actionKind == 32) && actionKind != actor->actionKind) {
            actor->actionFlags &= ~0x20;
        }
        switch (actionKind) {
        case 9: case 10:
            actionKind = 2;
            break;
        case 4: case 5:
            if (bActorUsesStatusReactionOverride(otherTask) == 1) {
                actionKind = 2;
            }
            break;
        case 11: case 32:
            if (bActorUsesStatusReactionOverride(otherTask) == 1) {
                actionKind = 2;
            } else if (target->unk50 & 0x40000000) {
                actionKind = 11;
            } else {
                result = fn_8001552C(target);
                switch (result) {
                case 1:
                    actor->actionFlags |= 0x20;
                    actionKind = 2;
                    break;
                case 2:
                    actionKind = 12;
                    break;
                default:
                    switch (target->actionState) {
                    case 2: case 4: case 6:
                        actionKind = 2;
                        break;
                    default:
                        if (target->unkF4 & 0x80000000) {
                            actionKind = 12;
                        }
                        break;
                    }
                    break;
                }
            }
            break;
        case 21: case 22: case 23: case 24: case 25:
            actionKind = 16;
            actionSubtype = -1;
            break;
        case 29:
            break;
        case 30:
            actionSubtype = bActorGetStatusActionSubtype(target);
            if (actionSubtype >= 35 && actionSubtype <= 37) {
                actionKind = 2;
            }
            break;
        default:
            actionSubtype = -1;
            break;
        }
    }
    if (actor->actionKind == 14 && actionKind != 15) {
        sprintf(message, lbl_802B0610);
        return 0;
    }
    if (lbl_80347394 == 0 && bFollowModelMode26(actor->actionKind) == 1) {
        return 0;
    }
    index = bFollowModelFindActionDescriptor(work, actionKind, actionSubtype, 1);
    if (index >= 0) {
        bActorSubstituteSharedMotionAction(&actionKind, &actionSubtype, task);
    }
    index = bFollowModelFindActionDescriptor(work, actionKind, actionSubtype, 0);
    if (index < 0) {
        switch (actionKind) {
        case 5: case 8:
            actionKind = 4;
            break;
        case 19:
            actionKind = 6;
            break;
        }
        index = bFollowModelFindActionDescriptor(work, actionKind, actionSubtype, 0);
    }
    if (index >= 0) {
        shouldChange = 0;
        if (actor->actionKind != actionKind) {
            shouldChange = 1;
        }
        if (actor->descriptors[index].flags & 0x04000000) {
            shouldChange = 1;
        }
        if ((actor->descriptors[index].flags & 0x01000000) && (actor->actionFlags & 0x20000)) {
            shouldChange = 1;
        }
        if (shouldChange != 0) {
            actor->targetId = target->targetId;
            actor->previousActionKind = actor->actionKind;
            actor->actionKind = actionKind;
            actor->actionSubtype = actionSubtype;
            actor->actionState = 0;
            actor->previousDescriptorIndex = actor->descriptorIndex;
            actor->descriptorIndex = index;
            if (actor->actionKind != 2) {
                actor->actionComplete = 0;
            }
            switch (actor->actionKind) {
            case 4: case 5: case 8:
                target->actionFlags |= 0x80000;
                break;
            }
            actor->actionFlags &= ~0x20000;
            return 1;
        }
    }
    if (actor->actionFlags & 0x8000) {
        actor->actionFlags &= ~0x8000;
    }
    return 0;
}

#pragma dont_inline on
/* NON_MATCHING: bFollowModelTask - Resource-list copying and register allocation differ after array-loop and aggregate-copy probes; setup, callback and teardown paths are retained. */
void bFollowModelTask(UnkTask *task)
{
    f32 point[3];
    bFollowModelResourceNameList names;
    bFollowModelTaskWork *work = task->unk24;
    bFollowModelActorView *actor = work->actor;
    bFollowModelActorView *current;
    bFollowModelTaskWork *other;
    UnkTask *otherTask;
    UnkTaskCallback callback;
    s16 index;
    s32 i;
    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        nodeCloneTree(work->config->modelNodes, &actor->drawNodes);
        nodeCloneTree(work->config->modelNodes, &actor->clonedNodes);
        actor->modelHeight = bActorGetModelHeight(actor->actorId, point);
        actor->actionKind = 1;
        current = work->actor;
        index = bFollowModelFindActionDescriptor(work, current->actionKind, 0, 0);
        if (index >= 0) {
            current->previousActionKind = current->actionKind;
            current->actionState = 0;
            current->previousDescriptorIndex = current->descriptorIndex;
            current->descriptorIndex = index;
            current->actionComplete = 0;
        }
        actor->actionComplete = 0;
        work->drawFlags = 2;
        actor->unk178 &= ~0x700;
        actor->unk174 |= 0x4000;
        fn_802A75B0(0.2f, 0.8f);
        memAllocFilled(&bFollowModelState, 0x98, 0);
        bFollowModelState->movementActive = 0;
        bFollowModelState->unk82 = -1;
        bFollowModelState->ownerTask = task;
        bFollowModelState->fade = -1.0f;
        actor->stateFlags |= 0x80000000;
        bFollowModelState->flags |= 0x10000000;
        bFollowModelState->modelActorId = (s8)actor->actorId;
        bFollowModelState->targetStatus = -1;
        names = bFollowModelResourceNames.resources;
        for (i = 0; i < 16; i++) {
            if (strcmp(work->config->resourceName, names.names[i]) == 0) {
                bFollowModelState->resourceIndex = i;
                break;
            }
        }
        break;
    case 1:
        i = 0;
        if (lbl_80347394 == 0) {
            for (; lbl_80309DCC[i] != 2; i++) {
            }
            bFollowModelState->targetActorId = i;
            index = lbl_80309DE4[i]->textureVariant;
        } else {
            for (; lbl_80309E24[i] != 0; i++) {
            }
            bFollowModelState->targetActorId = i - 1;
            bActorGetWorldPositionById(work->position, (s8)bFollowModelState->targetActorId);
            bActorGetAnglesById(work->angles, (s8)bFollowModelState->targetActorId);
            index = 1;
        }
        bFollowModelSelectTextureVariant(index);
        task->unk19[0] = 2;
        /* fall through */
    case 2:
        if (lbl_80347394 == 0) {
            bFollowModelUpdateTargetStatus();
            bFollowModelSelectTextureVariant(lbl_80309DE4[bFollowModelState->targetActorId]->textureVariant);
        }
        bFollowModelTryMirrorTargetAction(task);
        if (actor->actionKind == 7) {
            otherTask = bActorGetTaskByIdOrDefault((s8)bFollowModelState->targetActorId);
            other = otherTask->unk24;
            if ((bFollowModelState->targetStatus & 3) && other->actor->unk1F4 != 0) {
                bFollowModelState->flags |= 0x40000000;
                bFollowModelState->playbackMode = 4;
            } else {
                bFollowModelState->flags &= ~0x40000000;
                bFollowModelState->playbackMode = 0;
            }
        }
        work = task->unk24;
        current = work->actor;
        callback = actor->actionCallback;
        otherTask = bActorGetTaskByIdOrDefault((s8)bFollowModelState->targetActorId);
        other = otherTask->unk24;
        if (current->stateFlags & 0x80) {
            if (!(other->actor->stateFlags & 0x80)) {
                vecCopy(other->position, work->position);
                current->stateFlags &= ~0x80;
            }
        } else if (other->actor->stateFlags & 0x80) {
            vecCopy(other->position, work->position);
            current->stateFlags |= 0x80;
        }
        callback(task);
        if (actor->actionFlags & 0x00400000) {
            task->unk19[0] = 3;
        }
        break;
    case 3:
        bActorUnregisterTask(task);
        memFree(actor);
        fn_802A75B0(0.5f, 0.2f);
        task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: bFollowModelCreateFromStdTable - Register assignment and final store order differ after declaration-order and typed-template-copy probes. */
void bFollowModelCreateFromStdTable(bModelStdTableView *command)
{
    bFollowModelTaskWork *work;
    bFollowModelActionDescriptor *descriptors = command->descriptors;
    bFollowModelLoadContextView *loadContext = command->loadContext;
    s16 index = bActionFindInitialDescriptorIndex(descriptors);
    UnkTask *task;
    bFollowModelActorView *actor;
    s8 actorSlot;
    while (index < 0) {
    }
    task = taskCreateAfterCurrent(lbl_803475A8, bModelActionCallbacks[descriptors[index].callbackKind]);
    memAllocFilled(&task->unk24, 0x58, 0);
    work = task->unk24;
    *(bFollowModelTemplateView *)work = *loadContext->modelTemplate;
    memAllocFilled(&work->actor, 0x29C, 0);
    actor = work->actor;
    actor->descriptors = descriptors;
    actor->turnRate = descriptors[index].frameStepOrTurnRate;
    actor->moveSpeed = descriptors[index].blendDurationOrMoveSpeed;
    if (lbl_80347394 == 0) {
        lbl_80309E24[12] = task;
        actor->actorId = 12;
        actor->unk2 = 0;
    } else {
        for (actorSlot = 0; actorSlot < 12; actorSlot++) {
            if (lbl_80309E24[actorSlot] == 0) {
                lbl_80309E24[actorSlot] = task;
                actor->actorId = actorSlot;
                actor->unk2 = 0;
                break;
            }
        }
    }
}

/* NON_MATCHING: bStdDispatchModelCreation - Compiler removes a redundant upper-range branch after signed/unsigned-key and explicit-default probes. */
void bStdDispatchModelCreation(bModelStdTableView *command)
{
    s32 commandKey = command->commandId;
    s16 category = command->category;
    if ((s16)commandKey >= 0) {
        commandKey = (s32)(((u32)category << 16) | commandKey);
        switch (commandKey) {
        case 0:
            bStageCreateGroupModels(command);
            break;
        case 1:
            bStageSpawnRequestTasks(command);
            break;
        case 2:
            bStageCreateNodeWaveTask(command);
            break;
        case 3:
            bStageCreateNodeUvScrollTask(command);
            break;
        case 0x10000:
            bFollowModelCreateFromStdTable(command);
            break;
        default:
            break;
        }
    }
}

/* [V] Short resource keys required by the lookup in bFollowModelTask, and part
 * names required by bFollowModelSelectTextureVariant. Pool extents checked in the reference TU. */
const char bFollowModelResourceName01[] = "MA011.MLD";
const char bFollowModelResourceName02[] = "MA012.MLD";
const char bFollowModelResourceName03[] = "MA013.MLD";
const char bFollowModelResourceName04[] = "MA014.MLD";
const char bFollowModelResourceName05[] = "MA015.MLD";
const char bFollowModelResourceName06[] = "MA016.MLD";
const char bFollowModelResourceName07[] = "MA017.MLD";
const char bFollowModelResourceName08[] = "MA018.MLD";
const char bFollowModelResourceName09[] = "MA019.MLD";
const char bFollowModelResourceName10[] = "MA020.MLD";
const char bFollowModelResourceName11[] = "MA021.MLD";
const char bFollowModelResourceName12[] = "MA022.MLD";
const char bFollowModelResourceName13[] = "MA023.MLD";
const char bFollowModelResourceName14[] = "MA024.MLD";
const char bFollowModelResourceName15[] = "MA025.MLD";
__declspec(section ".rodata") const bFollowModelNameTable bFollowModelResourceNames = {
    {{ (char *)&lbl_802B04C8, (char *)bFollowModelResourceName01, (char *)bFollowModelResourceName02,
      (char *)bFollowModelResourceName03, (char *)bFollowModelResourceName04, (char *)bFollowModelResourceName05,
      (char *)bFollowModelResourceName06, (char *)bFollowModelResourceName07, (char *)bFollowModelResourceName08,
      (char *)bFollowModelResourceName09, (char *)bFollowModelResourceName10, (char *)bFollowModelResourceName11,
      (char *)bFollowModelResourceName12, (char *)bFollowModelResourceName13, (char *)bFollowModelResourceName14,
      (char *)bFollowModelResourceName15 }},
    { "tw010003", "tw010000", "tw010001", "tw010004", "tw010002", "tw010005" }
};
