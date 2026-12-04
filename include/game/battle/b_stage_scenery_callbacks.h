#ifndef GAME_BATTLE_B_STAGE_SCENERY_CALLBACKS_H
#define GAME_BATTLE_B_STAGE_SCENERY_CALLBACKS_H

#include "game/task.h"

/* [V] Offsets and widths checked in this unit's GEAE8P instructions.
 * [I] These are partial views of caller-owned work, not original types. */
typedef struct bStageSceneryFadeStateView {
    u16 resourceId;
    u8 unk2[6];
    u32 flags;
    u32 unkC;
    f32 cameraFadeStep;
    f32 sceneryFadeStep;
    u32 fogColor;
    f32 fogDistanceScale;
} bStageSceneryFadeStateView;

typedef struct bStageSceneControlPathWork {
    void *unk0;
    void *sceneControl;
    s32 pathMode;
    f32 endValue[3];
    s16 durationFrames;
    u8 unk1A[2];
    f32 step[3];
    f32 startValue[3];
    s16 returning;
} bStageSceneControlPathWork;

s32 bStageStepSceneryFade(UnkTask *, s16);
void bStageRestartSceneryMove(UnkTask *);
s32 bStageCanFadeVertexAlpha(void *);
void bStageSceneryMoveTask(UnkTask *);
void bStageStepSceneControlPath(bStageSceneControlPathWork *, f32 *);
void bStageSceneControlPathTask(UnkTask *);
void bStageSceneryYawBillboardTask(UnkTask *);
void bStageSceneryFlipbookTask(UnkTask *);
void bStageScenerySineHeightTask(UnkTask *);
void bStageSceneryHeightToZeroTask(UnkTask *);
void bStageSceneryRotateTask(UnkTask *);
void bStageSceneryUvScrollTask(UnkTask *);
void bStageSceneryWaveDeformTask(UnkTask *);
void bStageSceneryCameraFadeStaticDrawTask(UnkTask *);
void bStageSceneryVertexFadeDrawTask(UnkTask *);
void bStageSceneryCameraFadeDrawTask(UnkTask *);
void bStageSceneryDrawTask(UnkTask *);
UnkTaskCallback bStageGetSceneryCallback(s16);
void bStageSetSceneryDrawFlags(void);

extern UnkTaskCallback bStageSceneryCallbacks[14];

#endif
