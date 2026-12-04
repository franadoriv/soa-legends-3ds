#ifndef GAME_SHIP_BATTLE_SB_SCENE_H
#define GAME_SHIP_BATTLE_SB_SCENE_H

#include "game/task.h"

/* [V] Layouts, widths and array strides checked in 8012910C-8012A8DC.
 * [I] Original declarations and unlisted meanings remain unknown. */
typedef struct sbVec3 { f32 x, y, z; } sbVec3;
typedef struct sbAngles3 { s32 x, y, z; } sbAngles3;
typedef f32 sbMatrix4x4[4][4];
typedef struct sbTaskParametersView { s32 count; s32 values[1]; } sbTaskParametersView;
typedef struct sbTaskDefinitionView {
    u32 unk0, unk4;
    u8 unk8[8];
    sbTaskParametersView *parameters;
    u8 unk14[0x10];
    char name[0x20];
    sbVec3 cameraOffset;
} sbTaskDefinitionView;
typedef struct sbMotionView { u32 unk0, durationFrames; } sbMotionView;
typedef struct sbActorWorkView {
    u8 unk0[0x38];
    sbVec3 position;
    sbAngles3 rotation;
    sbVec3 scale;
    u8 unk5C[0x58];
    sbVec3 pivot;
    u8 unkC0[0x28];
    sbMotionView *motion;
    u8 unkEC[0x80];
    s16 usePivotTransform, billboardMode;
    u8 unk170[0xA];
    u16 objectId;
    u8 unk17C[0x4C];
    sbTaskDefinitionView *definition;
    u8 unk1CC[0x40];
    s32 lastPhaseNumber;
} sbActorWorkView;
typedef struct sbCameraParametersView {
    s16 priority, mode;
    f32 positionStep;
    u8 unk8[4];
    f32 distance;
    s32 pitch;
    u8 unk14[8];
    sbVec3 targetOffset;
    s32 roll;
    f32 fov;
    u8 unk30[0x10];
} sbCameraParametersView;
typedef struct sbCameraWork {
    UnkTask *parentTask, *motionTask;
    s32 motionEnabled;
    sbVec3 eye;
    sbAngles3 angles;
    u8 unk24[0xC];
    sbCameraParametersView parameters;
} sbCameraWork;
typedef struct sbScenePhaseView {
    s32 phaseIndex, durationFrames, startFrame;
    u8 unkC[0x14];
    s32 enemyShipId;
    u8 unk24[0x22];
    u16 menuOptionsIndex;
    u8 unk48[0x10];
} sbScenePhaseView;
typedef struct sbSceneScheduleView {
    s32 phaseCount, totalFrames;
    sbScenePhaseView *phases;
} sbSceneScheduleView;
typedef struct sbShipState {
    u16 flags;
    u8 unk2[2];
    s32 currentHp, maxHp, statsIndex;
} sbShipState;
typedef struct sbShipEntry {
    UnkTask *task;
    sbShipState state;
} sbShipEntry;
typedef struct sbEnemyStatsView {
    u8 unk0[0x14];
    s32 maxHp, currentHp;
    u8 unk1C[0xF0];
} sbEnemyStatsView;
typedef struct sbPlayerStatsView { u8 unk0[0x24C]; s32 maxHp, currentHp; } sbPlayerStatsView;

#ifdef __MWERKS__
typedef char sbCameraParametersViewSize[sizeof(sbCameraParametersView) == 0x40 ? 1 : -1];
typedef char sbCameraWorkSize[sizeof(sbCameraWork) == 0x70 ? 1 : -1];
typedef char sbActorWorkViewSize[sizeof(sbActorWorkView) == 0x210 ? 1 : -1];
typedef char sbScenePhaseViewSize[sizeof(sbScenePhaseView) == 0x58 ? 1 : -1];
typedef char sbShipEntrySize[sizeof(sbShipEntry) == 0x14 ? 1 : -1];
typedef char sbEnemyStatsViewSize[sizeof(sbEnemyStatsView) == 0x10C ? 1 : -1];
#endif

void sbUpdateCameraMotionTask(UnkTask *task);
void sb_tama(UnkTask *task);
void sb_croot(UnkTask *task);
void sb_root(UnkTask *task);
void taskApplyTransformToMatrix(sbMatrix4x4 *matrix, UnkTask *task);
void sbRegisterShipTask(UnkTask *task);
u32 *sbGetSceneMenuOptions(void);
s32 sbGetPhaseBoundaryKind(void);
void sbStartSceneClock(void);
void sbPauseSceneClock(void);
void sbResetSceneClock(void);
void sbAdvanceSceneClock(void);
void sbUpdateActiveShipAndCommands(void);
void sbSelectPhaseForSceneFrame(void);
s32 sbGetShipModelKind(sbActorWorkView *work);
sbShipEntry *shipFindById(s32 shipId);
void sbUpdateSceneAndScriptStatus(void);
void sbReleaseBattleScene(void);
void sbInitBattleShipsAndHud(void);
void sbInitBattleScene(void);

#endif
