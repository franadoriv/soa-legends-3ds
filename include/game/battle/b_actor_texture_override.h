#ifndef GAME_BATTLE_B_ACTOR_TEXTURE_OVERRIDE_H
#define GAME_BATTLE_B_ACTOR_TEXTURE_OVERRIDE_H

#include "game/task.h"

/* [V] Signed selector, word masks and nested resource pointers checked in
 * 800325B8-8003266C. [I] These are partial views of caller-owned objects. */
typedef struct bActorTextureOverrideListView { void *entries; } bActorTextureOverrideListView;
typedef struct bActorTextureOverrideStateView {
    u8 unk0[6]; s16 actionKind; u8 unk8[0xE4]; u32 actionFlags, motionFlags;
    u8 unkF4[0x100]; bActorTextureOverrideListView *alternateTextures;
} bActorTextureOverrideStateView;
typedef struct bActorTextureOverrideWorkView {
    u8 unk0[0x4C]; bActorTextureOverrideStateView *actor;
} bActorTextureOverrideWorkView;
typedef char bActorTextureOverrideStateSizeCheck[sizeof(bActorTextureOverrideStateView) == 0x1F8 ? 1 : -1];

void bActorClearTextureOverride(UnkTask *);

#endif
