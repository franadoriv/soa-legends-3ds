#ifndef GAME_BATTLE_B_ACTOR_HIT_REACTION_COMMANDS_H
#define GAME_BATTLE_B_ACTOR_HIT_REACTION_COMMANDS_H

#include "game/task.h"

typedef struct bHitReactionCommandEntry bHitReactionCommandEntry;
typedef struct bHitReactionCommandRange bHitReactionCommandRange;

/* [V] Fields and pointer chains checked in 8001C474-8001C6CC and its callees.
 * [I] Partial access views; historical record types remain unknown. */
typedef struct bHitReactionActorView {
    s8 slotId; u8 unk1[0x47]; s8 reactionSourceId; u8 unk49; s16 reactionSourceKind, reactionSourceSubtype;
    u8 unk4E[0x9E]; u32 actionFlags, motionFlags, targetStatusFlags; u8 unkF8[0x10C];
    s16 idleDescriptorOverride; u8 unk206[0x92]; bHitReactionCommandRange *commandRanges;
} bHitReactionActorView;
typedef struct bHitReactionResourceView {
    u8 unk0[0x30]; bHitReactionCommandEntry *commands;
} bHitReactionResourceView;
typedef struct bHitReactionWorkView {
    u8 unk0[0x10]; bHitReactionResourceView *resource; u8 unk14[0x38];
    bHitReactionActorView *actor;
} bHitReactionWorkView;
typedef struct bHitReactionRootView {
    u8 unk0[0xC]; bHitReactionCommandEntry *sharedCommands, *reactionCommands;
    u8 unk14[0x16C]; bHitReactionCommandRange *sharedCommandRanges;
} bHitReactionRootView;

void bActorDispatchHitReactionCommands(UnkTask *);

#endif
