#ifndef GAME_BATTLE_B_ACTOR_TARGET_STATUS_H
#define GAME_BATTLE_B_ACTOR_TARGET_STATUS_H

#include "game/battle/b_actor.h"

s32 bActorCollectSharedMotionTargetStatus(UnkTask *, u32 *);
void bActorRefreshAllTargetStatusFlags(void);
void bActorAccumulateTargetStatusFlags(UnkTask *, u32 *);
void bActorAccumulateStatusFlags(UnkTask *, u32 *);

#endif
