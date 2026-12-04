#include "game/battle/b_actor_target_feedback.h"
#include "game/battle/b_actor.h"
#include "game/battle/b_action_feedback_dispatch.h"
#include "game/battle/b_presentation.h"

extern s32 bActionEffectUsesStatusReaction(s16);
extern s32 bActionEffectUsesDamageFeedback(s8);
extern void bActorAccumulateStatusFlags(UnkTask *, u32 *);
extern void bActorApplyAction24TargetFeedback(UnkTask *);
extern void bActorRecordTargetResult(bActionTargetFeedbackActorView *, s8);
extern void bActorStartRandomTargetedReaction(s8, s8);
extern void bActorRestoreStatusPanel(s8, s16);
extern void bSoundPlayActorBank7Sequence(bActionTargetFeedbackActorView *, s8);
extern UnkTask *lbl_80347394;

static inline bActionTargetFeedbackActorView *actor_at(UnkTask *task)
{
    bActionTargetFeedbackWorkView *work = task->unk24;
    return work->actor;
}

static inline s32 no_positive_effect(bActionTargetFeedbackActorView *actor)
{
    s8 effectIndex;
    for (effectIndex = 0; effectIndex < 3; effectIndex++) {
        if (actor->pendingEffectKinds[effectIndex] > 0) return 0;
    }
    return 1;
}

static inline s32 is_eligible(UnkTask *task)
{
    bActionTargetFeedbackActorView *sourceActor = actor_at(task);
    if (sourceActor->actionTask != 0) return bActionEffectUsesStatusReaction(sourceActor->actionEffectKind);
    else {
        bActionTargetFeedbackWorkView *work = lbl_80347394->unk24;
        if (work->overrideFlags & 0x400) return 1;
        return 0;
    }
}

/* NON_MATCHING: bActorApplyActionTargetFeedback - Six new source forms retain exchanged R28/R30 actor and task roots; full service closure preserves the required inherited R31 and every branch, access and call. */
s32 bActorApplyActionTargetFeedback(UnkTask *task)
{
    s32 allowsStatusReaction;
    UnkTask *targetTask;
    bActionTargetFeedbackActorView *target;
    bActionTargetFeedbackActorView *actor;
    s32 reactionHandled = 0;
    s8 targetId;
    s32 targetHasActionTask = 0;
    s8 savedTargetId;
    u32 targetStatusFlags = 0;

    actor = actor_at(task);
    bActorRestoreOriginalAction((bActorState *)actor);
    targetTask = bActorGetTargetTask(task);
    target = actor_at(targetTask);
    targetId = actor->targetId;
    allowsStatusReaction = is_eligible(task);
    if (target->actionTask != 0) targetHasActionTask = 1;
    targetStatusFlags = target->targetStatusFlags;
    switch (actor->actionKind) {
    case 24:
        if (actor->actionFlags & 0x80) {
            UnkTask *alternateTargetTask;
            u32 *alternateStatusFlags;
            savedTargetId = actor->targetId;
            actor->targetId = actor->alternateTargetId;
            alternateTargetTask = bActorGetTargetTask(task);
            alternateStatusFlags = &actor_at(alternateTargetTask)->targetStatusFlags;
            *alternateStatusFlags = 0;
            bActorAccumulateStatusFlags(alternateTargetTask, alternateStatusFlags);
            bActorApplyAction24TargetFeedback(task);
            actor->targetId = savedTargetId;
        } else bActorApplyAction24TargetFeedback(task);
        break;
    case 29: {
        s8 resolvedTargetId;
        if (actor->actionFlags & 0x80) {
            savedTargetId = actor->targetId;
            actor->targetId = actor->alternateTargetId;
            targetTask = bActorGetTargetTask(task);
            target = actor_at(targetTask);
        }
        targetStatusFlags = 0;
        bActorAccumulateStatusFlags(targetTask, &targetStatusFlags);
        resolvedTargetId = actor->targetId;
        if (bActorFindTaskById(resolvedTargetId) != 0) {
            if (targetHasActionTask) {
                bActorRecordTargetResult(actor, resolvedTargetId);
                if (target->flags & 0x40000000) target->motionFlags |= 0x04000000;
                target->targetStatusFlags = targetStatusFlags;
                if (actor->targetId == actor->slotId && target->feedbackAmount <= 0 &&
                    target->pendingEffectKinds[0] < 0 && target->pendingEffectKinds[1] < 0 && target->pendingEffectKinds[2] < 0) {
                    reactionHandled = 1;
                    allowsStatusReaction = 0;
                }
            }
            if (!reactionHandled && bActionEffectUsesDamageFeedback((s8)target->receivedEffectKind))
                reactionHandled = bActorRequestHitReaction(actor->targetId, actor->slotId, actor->actionKind);
            if (allowsStatusReaction) {
                s32 noPositivePendingEffect;
                if (targetStatusFlags & 0x08000000) noPositivePendingEffect = no_positive_effect(target);
                else noPositivePendingEffect = 0;
                if (noPositivePendingEffect) target->targetStatusFlags |= 0x00800000;
                if (!reactionHandled) {
                    reactionHandled = bActorRequestHitReaction(actor->targetId, actor->slotId, actor->actionKind);
                    if (reactionHandled) target->actionFlags |= 0x20;
                }
            }
            if (!reactionHandled && bActionEffectUsesDamageFeedback((s8)target->receivedEffectKind))
                reactionHandled = bActorRequestHitReaction(actor->targetId, actor->slotId, actor->actionKind);
            if (!reactionHandled && actor->targetId == actor->slotId) bActorDispatchPendingActionFeedback(targetTask);
        }
        /* [V] The condition is reloaded after calls, as in the original. */
        if (actor->actionFlags & 0x80) actor->targetId = savedTargetId;
        break;
    }
    case 4: case 5: case 8: case 9: case 10: {
        s32 reactionRequested;
        if (!(actor->actionFlags & 0x00100000) && targetHasActionTask) {
            bActionTargetFeedbackActorView *refreshedTarget;
            bActorRecordTargetResult(actor, targetId);
            refreshedTarget = actor_at(targetTask);
            refreshedTarget->targetStatusFlags &= 0x7BFFFFFF;
            refreshedTarget->targetStatusFlags &= ~0x01000000;
            {
                s32 statusMatch = bActorTestStatusFlags(refreshedTarget->slotId, 1);
                if (statusMatch != 0) refreshedTarget->targetStatusFlags |= 0x80000000;
            }
            targetStatusFlags = target->targetStatusFlags;
            if (target->flags & 0x80000000) targetStatusFlags |= 0x01000000;
            else if (target->flags & 0x40000000) target->motionFlags |= 0x04000000;
            else if (target->flags & 0x20000000) targetStatusFlags |= 0x04000000;
            target->targetStatusFlags = targetStatusFlags;
        }
        if (actor->actionFlags & 0x00100000) {
            bActorStartRandomTargetedReaction(targetId, actor->slotId);
            actor->actionFlags &= ~0x00100000;
            break;
        }
        if (targetStatusFlags & 0x01000000) {
            if (!bActorRequestTargetedActionById(targetId, 13, actor->slotId))
                bActorRequestHitReaction(targetId, actor->slotId, actor->actionKind);
            bActorRestoreStatusPanel(targetId, 0);
            bSoundPlayActorBank7Sequence(actor, targetId);
            break;
        }
        if (targetStatusFlags & 0x04000000) {
            switch (actor->actionKind) {
            case 5:
                reactionRequested = bActorRequestTargetedActionById(targetId, 10, actor->slotId);
                break;
            case 4: case 8:
                reactionRequested = bActorRequestTargetedActionById(targetId, 9, actor->slotId);
                break;
            default:
                reactionRequested = bActorRequestHitReaction(targetId, actor->slotId, actor->actionKind);
                break;
            }
            if (lbl_80347394 != 0) {
                bActionTargetFeedbackWorkView *work = lbl_80347394->unk24;
                work->overrideFlags &= ~0x1000;
            }
        } else reactionRequested = bActorRequestHitReaction(targetId, actor->slotId, actor->actionKind);
        if (allowsStatusReaction) {
            if (targetStatusFlags & 0x08000000) target->targetStatusFlags |= 0x00800000;
            else if (!reactionRequested) reactionRequested = bActorRequestHitReaction(targetId, actor->slotId, actor->actionKind);
        }
        if (!reactionRequested) bActorRequestHitReaction(targetId, actor->slotId, actor->actionKind);
        break;
    }
    case 17: {
        s32 statusMatch = bActorTestStatusFlags(actor->slotId, 0x1000);
        if (statusMatch != 0) bActorRestoreStatusPanel(actor->slotId, 0);
        break;
    }
    }
    return 1;
}
