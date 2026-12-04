#include "game/field/map_save_menu_and_ship_enemy.h"

extern s32 lbl_803473B0, lbl_803473B4, lbl_803473C4, lbl_80347508;
extern UnkTask *lbl_803475A0;
extern struct { s32 unknown0, sceneId; } lbl_80311AC0;
extern struct { u8 unknown0[0x2C]; s8 saveMenuMode; } lbl_80310A1C;
extern const char lbl_802B32E8[];
extern s32 mapGetRumbleControllerPort(void);
extern s32 padRumbleStop(s32 handle);
extern void fadeStartOut(f32 duration);
extern void fadeStartIn(f32 duration);
extern void cameraRequestHoldCurrentPose(void);
extern void sndScaleAllSequenceVolumes(s32 value);
extern void sndApplyStoredSeqVolumes(void);
extern void fn_800E3540(void);
extern void saveMenuCreateSaveTask(UnkTask *task, u16 value);
extern void taskSetPriorityLimit(s32 order);
extern void taskRequestDestroy(UnkTask *task);
extern UnkTask *taskCreateAfterParent(UnkTask *parent, UnkTaskCallback callback);
extern void *fn_801E1C7C(u32 size);
extern void *fn_801E1A74(s32 heap, u32 size);
extern void memFree(void *memory);
extern void *memset(void *memory, s32 value, u32 size);
extern s32 strncmp(const char *a, const char *b, u32 size);
extern void debugPrintf(const char *format, ...);
extern void texLoadTexList(void *resource);
extern void texListRelease(void *resource, s32 value);
extern s32 scptTskInit(UnkTask *task);
extern UnkTask *mldFindTaskById(u32 id);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern s32 scptTskUpdateActor(EnemyActor *actor);
extern void scptTskReleaseActor(EnemyActor *actor);
extern void scptTskSetActorCallback(EnemyActor *actor, s32 slot,
                        s32 (*callback)(EnemyActor *, void *));
/* [V] Slot 1 is tested at 8015E9D8. The wrapper forwards E0E4C's
 * advanced destination pointer in r3, so its result must be retained. */
extern s32 sbCopyEnemyParentPose(EnemyActor *actor, void *script);
extern void sbResetEnemyTrajectoryLayout(EnemyActor *actor);
extern void sbBindTrajectoryActor(s32 slot, EnemyActor *actor, sbEnemyLayoutStorage *context,
                       void (*callback)(EnemyActor *));
extern void sbSetShipMatrixPair(s32 slot, EnemyMatrix *model, EnemyMatrix *world);
extern void sbBuildAttachedActorMatrix(EnemyMatrix *parent, EnemyActor *actor,
                       EnemyVector *offset, s32 *angles, EnemyMatrix *out);
extern void sbDrawActorWithMatrix(EnemyActor *actor, EnemyMatrix *matrix);
extern void sbDrawAnimatedActorWithMatrix(EnemyActor *actor, EnemyMatrix *matrix);
extern void njUnitMatrix(EnemyMatrix *matrix);
extern void taskApplyTransformToMatrix(EnemyMatrix *matrix, UnkTask *task);
extern void sbUpdateActorEffectTransform(sbEnemyLayoutStorage *context, EnemyMatrix *matrix);
extern void sbUpdateActorLayout(sbEnemyLayoutStorage *context);
extern void sbSampleShipTrackPose(EnemyPose *pose, s32 slot, f32 time);
extern f32 njScalor(EnemyVector *vector);
extern void workApplyTransformToMatrix(EnemyMatrix *matrix, EnemyActor *actor);
extern void sbSampleActorMotionPose(EnemyActor *actor, EnemyActor *out);

/* [V] Both eight-byte objects are loaded with lfs at their first word. */
const EnemyLiteral mapSaveMenuFadeDuration = {32.0};
const f32 sbEnemyTrackCurrentFrameOffset = 0.0f;
const f32 sbEnemyTrackNextFrameOffset = 1.0f;
const EnemyLiteral sbEnemyTrackPreviousFrameOffset = {-0.0078125};
UnkTask *mapSaveMenuTransitionTasks[2];

/* NON_MATCHING: mapUpdateSaveMenuTransition - pass 1: switch and wait-loop scheduling differ in the first form; all states and signed transition-byte narrowing reviewed. */
void mapUpdateSaveMenuTransition(UnkTask *task)
{
    s32 rumblePort, rumbleResult;
    u16 saveMenuMode;
    if (task->unk19[0] > 1U) {
        rumblePort = mapGetRumbleControllerPort();
        if (rumblePort != -1) {
            do {
                rumbleResult = padRumbleStop(rumblePort);
            } while (rumbleResult != 0 && rumbleResult != -2);
        }
    }
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (lbl_803473B4 == 1) {
            fadeStartOut(mapSaveMenuFadeDuration.singles[0]);
            task->unk19[0] = 2;
        }
        break;
    case 2:
        if (lbl_80347508 != 1) task->unk19[0] = 3;
        break;
    case 3:
        cameraRequestHoldCurrentPose();
        sndScaleAllSequenceVolumes(-31);
        fn_800E3540();
        if (lbl_803473B0 == 1) saveMenuMode = 60;
        else saveMenuMode = (u16)lbl_80310A1C.saveMenuMode;
        saveMenuCreateSaveTask(lbl_803475A0, saveMenuMode);
        if (lbl_80311AC0.sceneId != 99) taskSetPriorityLimit(task->unk14);
        task->unk19[0] = 4;
        break;
    case 4:
        if (lbl_803473C4 == 1) {
            fadeStartIn(mapSaveMenuFadeDuration.singles[0]);
            task->unk19[0] = 5;
        }
        cameraRequestHoldCurrentPose();
        break;
    case 5:
        sndApplyStoredSeqVolumes();
        if (lbl_80311AC0.sceneId != 99) taskSetPriorityLimit(0x7FFFFFFF);
        lbl_803473B4 = 0;
        task->unk19[0] = 1;
        break;
    case 0xFF:
        task->unk18 |= 0x40;
        break;
    }
}

void mapRequestSaveMenuFromPause(void)
{
    lbl_803473B4 = 1;
    lbl_803473B0 = 1;
}

/* NON_MATCHING: mapRequestSaveMenu - pass 1: explicit forwarded return contract retains an extra load of one after two forms. */
s32 mapRequestSaveMenu(void)
{
    s32 result = 1;
    lbl_803473B4 = result;
    lbl_803473B0 = 0;
    return result;
}

void mapDestroySaveMenuTransitionTask(void)
{
    if (mapSaveMenuTransitionTasks[0] != 0) taskRequestDestroy(mapSaveMenuTransitionTasks[0]);
    mapSaveMenuTransitionTasks[0] = 0;
}

void mapCreateSaveMenuTransitionTask(void)
{
    lbl_803473B4 = 0;
    lbl_803473B0 = 0;
    mapSaveMenuTransitionTasks[0] = taskCreateAfterParent(lbl_803475A0, mapUpdateSaveMenuTransition);
    mapSaveMenuTransitionTasks[0]->unk24 = fn_801E1C7C(0x20);
}

/* NON_MATCHING: sb_ene_partsxx - pass 2: diagnostic address formation differs after the bounded permuter and three manual forms; initialization, fallthrough and cleanup reviewed. */
void sb_ene_partsxx(UnkTask *task)
{
    EnemyMatrix matrix;
    EnemyActor *actor = task->unk24;
    EnemyActor *parent;
    UnkTask *parentTask;
    EnemyPartsState *parts;
    EnemyArguments *arguments;
    u32 parentId;
    const char *diagnostic = lbl_802B32E8;
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        texLoadTexList(actor->resource);
        scptTskInit(task);
        task->unk19[0] = 1;
        break;
    case 1:
        arguments = actor->definition->arguments;
        if (arguments->count > 14) parentId = arguments->parentId;
        else parentId = 0;
        parentTask = mldFindTaskById(parentId);
        actor->parentTask = parentTask;
        if (parentTask == 0) debugPrintf(lbl_802B32E8, actor->id);
        task->unk19[0] = 2;
        parent = actor->parentTask->unk24;
        if (strncmp(parent->definition->name, diagnostic + 0x1C, 8) != 0) {
            parent = actor->parentTask->unk24;
            debugPrintf(diagnostic + 0x28, parent->definition->name);
        }
        parts = fn_801E1A74(1, sizeof(EnemyPartsState));
        memset(parts, 0, sizeof(EnemyPartsState));
        actor->state = parts;
        parent = actor->parentTask->unk24;
        parts->parentState = parent->state;
        /* fallthrough */
    case 2:
        parts = actor->state;
        sbBuildAttachedActorMatrix(&parts->parentState->worldMatrix, actor, 0, 0, &matrix);
        if (scptTskUpdateActor(task->unk24) == 0) {
            if (actor->motion != 0) sbDrawAnimatedActorWithMatrix(actor, &matrix);
            else sbDrawActorWithMatrix(actor, &matrix);
        }
        break;
    case 0xFF:
        memFree(actor->state);
        scptTskReleaseActor(task->unk24);
        if (actor->resource != 0) texListRelease(actor->resource, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

/* NON_MATCHING: sb_enemyxx - pass 1: first typed form leaves stack/register scheduling differences; both update paths and initialized local pose reviewed against callees. */
void sb_enemyxx(UnkTask *task)
{
    EnemyActor motionPose;
    EnemyVector frameDisplacement;
    EnemyActor *actor = task->unk24;
    EnemyState *state;
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        texLoadTexList(actor->resource);
        actor->control = fn_801E1A74(1, sizeof(sbEnemyControl));
        state = fn_801E1A74(1, sizeof(EnemyState));
        memset(state, 0, sizeof(EnemyState));
        actor->state = state;
        sbBindTrajectoryActor(1, actor, &state->layout, sbResetEnemyTrajectoryLayout);
        sbSetShipMatrixPair(1, &state->modelMatrix, &state->worldMatrix);
        scptTskInit(task);
        scptTskSetActorCallback(actor, 1, sbCopyEnemyParentPose);
        task->unk19[0] = 1;
        break;
    case 1:
        state = actor->state;
        if (scptTskUpdateActor(actor) == 1) {
            njUnitMatrix(&state->worldMatrix);
            taskApplyTransformToMatrix(&state->worldMatrix, task);
        } else if (actor->control->active != 0) {
            if (actor->motion != 0) sbDrawAnimatedActorWithMatrix(actor, &state->modelMatrix);
            else sbDrawActorWithMatrix(actor, &state->modelMatrix);
            sbUpdateActorEffectTransform(&state->layout, &state->worldMatrix);
            sbUpdateActorLayout(&state->layout);
            sbSampleShipTrackPose(&actor->pose, 1, sbEnemyTrackCurrentFrameOffset);
            sbSampleShipTrackPose(&state->samples[0], 1, sbEnemyTrackNextFrameOffset);
            sbSampleShipTrackPose(&state->samples[1], 1, sbEnemyTrackCurrentFrameOffset);
            sbSampleShipTrackPose(&state->samples[2], 1, sbEnemyTrackPreviousFrameOffset.singles[0]);
            frameDisplacement.x = state->samples[1].position.x - state->samples[2].position.x;
            frameDisplacement.y = state->samples[1].position.y - state->samples[2].position.y;
            frameDisplacement.z = state->samples[1].position.z - state->samples[2].position.z;
            state->frameTravelDistance = njScalor(&frameDisplacement);
            njUnitMatrix(&state->worldMatrix);
            workApplyTransformToMatrix(&state->worldMatrix, actor);
            if (actor->motion != 0) {
                /* [V] sbSampleActorMotionPose writes every position/angle read by C6C. */
                sbSampleActorMotionPose(actor, &motionPose);
                workApplyTransformToMatrix(&state->worldMatrix, &motionPose);
            }
            njUnitMatrix(&state->modelMatrix);
            workApplyTransformToMatrix(&state->modelMatrix, actor);
            sbSetShipMatrixPair(1, &state->modelMatrix, &state->worldMatrix);
        }
        break;
    case 0xFF:
        memFree(actor->state);
        actor->state = 0;
        memFree(actor->control);
        scptTskReleaseActor(task->unk24);
        if (actor->resource != 0) texListRelease(actor->resource, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}
