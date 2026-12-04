#ifndef GAME_BATTLE_B_EFFECT_RESOURCE_OBJECT_FLAGS_H
#define GAME_BATTLE_B_EFFECT_RESOURCE_OBJECT_FLAGS_H

#include "game/task.h"

/* [V] Full-word identifier/mask at50/54 checked in 80032C6C-80032E44.
 * [I] Partial caller-owned work view. */
typedef struct bEffectDrawFlagsWork { u8 unk0[0x50]; s32 mldFileId, objectFlagsOverride; } bEffectDrawFlagsWork;
typedef struct bEffectDrawFlagsEntry { s32 mldFileId, objectFlags; } bEffectDrawFlagsEntry;

typedef char bEffectDrawFlagsWorkSizeCheck[sizeof(bEffectDrawFlagsWork) == 0x58 ? 1 : -1];
typedef char bEffectDrawFlagsEntrySizeCheck[sizeof(bEffectDrawFlagsEntry) == 8 ? 1 : -1];

void bEffectOverrideResourceObjectFlags(s32, UnkTask *);

#endif
