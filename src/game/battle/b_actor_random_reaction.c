/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_random_reaction.h"

extern s32 rand(void);
extern void bSoundPlayTargetedReactionSequence(UnkTask *, s8);

void bActorStartRandomTargetedReaction(s8 actorId, s8 sourceActorId)
{
    /* [V] The no-choice route keeps incoming r31 in the original. */
    s16 reactionIndex;
    UnkTask *actorTask;
    s16 actionKind = -1;
    bActorRandomReactionStateView *actor;
    s16 reactionKinds[2] = {13, 12};
    s16 descriptorIndex;
    s16 candidateIndex;
    actorTask = bActorGetTaskByIdOrDefault(actorId);
    actor = (bActorRandomReactionStateView *)((bActorWork *)actorTask->unk24)->actor;
    actor->savedActionKind = actor->actionKind;
    for (candidateIndex = 0; candidateIndex < 2; candidateIndex++) {
        descriptorIndex = bActorSelectActionDescriptor(actorTask->unk24, reactionKinds[candidateIndex], -1, 1);
        if (descriptorIndex >= 0) break;
    }
    if (descriptorIndex < 0) actionKind = 3;
    while (actionKind < 0) {
        reactionIndex = rand() % 2;
        if (bActorSelectActionDescriptor(actorTask->unk24, reactionKinds[reactionIndex], -1, 1) >= 0)
            actionKind = reactionKinds[reactionIndex];
    }
    bActorRequestTargetedActionById(actorId, actionKind, sourceActorId);
    actor->actionFlags |= 8;
    if (actor->unk164 > -1.0f) bSoundPlayTargetedReactionSequence(actorTask, sourceActorId);
    switch (reactionIndex) {
    case 0: actor->actionCode = 0x34; break;
    case 1: actor->actionCode = 0x35; break;
    }
    taskFaceTarget(actorId, sourceActorId);
}
