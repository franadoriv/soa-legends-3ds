/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_hit_reaction_commands.h"
#include "game/battle/b_presentation.h"

extern UnkTask *lbl_80309E24[14];
extern bHitReactionRootView lbl_8030A10C;
extern s16 bCommandDispatchMatchingRanges(UnkTask *, s16, s16, bHitReactionCommandEntry *, bHitReactionCommandRange *);
extern s32 bCommandDispatchRangeForAction(UnkTask *, s16, s16, bHitReactionCommandEntry *, bHitReactionCommandRange *, u8);
extern s32 bCommandHasMatchingEntry(bHitReactionCommandEntry *, s16, s16, s16, s16, s32, bHitReactionCommandRange *);

static inline UnkTask *find_task(s8 slotId)
{
    s8 slotIndex;
    for (slotIndex = 0; slotIndex < 14; slotIndex++) {
        UnkTask *task = lbl_80309E24[slotIndex];
        if (task != 0) {
            bHitReactionWorkView *work = task->unk24;
            if (work->actor->slotId == slotId) return lbl_80309E24[slotIndex];
        }
    }
    return 0;
}

void bActorDispatchHitReactionCommands(UnkTask *actorTask)
{
    bHitReactionWorkView *work = actorTask->unk24;
    bHitReactionActorView *actor = work->actor;
    s32 skipSourceCommands = 0;
    s32 hasStatus10 = bActorTestStatusFlags(actor->slotId, 0x10);

    if (hasStatus10 != 0) {
        bHitReactionCommandEntry *entries = ((bHitReactionWorkView *)actorTask->unk24)->resource->commands;
        if (bCommandHasMatchingEntry(entries, 0x1E, 0x26, -1, -1, 0, actor->commandRanges)) {
            bCommandDispatchRangeForAction(actorTask, 0x1E, 0x26, entries, 0, 1);
        } else bCommandDispatchRangeForAction(actorTask, 0x1E, 0x26, lbl_8030A10C.reactionCommands, 0, 1);
        if (find_task(actor->reactionSourceId) != 0) {
            switch (actor->reactionSourceKind) {
            case 4: case 5: case 9: case 10:
                skipSourceCommands = 1;
                break;
            }
        }
    }
    if ((actor->actionFlags & 0x2000) || skipSourceCommands) {
        actor->actionFlags &= ~0x2000;
    } else {
        if (!(actor->motionFlags & 0x04000000) && actor->idleDescriptorOverride != 0 &&
            (actor->targetStatusFlags & 0x04000000)) {
            bCommandDispatchRangeForAction(actorTask, 0x1E, 0x26, lbl_8030A10C.reactionCommands, 0, 1);
        } else {
            actor->actionFlags |= 0x800;
            if (bCommandDispatchMatchingRanges(actorTask, actor->reactionSourceKind, actor->reactionSourceSubtype,
                              lbl_8030A10C.sharedCommands, lbl_8030A10C.sharedCommandRanges) == 0) {
                actor->actionFlags |= 0x1000;
                bCommandDispatchMatchingRanges(actorTask, 0x20, actor->reactionSourceSubtype,
                            lbl_8030A10C.sharedCommands, lbl_8030A10C.sharedCommandRanges);
                actor->actionFlags &= ~0x1000;
            }
            actor->actionFlags &= ~0x800;
        }
    }
}
