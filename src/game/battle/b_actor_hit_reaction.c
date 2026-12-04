/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_hit_reaction.h"
#include "game/battle/b_presentation.h"

#pragma dont_inline on
s32 bActorUsesStatusReactionOverride(UnkTask *task)
{
    bActorReactionWorkView *work = task->unk24;
    bActorReactionStateView *actor = work->actor;
    s32 statusMatch;
    switch (actor->actionKind) {
    default:
        if (actor->motionFlags & 4) {
            statusMatch = bActorTestStatusFlags(actor->slotId, 4);
            if (statusMatch != 0) {
                statusMatch = bActorTestStatusFlags(actor->slotId, 0x800000);
                if (statusMatch != 0) return 1;
            }
        }
        return 0;
    case 9: case 10:
        statusMatch = bActorTestStatusFlags(actor->slotId, 4);
        if (statusMatch != 0) {
            statusMatch = bActorTestStatusFlags(actor->slotId, 0x800000);
            if (statusMatch != 0) return 1;
        }
        return 0;
    case 11: case 0x20:
        statusMatch = bActorTestStatusFlags(actor->slotId, 4);
        if (statusMatch != 0) {
            statusMatch = bActorTestStatusFlags(actor->slotId, 0x800000);
            if (statusMatch != 0) {
                switch (actor->reactionSourceKind) {
                case 4: case 5: case 8: return 1;
                default: return 0;
                }
            }
        }
        return 0;
    }
}

#pragma dont_inline reset

void bActorClearHitReactionFlags(UnkTask *task)
{
    bActorReactionWorkView *work = task->unk24;
    bActorReactionStateView *actor = work->actor;
    actor->actionFlags &= ~0x60;
    actor->motionFlags &= ~0x04000000;
    actor->targetStatusFlags = 0;
}

void bActorUpdateHitReactionFlags(UnkTask *task)
{
    bActorReactionWorkView *work = task->unk24;
    bActorReactionStateView *actor = work->actor;
    if (bActorUsesStatusReactionOverride(task)) actor->targetStatusFlags &= 0x7FFFFFFF;
    if (actor->targetStatusFlags & 0x80000000) actor->actionFlags |= 0x40;
    else actor->actionFlags &= ~0x40;
    if (actor->targetStatusFlags & 0x40000000) {
        switch (actor->reactionSourceKind) {
        case 4: case 5: case 8:
            actor->actionFlags |= 0x20;
            break;
        default:
            actor->actionFlags &= ~0x20;
            break;
        }
    } else actor->actionFlags &= ~0x20;
}

static inline s32 descriptor_index(bActorReactionDescriptorView *descriptors)
{
    s32 descriptorIndex = 0;
    bActorReactionDescriptorView *descriptor = descriptors;
    for (;;) {
        if (descriptor->category == 3) break;
        if (descriptor->category == 0) return descriptorIndex;
        descriptor++;
        descriptorIndex++;
    }
    return -1;
}

void bActorApplyInitialDescriptorDrawFlags(UnkTask *task)
{
    bActorReactionWorkView *work = task->unk24;
    bActorReactionDescriptorView *descriptors = work->resource->actionTable->descriptors;
    s16 descriptorIndex = descriptor_index(descriptors);
    if (descriptors[descriptorIndex].flags & 0x40000) work->drawFlags = 4;
}
