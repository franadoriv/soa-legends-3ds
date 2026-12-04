#ifndef GAME_BATTLE_B_ACTION_STATUS_REACTION_H
#define GAME_BATTLE_B_ACTION_STATUS_REACTION_H

#include "game/task.h"

/* [V] Signed halfword +32 and pointer +1DC checked in 8002EEB0-8002EEFC.
 * [I] Partial actor/work views, not original declarations. */
typedef struct bActionStatusReactionActorView {
    u8 unk0[0x32]; s16 actionEffectKind; u8 unk34[0x1A8]; UnkTask *actionTask;
} bActionStatusReactionActorView;
typedef struct bActionStatusReactionWorkView {
    u8 unk0[0x4C]; bActionStatusReactionActorView *actor;
} bActionStatusReactionWorkView;

s32 bActorAllowsActionStatusReaction(UnkTask *);

#endif
