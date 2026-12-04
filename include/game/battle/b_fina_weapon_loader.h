#ifndef GAME_BATTLE_B_FINA_WEAPON_LOADER_H
#define GAME_BATTLE_B_FINA_WEAPON_LOADER_H

#include "game/battle/b_actor.h"

/* [V] The complete 8006801C body selects a word in task work, then
 * writes the following word. This partial sliding view does not set capacity. */
typedef struct bFinaWeaponLoaderWordView {
    s32 unk0, resourceId;
} bFinaWeaponLoaderWordView;

typedef struct bFinaWeaponActionStdFile {
    bActionStdFileHeader header;
    bActionDescriptor descriptors[1];
} bFinaWeaponActionStdFile;

typedef char bFinaWeaponLoaderWordViewSizeCheck[sizeof(bFinaWeaponLoaderWordView) == 8 ? 1 : -1];
typedef char bFinaWeaponStdHeaderSizeCheck[sizeof(bActionStdFileHeader) == 16 ? 1 : -1];
typedef char bFinaWeaponActionDescriptorSizeCheck[sizeof(bActionDescriptor) == 24 ? 1 : -1];
typedef char bFinaWeaponStdTableSizeCheck[sizeof(bActionStdTable) == 32 ? 1 : -1];

void bFinaWeaponLoadStdFromCache(char *, char *);
s16 bFinaWeaponQueueModelAndStdLoads(UnkTask *, s32);

#endif
