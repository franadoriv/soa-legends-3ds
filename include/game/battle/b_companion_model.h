#ifndef GAME_BATTLE_B_COMPANION_MODEL_H
#define GAME_BATTLE_B_COMPANION_MODEL_H

#include "game/battle/b_presentation.h"

/* [V] Only the initial record pointer and its existing 32-bit +8 member
 * are consumed by the producer. [I] Historical container name is unknown. */
typedef struct bEffectTextureListView {
    bTextureEntry *entries;
} bEffectTextureListView;

void bEffectCopyCompanionTextureHandle(bEffectTextureListView *);
s32 bActorFindCompanionTask(UnkTask **);

#endif
