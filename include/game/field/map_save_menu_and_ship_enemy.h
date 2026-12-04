#ifndef GAME_FIELD_MAP_SAVE_MENU_AND_SHIP_ENEMY_H
#define GAME_FIELD_MAP_SAVE_MENU_AND_SHIP_ENEMY_H

#include "types.h"
#include "game/task.h"

/* [V] Layouts from the seven handlers and sbBuildAttachedActorMatrix/6C6C/6CC4.
 * [I] Field names describe uses; unknown storage remains uninterpreted. */
typedef struct EnemyVector { f32 x, y, z; } EnemyVector;
typedef struct EnemyPose {
    EnemyVector position;
    s32 pitch, yaw, roll;
    u8 scaleStorage[0xC];
} EnemyPose;
typedef struct EnemyMatrix { f32 m[4][4]; } EnemyMatrix;
typedef struct sbEnemyLayoutStorage { u32 unknown[0xA00 / 4]; } sbEnemyLayoutStorage;
typedef struct EnemyState {
    EnemyPose samples[3];
    f32 frameTravelDistance;
    EnemyMatrix modelMatrix;
    EnemyMatrix worldMatrix;
    sbEnemyLayoutStorage layout;
} EnemyState;
typedef struct EnemyArguments {
    s32 count;
    u8 unknown4[0x38];
    u32 parentId;
} EnemyArguments;
typedef struct EnemyDefinition {
    u8 unknown0[0x10];
    EnemyArguments *arguments;
    u8 unknown14[0x10];
    char name[0x20];
} EnemyDefinition;
typedef struct sbEnemyControl {
    u8 unknown0[0x84];
    u32 active;
} sbEnemyControl;
typedef struct EnemyActor {
    u8 unknown0[0x38];
    EnemyPose pose;
    u8 unknown5C[0x8C];
    void *motion;
    u8 unknownEC[0x14];
    void *resource;
    u8 unknown104[0x76];
    u16 id;
    u8 unknown17C[0x4C];
    EnemyDefinition *definition;
    u8 unknown1CC[0x18];
    sbEnemyControl *control;
    UnkTask *parentTask;
    u8 unknown1EC[0x50];
    void *state;
} EnemyActor;
typedef struct EnemyPartsState {
    u32 unknown0;
    EnemyState *parentState;
} EnemyPartsState;
typedef union EnemyLiteral {
    f64 value;
    f32 singles[2];
} EnemyLiteral;

#ifdef __MWERKS__
typedef char EnemyPoseSize[sizeof(EnemyPose) == 0x24 ? 1 : -1];
typedef char EnemyMatrixSize[sizeof(EnemyMatrix) == 0x40 ? 1 : -1];
typedef char EnemyStateSize[sizeof(EnemyState) == 0xAF0 ? 1 : -1];
typedef char EnemyActorSize[sizeof(EnemyActor) == 0x240 ? 1 : -1];
typedef char sbEnemyControlSize[sizeof(sbEnemyControl) == 0x88 ? 1 : -1];
typedef char EnemyPartsStateSize[sizeof(EnemyPartsState) == 8 ? 1 : -1];
#endif

void mapUpdateSaveMenuTransition(UnkTask *task);
void mapRequestSaveMenuFromPause(void);
s32 mapRequestSaveMenu(void);
void mapDestroySaveMenuTransitionTask(void);
void mapCreateSaveMenuTransitionTask(void);
void sb_ene_partsxx(UnkTask *task);
void sb_enemyxx(UnkTask *task);

#endif
