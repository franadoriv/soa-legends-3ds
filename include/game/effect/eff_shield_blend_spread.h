#ifndef GAME_EFFECT_EFF_SHIELD_BLEND_SPREAD_H
#define GAME_EFFECT_EFF_SHIELD_BLEND_SPREAD_H

#include "game/task.h"

/* [V] Word accesses checked in 800AE300-800AE4E0; the creator at
 * 800B2730-800B2780 allocates 0xB0 bytes and initializes remainingRings to three.
 * [I] Field names describe inferred roles; original declarations are unknown. */
typedef struct effShieldBlendSpreadWork {
    UnkTask *targetTask;
    s32 startNodeIndex;
    s32 remainingRings;
    s32 visitedNodes[37];
    s32 visitedCount;
    u32 unkA4;
    s32 blendInFrames;
    s32 fadeOutFrames;
} effShieldBlendSpreadWork;

typedef union effShieldBlendSpreadConversion {
    f64 value;
    struct {
        u32 high;
        u32 low;
    } words;
} effShieldBlendSpreadConversion;

/* The destination work has the same struct tag used by existing callers. */
struct fldSpecialActorWork;

void effShieldBlendSpreadTaskUpdate(UnkTask *task);
/* [V] R3 is a signed word and R4 addresses six output words. The original
 * helper remains external, including its unresolved negative-index path. */
void effShieldGetNodeNeighbors(s32 index, s32 neighbors[6]);
/* [V] 800B2DD4/800B2E74/800B2E7C return Boolean values; this callback
 * deliberately ignores the result and appends each new index regardless. */
BOOL effShieldSetNodeBlend(struct fldSpecialActorWork *work, s32 index,
                s32 blendInFrames, s32 fadeOutFrames, f32 strength);

extern f32 lbl_80348E70;
extern f32 lbl_80348E74;
extern f64 lbl_80348E78;

#endif
