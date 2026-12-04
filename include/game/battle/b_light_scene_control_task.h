#ifndef GAME_BATTLE_B_LIGHT_SCENE_CONTROL_TASK_H
#define GAME_BATTLE_B_LIGHT_SCENE_CONTROL_TASK_H

#include "types.h"
#include "game/task.h"

/* [V] Access widths and extents checked in 8006B46C/8006B8A8/8006BDB4.
 * [I] Field names and C types describe the observed layout. */
typedef struct bSceneControlParams {
    s8 controlType;
    u8 unk1;
    s16 taskKind;
    u32 flags;
    s16 slotIndex;
    u8 unkA[2];
    f32 vectorX, vectorY, vectorZ;
    u8 unk18[0x18];
    f32 diffuseRed, diffuseGreen, diffuseBlue;
    f32 ambientRed, ambientGreen, ambientBlue;
    f32 unk48, attenuationDistance;
    u8 unk50[0x14];
} bSceneControlParams;

typedef struct bSceneControlTaskWork {
    u8 unk0[0x28];
    bSceneControlParams control;
    void *unk8C;
} bSceneControlTaskWork;

typedef struct bSceneControlSlot {
    bSceneControlParams *control;
    UnkTask *task;
    u32 pauseState;
    u8 occupied;
    u8 unkD[3];
} bSceneControlSlot;

extern bSceneControlSlot lbl_80309E88[4];

void bLightSceneControlTask(UnkTask *);

#endif
