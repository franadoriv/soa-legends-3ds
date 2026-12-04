#ifndef GAME_BATTLE_B_MLD_RESOURCE_CLEANUP_H
#define GAME_BATTLE_B_MLD_RESOURCE_CLEANUP_H

#include "game/model/mld_model_roots.h"

typedef struct bMldFileReference {
    s32 modelFileId;
    u32 referenceCount;
    u32 unk8;
    struct bMldFileReference *previous;
    struct bMldFileReference *next;
} bMldFileReference;

extern bMldFileReference *lbl_8034739C;
extern mldResource *lbl_803473A0;

void bFreeReleasedMldResources(void);

#endif
