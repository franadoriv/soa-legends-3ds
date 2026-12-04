#ifndef GAME_BATTLE_B_SELECTION_MARKER_H
#define GAME_BATTLE_B_SELECTION_MARKER_H

#include "game/task.h"
#include "game/graphics/texture_animation.h"

typedef struct bSelectionMarkerModelBlock {
    void *model;
    u32 unk4;
    texAnimTextureList textures;
} bSelectionMarkerModelBlock;

typedef struct bSelectionMarkerModelList {
    u32 count;
    bSelectionMarkerModelBlock *firstModel;
} bSelectionMarkerModelList;

typedef struct bSelectionMarkerMotion {
    u32 keyDataAddress;
    u32 frameCount;
} bSelectionMarkerMotion;

typedef struct bSelectionMarkerMotionList {
    u32 count;
    bSelectionMarkerMotion *firstMotion;
} bSelectionMarkerMotionList;

/* [V] Partial pointer chains and access widths checked in the full callback.
 * [I] The original record names and unused fields are unknown. */
typedef struct bSelectionMarkerRecord {
    u8 unk0[0x14];
    bSelectionMarkerModelList *models;
    u32 unk18;
    bSelectionMarkerMotionList *motions;
    texAnimTextureList *textures;
} bSelectionMarkerRecord;

typedef struct bSelectionMarkerResource {
    u32 recordCount;
    bSelectionMarkerRecord *records;
} bSelectionMarkerResource;

void bSelectionMarkerRequestStop(void);
void bSelectionMarkerCreateTask(bSelectionMarkerResource *);
void bSelectionMarkerTask(UnkTask *);
void bSelectionMarkerReleaseResources(void);
void bSelectionMarkerLoadResources(void);

#endif
