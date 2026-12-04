#ifndef GAME_BATTLE_B_ACTOR_RANDOM_REACTION_H
#define GAME_BATTLE_B_ACTOR_RANDOM_REACTION_H

#include "game/battle/b_actor.h"

/* [V] Field widths checked throughout 8002EB4C-8002ECA4.
 * [I] Partial view and offset names are not historical declarations. */
typedef struct bActorRandomReactionStateView {
    u8 unk0[6]; s16 actionKind; u8 unk8[2]; s16 savedActionKind; u8 unkC[0x14];
    s16 actionCode; u8 unk22[0xCA]; u32 actionFlags; u8 unkF0[0x74]; f32 unk164;
} bActorRandomReactionStateView;

void bActorStartRandomTargetedReaction(s8, s8);

#endif
