#ifndef GAME_BATTLE_B_ACTOR_HIT_REACTION_H
#define GAME_BATTLE_B_ACTOR_HIT_REACTION_H

#include "game/task.h"

/* [V] Fields, widths and 0x18 descriptor stride checked in 8001C1F0-8001C474.
 * [I] Partial views, not recovered historical declarations. */
typedef struct bActorReactionStateView {
    s8 slotId; u8 unk1[5]; s16 actionKind; u8 unk8[0x42]; s16 reactionSourceKind;
    u8 unk4C[0xA0]; u32 actionFlags, motionFlags, targetStatusFlags;
} bActorReactionStateView;
typedef struct bActorReactionDescriptorView {
    s16 actionKind, category; u8 unk4[4]; u32 flags; u8 unkC[0xC];
} bActorReactionDescriptorView;
typedef struct bActorReactionStdTableView {
    u8 unk0[0xC]; bActorReactionDescriptorView *descriptors;
} bActorReactionStdTableView;
typedef struct bActorReactionResourceView {
    u8 unk0[0x30]; bActorReactionStdTableView *actionTable;
} bActorReactionResourceView;
typedef struct bActorReactionWorkView {
    u8 unk0[0x10]; bActorReactionResourceView *resource; u8 unk14[0x30];
    u8 drawFlags, unk45[7]; bActorReactionStateView *actor;
} bActorReactionWorkView;

s32 bActorUsesStatusReactionOverride(UnkTask *);
void bActorClearHitReactionFlags(UnkTask *);
void bActorUpdateHitReactionFlags(UnkTask *);
void bActorApplyInitialDescriptorDrawFlags(UnkTask *);

#endif
