#include "game/ship_battle/sb_scene.h"
#include "game/memory.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

typedef struct sbFieldLocationView { u32 unk0; s32 scriptNumber; u8 unk8[4]; } sbFieldLocationView;
typedef struct sbScriptStatusView {
    u8 unk0[0x100];
    s8 clockRunning, phaseState, menuAccepted;
    u8 unk103[2];
    s8 playerHpPercent, enemyHpPercent, turnCount, phaseInTurn, unk109;
    u8 unk10A;
    s8 activeShipSide;
    u8 unk10C;
    s8 unk10D;
    u8 unk10E[0x12];
} sbScriptStatusView;
typedef struct sbFlagWordsView { u32 words[64]; } sbFlagWordsView;
typedef struct sbSceneState { u8 unk0[0xC5C]; s32 unkC5C; } sbSceneState;
typedef struct sbSceneSlotView { u32 phaseCount, totalFrames; void *phases; } sbSceneSlotView;
typedef struct sbNametagBindingView { u32 resource, objectId; } sbNametagBindingView;
typedef struct sbSceneCourse { u8 unk0[0x2E]; s16 unk2E; u8 unk30[0xE]; } sbSceneCourse;
typedef struct sbStatusPanelInit { u32 resource, textureIndex; u16 panelIndex; u8 unkA[2]; s32 maxHp, currentHp; } sbStatusPanelInit;
typedef union sbEnemyDefinitionIdList { s32 values[8]; f64 alignment; } sbEnemyDefinitionIdList;
/* [V] The existing pool is addressed at +58, +7C and +88 in 80129CA8.
 * The last diagnostic remains an external string reference. */
typedef struct sbNameStringPool {
    u8 unk0[0x58];
    char enemyModelPrefix[9];
    u8 unk61[0x1B];
    char playerModelPrefix[9];
    u8 unk85[3];
    char unknownShipModelFormat[0x18];
} sbNameStringPool;

extern sbFieldLocationView lbl_80311AC0;
extern sbScriptStatusView lbl_80310A1C;
extern sbFlagWordsView lbl_80310B3C;
extern sbSceneState lbl_8030CEA0;
extern sbCameraParametersView lbl_8031191C;
extern sbNameStringPool lbl_802B3388;
extern sbShipEntry lbl_80308EF8[8];
extern sbSceneSlotView lbl_80308F98[32];
extern sbNametagBindingView lbl_80308EB8[8];
extern sbScenePhaseView *lbl_803472A4;
extern sbSceneScheduleView *lbl_803472A8;
extern sbSceneCourse *lbl_8034727C;
extern u32 *lbl_803472CC;
extern UnkTask *lbl_803472A0, *lbl_80347454, *lbl_80347588;
extern sbActorWorkView *lbl_80347450;
extern s32 lbl_80347280, lbl_80347284, lbl_80347288, lbl_8034728C, lbl_80347290, lbl_80347294;
extern s32 lbl_8034729C, lbl_803472AC, lbl_803472B0, lbl_803472B4, lbl_803472C0, lbl_803472C4;
extern s32 lbl_803472C8, lbl_803472D0, lbl_803472D4, lbl_803472D8;
extern s32 lbl_803473EC, lbl_803473E8, lbl_803473AC;
extern f32 lbl_803472E0, lbl_803472DC;
extern void memCopy(void *dst, void *src, u32 size);
extern void scptTskInit(UnkTask *task);
extern s32 scptTskUpdateActor(sbActorWorkView *work);
extern void scptTskReleaseActor(sbActorWorkView *work);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern void actorSetMotionByIndex(s32 mode, sbActorWorkView *work, f32 frame);
extern void motionSampleCameraAtFrame(sbMotionView *motion, f32 frame, sbVec3 *eye, sbVec3 *target, f32 *channel7, f32 *channel8);
extern void njUnitMatrix(sbMatrix4x4 *matrix);
extern void njRotateZXY(sbMatrix4x4 *matrix, s32 x, s32 y, s32 z);
extern void njCalcPoint(sbMatrix4x4 *matrix, sbVec3 *source, sbVec3 *out);
extern void vecAnglesFromDirection(sbAngles3 *angles, sbVec3 *vector);
extern void sbUpdateCamera(sbVec3 *eye, f32 *value, sbVec3 *at);
extern void cameraSubmitRequest(sbVec3 *eye, sbAngles3 *angles, sbCameraParametersView *camera);
extern void njTranslate(sbMatrix4x4 *matrix, f32 x, f32 y, f32 z);
extern void njScale(sbMatrix4x4 *matrix, f32 x, f32 y, f32 z);
extern void modelApplyBillboardRotationByMode(sbMatrix4x4 *matrix, s16 order, s32 x, s32 y, s32 z);
extern void actorApplyBillboardRotation(sbMatrix4x4 *matrix, sbActorWorkView *work);
extern s32 strncmp(const char *a, const char *b, u32 size);
extern s32 strcmp(const char *a, const char *b);
extern char *strcpy(char *dst, const char *src);
extern void debugPrintf(const char *format, ...);
extern void setFirstErrorMessage(const char *format, u16 id);
extern void sbUpdateScenePlayback(void), fn_80144E5C(void), sbPrepareSceneCommands(void), sbUpdateExchangePresentation(void), sbResetShipLayoutEvents(void);
extern void sbApplyPendingScene(void), sbAdvanceTurnStatus(void), sbMenuUpdateCommandSelection(void), sbExportFrameToScript(void);
extern void sbBeginScenePhase(s32 mode);
extern sbPlayerStatsView *sbMenuGetSnapshot(void);
extern sbEnemyStatsView *sbMenuGetEnemyShipStats(void);
extern void sbStatusPanelRelease(void), sbFinalizeBattleResults(void), sbFreeScenePlayback(void), sbMenuCancelCommandSelection(void), sbHudRelease(void);
extern void sbFreeEnemyCommandRules(void), sbFreeMenuOptions(void), sndStopAllSequencesAndStreams(void), fadeCreateTask(void);
extern void taskRequestDestroy(UnkTask *task);
extern UnkTask *mldFindTaskById(s32 index);
extern void cameraBeginModeRequest(s32 mode);
extern void sbMenuLoadBattleSnapshot(s32 count, s32 *ids);
extern void sbStatusPanelInitResources(void), sbMenuInitCommandSelection(void), sbHudInit(void);
extern void sbStatusPanelCreate(sbStatusPanelInit *entry);
extern void padResetButtonRepeat(void), sbInitSceneControl(void), sbLoadEnemyCommandRules(void), cameraCreateTask(void);
extern void sbInitExchangeSimulation(void), sbInitScenePlayback(void);
extern UnkTask *taskCreateAfterParent(UnkTask *parent, UnkTaskCallback callback);
extern void mldLoadAndRegister(const char *name, s32 value);

const char sbShipRegistryOverflowMessage[] = "Arrange Ship Is Over";
const char sbEnemyTaskNamePrefix[] = "sb_enemy";
const char sbShipLookupErrorFormat[] = "Search Ship Error %d";
const char sbBattleSceneModelPath[] = "/field/sbek0000.mld";
extern const char sbPlayerShipTaskNamePrefix[8];
sbEnemyDefinitionIdList sbEnemyDefinitionIds;
s32 sbPhaseStartLatched, sbPreviousActiveShipSide;
f32 sbPreviousSceneFrame;
s32 sbHudInitialized[2];

#define lookup_ship(result, id) do { \
    s32 shipIndex, shipCount = lbl_8034729C; \
    sbShipEntry *cursor = lbl_80308EF8; \
    (result) = 0; \
    for (shipIndex = 0; shipIndex < shipCount; shipIndex++) { \
            if ((id) == ((sbActorWorkView *)cursor->task->unk24)->objectId) (result) = cursor; \
            cursor++; \
    } \
} while (0)

#define select_phase() do { \
    sbSceneScheduleView *schedule = lbl_803472A8; \
    s32 phaseIndex, phaseEndFrame; \
    if (lbl_803472E0 >= (f32)schedule->totalFrames) { lbl_803472E0 = 0.0f; sbPreviousSceneFrame = -1.0f; } \
    phaseEndFrame = 0; \
    for (phaseIndex = 0; phaseIndex < schedule->phaseCount; phaseIndex++) { \
        phaseEndFrame += schedule->phases[phaseIndex].durationFrames; \
        if ((f32)phaseEndFrame > lbl_803472E0) { lbl_803472B4 = phaseIndex; break; } \
    } \
    lbl_803472A4 = &schedule->phases[lbl_803472B4]; \
    lbl_803472AC = lbl_803472A4->enemyShipId; \
} while (0)

static inline s32 in_battle(void) { return lbl_80311AC0.scriptNumber >= 500; }
static inline sbActorWorkView *task_work(UnkTask *task) { return task->unk24; }

#pragma dont_inline on

/* NON_MATCHING: sbUpdateCameraMotionTask - the signed remainder and unsigned motion count use reversed scratch registers after lifetime and type probes */
void sbUpdateCameraMotionTask(UnkTask *task)
{
    sbMatrix4x4 matrix;
    sbVec3 eye, at, target, direction;
    f32 motionChannel8, motionChannel7, motionFrame;
    s32 sceneFrameInteger;
    UnkTask *motionTask;
    sbMotionView *motion;
    sbActorWorkView *parentWork;
    sbCameraWork *cameraWork;
    switch (task->unk19[0]) {
    case 0: case 254:
        memCopy(&((sbCameraWork *)task->unk24)->parameters, &lbl_8031191C, 0x40);
        ((sbCameraWork *)task->unk24)->parameters.priority = 1;
        ((sbCameraWork *)task->unk24)->parameters.mode = 2;
        ((sbCameraWork *)task->unk24)->parameters.positionStep = 99999.0f;
        ((sbCameraWork *)task->unk24)->parameters.distance = 100.0f;
        ((sbCameraWork *)task->unk24)->parameters.pitch = 0;
        ((sbCameraWork *)task->unk24)->parameters.targetOffset.x = 0.0f;
        ((sbCameraWork *)task->unk24)->parameters.targetOffset.y = 0.0f;
        ((sbCameraWork *)task->unk24)->parameters.targetOffset.z = 0.0f;
        ((sbCameraWork *)task->unk24)->parameters.roll = 0;
        ((sbCameraWork *)task->unk24)->parameters.fov = 60.0f;
        task->unk19[0] = 1;
        break;
    case 1:
        cameraWork = lbl_803472A0->unk24;
        if (cameraWork->motionTask != 0 && ((sbActorWorkView *)cameraWork->motionTask->unk24)->motion != 0 && cameraWork->motionEnabled == 1) task->unk19[0] = 2;
        break;
    case 2:
        cameraWork = lbl_803472A0->unk24;
        motionTask = cameraWork->motionTask;
        if (motionTask == 0 || cameraWork->motionEnabled == 0) { task->unk19[0] = 1; break; }
        motion = ((sbActorWorkView *)motionTask->unk24)->motion;
        sceneFrameInteger = (s32)lbl_803472E0;
        motionFrame = sceneFrameInteger % (s32)motion->durationFrames;
        if (motionFrame >= (f32)motion->durationFrames) motionFrame -= (f32)motion->durationFrames;
        else if (motionFrame < 0.0f) motionFrame += (f32)motion->durationFrames;
        motionSampleCameraAtFrame(motion, motionFrame, &eye, &at, &motionChannel7, &motionChannel8);
        cameraWork = task->unk24;
        if (cameraWork->parentTask != 0) {
            njUnitMatrix(&matrix);
            cameraWork = task->unk24;
            parentWork = cameraWork->parentTask->unk24;
            njRotateZXY(&matrix, parentWork->rotation.x, parentWork->rotation.y, parentWork->rotation.z);
            njCalcPoint(&matrix, &eye, &((sbCameraWork *)task->unk24)->eye);
            njCalcPoint(&matrix, &at, &target);
            cameraWork = task->unk24;
            cameraWork->eye.x += ((sbActorWorkView *)cameraWork->parentTask->unk24)->position.x;
            cameraWork = task->unk24;
            cameraWork->eye.y += ((sbActorWorkView *)cameraWork->parentTask->unk24)->position.y;
            cameraWork = task->unk24;
            cameraWork->eye.z += ((sbActorWorkView *)cameraWork->parentTask->unk24)->position.z;
            parentWork = ((sbCameraWork *)task->unk24)->parentTask->unk24;
            target.x += parentWork->position.x;
            target.y += parentWork->position.y;
            target.z += parentWork->position.z;
        } else {
            cameraWork->eye.x = eye.x;
            ((sbCameraWork *)task->unk24)->eye.y = eye.y;
            ((sbCameraWork *)task->unk24)->eye.z = eye.z;
            target.x = at.x;
            target.y = at.y;
            target.z = at.z;
        }
        cameraWork = task->unk24;
        cameraWork->eye.x += ((sbActorWorkView *)((sbCameraWork *)lbl_803472A0->unk24)->motionTask->unk24)->definition->cameraOffset.x;
        cameraWork = task->unk24;
        cameraWork->eye.y += ((sbActorWorkView *)((sbCameraWork *)lbl_803472A0->unk24)->motionTask->unk24)->definition->cameraOffset.y;
        cameraWork = task->unk24;
        cameraWork->eye.z += ((sbActorWorkView *)((sbCameraWork *)lbl_803472A0->unk24)->motionTask->unk24)->definition->cameraOffset.z;
        parentWork = ((sbCameraWork *)lbl_803472A0->unk24)->motionTask->unk24;
        target.x += parentWork->definition->cameraOffset.x;
        target.y += parentWork->definition->cameraOffset.y;
        target.z += parentWork->definition->cameraOffset.z;
        cameraWork = task->unk24;
        direction.x = target.x - cameraWork->eye.x;
        direction.y = target.y - cameraWork->eye.y;
        direction.z = target.z - cameraWork->eye.z;
        vecAnglesFromDirection(&cameraWork->angles, &direction);
        cameraWork = task->unk24;
        sbUpdateCamera(&cameraWork->eye, &cameraWork->parameters.fov, &target);
        cameraWork = task->unk24;
        cameraSubmitRequest(&cameraWork->eye, &cameraWork->angles, &cameraWork->parameters);
        break;
    case 255:
        task->unk18 |= 0x40;
        break;
    }
}

void sb_tama(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0: case 254: scptTskInit(task); task->unk19[0] = 1; break;
    case 1: scptTskUpdateActor(task->unk24); break;
    case 255: scptTskReleaseActor(task->unk24); mapReleaseTaskRecordAndCollider(task); break;
    }
}

#pragma dont_inline reset
/* NON_MATCHING: sb_croot - work-pointer loading and argument moves differ after direct, inline accessor and register probes */
void sb_croot(UnkTask *task)
{
    register sbActorWorkView *work = task_work(task);
    switch (task->unk19[0]) {
    case 0: case 254: scptTskInit(task); work->lastPhaseNumber = -1; task->unk19[0] = 1; break;
    case 1:
        if (scptTskUpdateActor(work) == 0 && work->lastPhaseNumber != lbl_803472C0) {
            work->lastPhaseNumber = lbl_803472C0;
            actorSetMotionByIndex(lbl_803472C0 % lbl_803472D0, work, 1.0f);
        }
        break;
    case 255: scptTskReleaseActor(work); mapReleaseTaskRecordAndCollider(task); break;
    }
}

#pragma dont_inline on
void sb_root(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0: case 254: scptTskInit(task); task->unk19[0] = 1; break;
    case 1: scptTskUpdateActor(task->unk24); break;
    case 255: scptTskReleaseActor(task->unk24); mapReleaseTaskRecordAndCollider(task); break;
    }
}

void taskApplyTransformToMatrix(sbMatrix4x4 *matrix, UnkTask *task)
{
    sbActorWorkView *work = task->unk24;
    if (work->usePivotTransform == 0) {
        njTranslate(matrix, work->position.x, work->position.y, work->position.z);
        modelApplyBillboardRotationByMode(matrix, work->billboardMode, work->rotation.x, work->rotation.y, work->rotation.z);
    } else {
        njTranslate(matrix, work->position.x, work->position.y, work->position.z);
        njRotateZXY(matrix, work->rotation.x, work->rotation.y, work->rotation.z);
        njTranslate(matrix, work->pivot.x, work->pivot.y, work->pivot.z);
        actorApplyBillboardRotation(matrix, work);
    }
    njScale(matrix, work->scale.x, work->scale.y, work->scale.z);
}

void sbRegisterShipTask(UnkTask *task)
{
    sbShipEntry *ship;
    sbShipState *state;
    if (lbl_8034729C >= 8) debugPrintf(sbShipRegistryOverflowMessage);
    if (strncmp(((sbActorWorkView *)task->unk24)->definition->name, sbPlayerShipTaskNamePrefix, 7) == 0 ||
        strncmp(((sbActorWorkView *)task->unk24)->definition->name, sbEnemyTaskNamePrefix, 7) == 0) {
        ship = &lbl_80308EF8[lbl_8034729C];
#ifdef PORT_GUEST
        if (port_naval_scene() && lbl_8034729C == 1 && ((sbActorWorkView *)task->unk24)->objectId == 0) { /* a match's captain is the first ship wherever it is loaded from: its guns, course and shells go by that number */
            *ship = lbl_80308EF8[0];
            ship = &lbl_80308EF8[0];
        }
#endif
        ship->task = task;
        state = &ship->state;
        state->currentHp = 1000;
        lbl_8034729C++;
        state->maxHp = 1000;
    }
}

u32 *sbGetSceneMenuOptions(void) { return &lbl_803472CC[lbl_803472A8->phases->menuOptionsIndex]; }
s32 sbGetPhaseBoundaryKind(void)
{
    if (lbl_803472E0 == 0.0f) return (lbl_803472C0 % lbl_803472D0 == 0) + 1;
    if (lbl_803472A8 != 0 && lbl_803472E0 == (f32)lbl_803472A4->startFrame) return (lbl_803472C0 % lbl_803472D0 == 0) + 1;
    return 0;
}
void sbStartSceneClock(void) { lbl_803472DC = 1.0f; }
void sbPauseSceneClock(void) { lbl_803472DC = 0.0f; }
__declspec(section ".sdata2") const char sbPlayerShipTaskNamePrefix[8] = "sb_ship";

void sbResetSceneClock(void) { lbl_803472E0 = 0.0f; sbPreviousSceneFrame = -1.0f; }

#pragma dont_inline reset
/* NON_MATCHING: sbAdvanceSceneClock - the range predicate collapses to a word compare after wide-type and inline Boolean probes */
void sbAdvanceSceneClock(void)
{
    if (in_battle()) {
        sbPreviousSceneFrame = lbl_803472E0;
        if (lbl_80347294 == 1) lbl_80347290 = 0;
#ifdef PORT_GUEST
        if (port_naval_scene() && lbl_803472DC != 0.0f && lbl_803472A4 != 0) lbl_803472E0 += (f32)navalTempo((s32)lbl_803472E0);
        else
#endif
        lbl_803472E0 += lbl_803472DC;
        sbUpdateScenePlayback();
        if (lbl_803472E0 >= (f32)(lbl_803472A4->startFrame + lbl_803472A4->durationFrames) && sbPreviousSceneFrame != lbl_803472E0) {
            fn_80144E5C();
            lbl_803472C0++;
            if (lbl_803472C0 % lbl_803472D0 == 0) {
                lbl_803472DC = 0.0f;
                lbl_803472D8++;
            }
        }
    }
}

/* NON_MATCHING: sbUpdateActiveShipAndCommands - range-test emission, search temporaries and diagnostic-pool relocations differ after loop and pointer probes */
void sbUpdateActiveShipAndCommands(void)
{
    s32 shipId;
    sbShipEntry *ship;
    if (in_battle()) {
        if (lbl_80310A1C.activeShipSide != sbPreviousActiveShipSide) {
            sbPreviousActiveShipSide = lbl_80310A1C.activeShipSide;
            shipId = lbl_80310A1C.activeShipSide == 0 ? 0 : lbl_803472A4->enemyShipId;
            if (shipId == 0xFFFF) shipId = lbl_803472B0;
            lookup_ship(ship, shipId);
            if (ship == 0) debugPrintf(sbShipLookupErrorFormat, shipId);
            lbl_80347454 = ship->task;
            lbl_80347450 = ship->task->unk24;
        }
        if (lbl_8034728C == 1 && lbl_80347290 == 0) {
            sbPrepareSceneCommands();
            lbl_8034728C = 0;
            lbl_80347288 = 1;
        }
        sbUpdateExchangePresentation();
        sbResetShipLayoutEvents();
    }
}

void sbSelectPhaseForSceneFrame(void) { select_phase(); }

/* NON_MATCHING: sbGetShipModelKind - the first cached-pool address is rematerialized after strcpy despite qualifier and register probes */
s32 sbGetShipModelKind(sbActorWorkView *work)
{
    char modelPrefix[64];
    register sbNameStringPool *strings = &lbl_802B3388;
    strcpy(modelPrefix, work->definition->name);
    modelPrefix[8] = 0;
    if (strcmp(modelPrefix, strings->playerModelPrefix) == 0) return 0;
    if (strcmp(modelPrefix, strings->enemyModelPrefix) == 0) return 1;
    setFirstErrorMessage(strings->unknownShipModelFormat, work->objectId);
    return 0;
}

/* NON_MATCHING: shipFindById - instructions agree but the diagnostic symbol also owns an external pool tail that is not reproduced here */
sbShipEntry *shipFindById(s32 shipId)
{
    sbShipEntry *ship;
    if (shipId == 0xFFFF) shipId = lbl_803472B0;
    {
        s32 shipIndex, shipCount = lbl_8034729C;
        ship = 0;
        for (shipIndex = 0; shipIndex < shipCount; shipIndex++) {
            if (shipId == ((sbActorWorkView *)lbl_80308EF8[shipIndex].task->unk24)->objectId) ship = &lbl_80308EF8[shipIndex];
        }
    }
    if (ship == 0) debugPrintf(sbShipLookupErrorFormat, shipId);
    return ship;
}

/* NON_MATCHING: sbUpdateSceneAndScriptStatus - range-test emission and scan/search registers differ after explicit branches and shared or indexed loop probes */
void sbUpdateSceneAndScriptStatus(void)
{
    sbShipEntry *ship;
    sbPlayerStatsView *player;
    sbEnemyStatsView *enemies;
    s32 shipId, boundaryKind, turnStart;
    s8 hpPercent;
    if (!in_battle()) return;
    lbl_803473EC = 1;
    lbl_803473E8 = 0;
    select_phase();
    sbApplyPendingScene();
    if (lbl_803472E0 == 0.0f) { if (lbl_803472C0 % lbl_803472D0 == 0) boundaryKind = 2; else boundaryKind = 1; }
    else if (lbl_803472A8 != 0 && lbl_803472E0 == (f32)lbl_803472A4->startFrame) { if (lbl_803472C0 % lbl_803472D0 == 0) boundaryKind = 2; else boundaryKind = 1; }
    else boundaryKind = 0;
    if (boundaryKind != 0) {
        turnStart = 0;
        if (boundaryKind == 2) {
            lbl_80310A1C.phaseState = 0;
            lbl_803472DC = 0.0f;
            turnStart = 1;
#ifdef PORT_GUEST
            if (sbPhaseStartLatched == 0 && port_naval_on()) { navalNextTurn(); lbl_80347288 = 0; }
            else
#endif
            if (sbPhaseStartLatched == 0) { sbAdvanceTurnStatus(); lbl_80347288 = 0; }
        } else lbl_80310A1C.phaseState = 1;
        sbBeginScenePhase(turnStart);
        sbPhaseStartLatched = 1;
        lbl_803473AC = 1;
    } else {
        if (lbl_803472E0 == (f32)(lbl_803472A4->startFrame + lbl_803472A4->durationFrames) - 1.0f) lbl_80310A1C.phaseState = 3;
        else lbl_80310A1C.phaseState = 2;
        sbPhaseStartLatched = 0;
    }
    if (lbl_803472DC == 0.0f) lbl_80310A1C.clockRunning = 0;
    else lbl_80310A1C.clockRunning = 1;
    shipId = lbl_803472B0;
    lookup_ship(ship, shipId);
    if (ship == 0) debugPrintf(sbShipLookupErrorFormat, shipId);
    player = sbMenuGetSnapshot();
    hpPercent = (ship->state.currentHp * 100) / ship->state.maxHp;
    if (hpPercent == 0 && (ship->state.currentHp != 0 || player->currentHp != 0)) hpPercent = 1;
    lbl_80310A1C.playerHpPercent = hpPercent;
    shipId = lbl_803472AC;
    if (shipId == 0xFFFF) shipId = lbl_803472B0;
    lookup_ship(ship, shipId);
    if (ship == 0) debugPrintf(sbShipLookupErrorFormat, shipId);
    enemies = sbMenuGetEnemyShipStats();
    hpPercent = (ship->state.currentHp * 100) / ship->state.maxHp;
    if (hpPercent == 0 && (ship->state.currentHp != 0 || enemies[ship->state.statsIndex].currentHp != 0)) hpPercent = 1;
    lbl_80310A1C.enemyHpPercent = hpPercent;
    if (lbl_803472D8 > 100) lbl_80310A1C.turnCount = 100;
    else lbl_80310A1C.turnCount = lbl_803472D8;
    lbl_80310A1C.phaseInTurn = lbl_803472C0 % lbl_803472D0;
#ifdef PORT_GUEST
    if (port_naval_scene()) { navalTellScript(); navalWaitForOrders(); }
    else
#endif
    sbMenuUpdateCommandSelection();
    if (lbl_80347294 == 1) lbl_80310A1C.menuAccepted = 1;
    else lbl_80310A1C.menuAccepted = 0;
    sbExportFrameToScript();
}

/* NON_MATCHING: sbReleaseBattleScene - the area gate and release-loop scheduling differ after pointer-order and zero-register probes */
void sbReleaseBattleScene(void)
{
    register s32 zero;
    sbSceneSlotView *slot;
    s32 sceneIndex;
    if (!in_battle()) { lbl_80347280 = 0; return; }
    sbStatusPanelRelease(); sbFinalizeBattleResults(); sbFreeScenePlayback(); sbMenuCancelCommandSelection();
    if (sbHudInitialized[0] == 1) { sbHudRelease(); sbHudInitialized[0] = 0; }
    sbFreeEnemyCommandRules(); sbFreeMenuOptions();
    zero = 0;
    slot = lbl_80308F98;
    for (sceneIndex = 0; sceneIndex < lbl_803472C8; sceneIndex++, slot++) {
        if (slot->phases != 0) { if (slot->phases != 0) memFree(slot->phases); slot->phases = (void *)zero; }
    }
    lbl_803472C8 = 0;
    taskRequestDestroy(lbl_803472A0);
    lbl_803473EC = 0;
    lbl_803473E8 = 1;
    sndStopAllSequencesAndStreams(); fadeCreateTask();
    lbl_8030CEA0.unkC5C = 0;
#ifdef PORT_GUEST
    if (port_naval_scene()) { lbl_80347280 = 0; return; } /* no results to show, nothing won in the saved game */
#endif
    if (lbl_8034727C[lbl_803472B4].unk2E != 2) lbl_80347280 = 1;
}

/* NON_MATCHING: sbInitBattleShipsAndHud - range-test emission and table temporaries differ after nested records, branch-local loads and declaration probes */
void sbInitBattleShipsAndHud(void)
{
    sbStatusPanelInit entry;
    sbPlayerStatsView *player;
    sbEnemyStatsView *enemies;
    sbShipEntry *ship;
    s32 enemyCount, shipIndex, bindingIndex;
    sbActorWorkView *work;
    sbTaskParametersView *parameters;
    u32 panelResource;
    if (!in_battle()) return;
    lbl_80310A1C.activeShipSide = 0;
    lbl_80347454 = mldFindTaskById(0);
    lbl_80347450 = lbl_80347454->unk24;
    cameraBeginModeRequest(0);
    enemyCount = 0;
    for (shipIndex = 0; shipIndex < lbl_8034729C; shipIndex++) {
        work = lbl_80308EF8[shipIndex].task->unk24;
        if (work->objectId != 0) {
            parameters = work->definition->parameters;
            sbEnemyDefinitionIds.values[enemyCount] = parameters->count > 14 ? parameters->values[14] : 0;
            lbl_80308EF8[shipIndex].state.statsIndex = enemyCount++;
        } else {
            parameters = work->definition->parameters;
            lbl_80308EF8[shipIndex].state.statsIndex = parameters->count > 14 ? parameters->values[14] : 0;
        }
    }
    sbMenuLoadBattleSnapshot(enemyCount, sbEnemyDefinitionIds.values);
    enemies = sbMenuGetEnemyShipStats();
    player = sbMenuGetSnapshot();
    sbStatusPanelInitResources();
    enemyCount = 0;
    ship = lbl_80308EF8;
    for (shipIndex = 0; shipIndex < lbl_8034729C; shipIndex++, ship++) {
        work = ship->task->unk24;
        if (work->objectId != 0) {
            entry.panelIndex = enemyCount + 1;
            panelResource = 0;
            for (bindingIndex = 0; bindingIndex < lbl_80347284; bindingIndex++) if (work->objectId == lbl_80308EB8[bindingIndex].objectId) { panelResource = lbl_80308EB8[bindingIndex].resource; break; }
            entry.resource = panelResource;
            entry.textureIndex = 0;
            ship->state.maxHp = enemies[ship->state.statsIndex].maxHp;
            entry.maxHp = ship->state.maxHp;
            ship->state.currentHp = enemies[ship->state.statsIndex].currentHp;
            entry.currentHp = ship->state.currentHp;
            ship->state.flags = 0;
            sbStatusPanelCreate(&entry);
            enemyCount++;
        } else {
            entry.panelIndex = 0;
            panelResource = 0;
            for (bindingIndex = 0; bindingIndex < lbl_80347284; bindingIndex++) if (work->objectId == lbl_80308EB8[bindingIndex].objectId) { panelResource = lbl_80308EB8[bindingIndex].resource; break; }
            entry.resource = panelResource;
            entry.textureIndex = 0;
            entry.maxHp = ship->state.maxHp = player->maxHp;
            entry.currentHp = ship->state.currentHp = player->currentHp;
            ship->state.flags = 0;
            sbStatusPanelCreate(&entry);
        }
    }
    sbMenuInitCommandSelection();
    sbHudInitialized[0] = 1;
    sbHudInit();
}

/* NON_MATCHING: sbInitBattleScene - the area gate, flag Booleans and reset scheduling differ after six-test and grouped-loop probes */
void sbInitBattleScene(void)
{
    s32 initIndex;
    if (!in_battle()) return;
    padResetButtonRepeat();
    lbl_803472A4 = 0;
    lbl_803472B0 = 0;
    lbl_803472AC = -1;
    lbl_803472E0 = 0.0f;
    sbPreviousSceneFrame = -1.0f;
    lbl_803472DC = 0.0f;
    lbl_803472D8 = 0; lbl_803472D4 = 0; lbl_803472C0 = 0; lbl_803472B4 = 0;
    lbl_803472A0 = 0; lbl_8034728C = 0; lbl_80347284 = 0;
    sbPhaseStartLatched = 1; lbl_80347288 = 0;
    sbInitSceneControl(); sbLoadEnemyCommandRules();
    lbl_803472D0 = 0;
    for (initIndex = 0x408; initIndex < 0x40E;) {
        if ((lbl_80310B3C.words[(u32)initIndex >> 5] & (1U << (initIndex & 31))) != 0) lbl_803472D0++;
        initIndex++;
        if ((lbl_80310B3C.words[(u32)initIndex >> 5] & (1U << (initIndex & 31))) != 0) lbl_803472D0++;
        initIndex++;
        if ((lbl_80310B3C.words[(u32)initIndex >> 5] & (1U << (initIndex & 31))) != 0) lbl_803472D0++;
        initIndex++;
    }
#ifdef PORT_GUEST
    if (port_naval_scene()) navalSetPhases();
#endif
    for (initIndex = 0; initIndex < 8; initIndex++) lbl_80308EF8[initIndex].task = 0;
    lbl_8034729C = 0;
    lbl_803472C4 = -1;
    lbl_803472C8 = 0;
    for (initIndex = 0; initIndex < 32; initIndex++) { lbl_80308F98[initIndex].phaseCount = 0; lbl_80308F98[initIndex].totalFrames = 0; lbl_80308F98[initIndex].phases = 0; }
    lbl_80347454 = 0;
    lbl_80310A1C.phaseState = 0; lbl_80310A1C.clockRunning = 0; lbl_80310A1C.turnCount = 0;
    lbl_80310A1C.phaseInTurn = 0; lbl_80310A1C.unk109 = 0; lbl_80310A1C.activeShipSide = 0; lbl_80310A1C.unk10D = 0;
    lbl_80347450 = 0; sbPreviousActiveShipSide = 0;
    cameraCreateTask();
    lbl_803472A0 = taskCreateAfterParent(lbl_80347588, sbUpdateCameraMotionTask);
    lbl_803472A0->unk24 = fn_801E1A74(1, 0x70);
    ((sbCameraWork *)lbl_803472A0->unk24)->parentTask = 0;
    ((sbCameraWork *)lbl_803472A0->unk24)->motionEnabled = 1;
    sbInitExchangeSimulation(); sbInitScenePlayback();
    mldLoadAndRegister(sbBattleSceneModelPath, 0x7FFF);
    taskUpdateAll();
}

#pragma dont_inline reset
