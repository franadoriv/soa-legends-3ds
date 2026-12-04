#ifndef GAME_SAVE_TREASURE_SAVE_MENU_H
#define GAME_SAVE_TREASURE_SAVE_MENU_H
#include "game/task.h"

/* [V] Access widths and offsets checked against the four reference bodies.
 * [I] Names describe the observed roles, not original source types. */
typedef struct fldTreasureModelInfo {
    u32 kind; u8 pad4[0x20]; s32 treasureIndex;
} fldTreasureModelInfo;
typedef struct fldTreasureModelData {
    u8 pad0[0x10]; fldTreasureModelInfo *modelInfo;
} fldTreasureModelData;
typedef struct fldTreasureWork {
    u8 pad0[0x4C]; u32 flags; u8 pad50[0x98]; void *motion;
    u8 padEC[0xA0]; f32 motionFrame,motionSpeed; u8 pad194[0x34]; fldTreasureModelData *modelData;
} fldTreasureWork;
typedef struct saveMenuLifecycleWork {
    u8 entryMode,operation,pad2[8],loadResult,padB[0x1FD]; UnkTask *backgroundTask;
} saveMenuLifecycleWork;
void treasure(UnkTask *);
void saveMenuUpdate(UnkTask *);
void saveMenuReleaseResources(UnkTask *);
void saveMenuDestroyChildren(UnkTask *);
#endif
