#include "game/battle/b_action_feedback_delay.h"
#include "game/battle/b_actor.h"
#include "game/battle/b_presentation.h"
#include "game/battle/b_action_status_reaction.h"
#include "game/battle/b_action_feedback_dispatch.h"
#include "game/battle/b_actor_result.h"

extern bActorRootView lbl_8030A10C;
extern UnkTask *lbl_80309E24[], *lbl_803475A8;
/* [V] Calls use task, two signed halfwords, entry and node arguments.
 * The callee initializes its saved argument registers before dispatch. */
extern void bCommandDispatchActionRanges(UnkTask *, s16, s16, bActorCommandEntry *, bActorCommandNode *);
extern s32 bActorAllowsSharedMotionStatusReaction(UnkTask *);

static inline bActionFeedbackActorView *actor_at(UnkTask *task)
{
    return ((bActionFeedbackActorWorkView *)task->unk24)->actor;
}

static inline s32 selected_kind(s8 effectKind)
{
    switch (effectKind) {
    case 0: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
    case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17:
    case 24: case 25: case 26: case 65: case 68: case 69:
    case 70: case 71: case 72: case 73: return 1;
    default: return 0;
    }
}

static inline s32 allowed_kind(s8 effectKind)
{
    switch (effectKind) {
    case 0: case 4: case 6: case 8: case 17: case 44: case 62:
    case 65: case 66: case 68: case 69: case 70: case 71: case 72: case 73:
        return 1;
    default: return 0;
    }
}

/* NON_MATCHING: bActorGetSharedMotionReactionMode - Five result-width, single-exit and branch forms retain explicit signed-byte argument conversion and branch folding; complete leaf callee narrows the same byte and result remains exactly zero, one or two. */
s8 bActorGetSharedMotionReactionMode(u32 targetStatusFlags, bActionFeedbackActorView *actor)
{
    s8 result;
    if ((s32)bActorTestStatusFlags(actor->slotId, 0x200) != 0) result = 2;
    else result = (s8)((targetStatusFlags >> 29) & 1);
    return result;
}

static inline s32 choose_state(u32 targetStatusFlags, bActionFeedbackActorView *actor)
{
    if ((s32)bActorTestStatusFlags(actor->slotId, 0x200) != 0) return 2;
    else {
        if (targetStatusFlags & 0x20000000) return 1;
        else return 0;
    }
}

void bActorDelayedActionEffectsTask(UnkTask *task)
{
    bDelayedActionFeedbackWork *work = task->unk24;
    bActionFeedbackActorView *source = actor_at(work->sourceTask);
    bActionFeedbackActorView *target = actor_at(work->targetTask);
    s32 ready = 0;
    switch (task->unk19[0]) {
    case 0:
        source->actionFlags |= 0x40000;
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        switch (source->actionCode) {
        case 13:
            if ((s8)bActorPollActionCompletion(((bDelayedActionFeedbackWork *)task->unk24)->sourceTask) != 0) ready = 1;
            break;
        default:
            if (((bDelayedActionFeedbackWork *)task->unk24)->elapsedFrames >= 100) ready = 1;
            break;
        }
        if (ready) {
            source->actionKind = ((bDelayedActionFeedbackWork *)task->unk24)->actionKind;
            source->actionSubtype = ((bDelayedActionFeedbackWork *)task->unk24)->actionSubtype;
            source->targetId = target->slotId;
            source->actionFlags &= ~0x8000;
            bCommandDispatchActionRanges(((bDelayedActionFeedbackWork *)task->unk24)->sourceTask,
                source->actionKind, source->actionSubtype, lbl_8030A10C.unk10, lbl_8030A10C.unk184);
            task->unk19[0] = 2;
        }
        break;
    case 2:
        task->unk18 |= 0x40;
        return;
    }
    ((bDelayedActionFeedbackWork *)task->unk24)->elapsedFrames++;
}

/* NON_MATCHING: bActorDelayedSharedMotionReactionTask - Five switch, cursor and declaration forms retain signed-byte argument conversions and pointer-register allocation; full state/counter, twelve-slot scan, alias reload and call paths were reviewed. */
void bActorDelayedSharedMotionReactionTask(UnkTask *task)
{
    bActionFeedbackActorView *target, *source;
    UnkTask *candidate;
    bDelayedActionFeedbackWork *work = task->unk24;
    source = actor_at(work->sourceTask);
    target = actor_at(work->targetTask);
    switch (task->unk19[0]) {
    case 0:
        target->actionFlags |= 0x80000;
        target->actionFlags |= 0x40000;
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        switch (((bDelayedActionFeedbackWork *)task->unk24)->elapsedFrames) {
        case 90:
            taskFaceTarget(source->slotId, target->slotId);
            bCommandDispatchActionRanges(((bDelayedActionFeedbackWork *)task->unk24)->sourceTask,
                30, 43, lbl_8030A10C.unk10, lbl_8030A10C.unk184);
            if (bActorGetSharedMotionReactionMode(0, target) == 2) {
                bCommandDispatchActionRanges(((bDelayedActionFeedbackWork *)task->unk24)->targetTask,
                    30, 25, lbl_8030A10C.unkC, lbl_8030A10C.unk180);
            } else {
                s16 actorIndex;
                for (actorIndex = 0; actorIndex < 12; actorIndex++) {
                    candidate = lbl_80309E24[actorIndex];
                    if (candidate != 0) {
                        if (isOnOpposingSide(actor_at(candidate)->slotId,
                            ((bDelayedActionFeedbackWork *)task->unk24)->sourceTask) == 0) {
                            bCommandDispatchActionRanges(candidate, 35, -1,
                                lbl_8030A10C.unkC, lbl_8030A10C.unk180);
                        }
                    }
                }
            }
            task->unk19[0] = 2;
            break;
        }
        break;
    case 2:
        bActorFlushPendingActionCompletion((bActorState *)target);
        task->unk18 |= 0x40;
        return;
    }
    ((bDelayedActionFeedbackWork *)task->unk24)->elapsedFrames++;
}

/* NON_MATCHING: bActorApplyAction24TargetFeedback - Five predicate, decision-width, declaration and short-circuit forms retain signed-byte conversions and saved-register allocation; all classification sets, repeated-query paths, side effects and complete callees were reviewed. */
void bActorApplyAction24TargetFeedback(UnkTask *task)
{
    s32 reactionSelection;
    bActionFeedbackActorView *source;
    u32 targetStatusFlags;
    u8 previousTargetId;
    UnkTask *targetTask;
    bActionFeedbackActorView *target;
    source = actor_at(task);
    reactionSelection = selected_kind((s8)source->actionEffectKind);
    targetTask = bActorGetTargetTask(task);
    previousTargetId = source->targetId;
    target = actor_at(targetTask);
    if (bActorAllowsSharedMotionStatusReaction(task) == 0) target->targetStatusFlags &= ~0x20000000;
    targetStatusFlags = target->targetStatusFlags;
    if (source->actionEffectKind == 66) {
        if (isOnOpposingSide(target->slotId, task) != 0) reactionSelection = 1;
        else reactionSelection = 0;
    }
    if (reactionSelection) {
        reactionSelection = choose_state(targetStatusFlags, source);
        if (((targetStatusFlags & 0x20000000) && bActorUsesSharedActionMotion(task) != 0) ||
            (bActorUsesSharedActionMotion(task) != 0 && (s8)reactionSelection == 2)) {
            if ((s8)reactionSelection == 1) {
                bCommandDispatchActionRanges(targetTask, 35, -1, lbl_8030A10C.unkC, lbl_8030A10C.unk180);
            } else if ((s8)reactionSelection == 2) {
                bCommandDispatchActionRanges(task, 30, 25, lbl_8030A10C.unkC, lbl_8030A10C.unk180);
            }
            bActorRecordCompletedAction((bActorState *)target);
            target->actionComplete = 1;
        } else {
            if (bActorAllowsActionStatusReaction(task) != 0) {
                reactionSelection = allowed_kind((s8)source->actionEffectKind);
                if (targetStatusFlags & 0x08000000) target->targetStatusFlags |= 0x00800000;
                bActorRequestHitReaction(source->targetId, source->slotId, 24);
                if (!reactionSelection) target->actionFlags |= 0x20;
            } else bActorRequestHitReaction(source->targetId, source->slotId, 24);
        }
        bActorRecordTargetResult((bActorResultFeedbackView *)source, previousTargetId);
        if (source->flags & 0x40000000) source->motionFlags |= 0x04000000;
    } else {
        reactionSelection = choose_state(targetStatusFlags, source);
        if (((targetStatusFlags & 0x20000000) && bActorUsesSharedActionMotion(task) != 0) ||
            (bActorUsesSharedActionMotion(task) != 0 && (s8)reactionSelection == 2)) {
            if ((s8)reactionSelection == 1) {
                bCommandDispatchActionRanges(targetTask, 35, -1, lbl_8030A10C.unkC, lbl_8030A10C.unk180);
            } else if ((s8)reactionSelection == 2) {
                bCommandDispatchActionRanges(task, 30, 25, lbl_8030A10C.unkC, lbl_8030A10C.unk180);
            }
            bActorRecordCompletedAction((bActorState *)target);
            target->actionComplete = 1;
        } else {
            bCommandDispatchActionRanges(targetTask, source->actionKind, source->actionSubtype,
                lbl_8030A10C.unkC, lbl_8030A10C.unk180);
            target->actionComplete = 1;
            bActorRecordTargetResult((bActorResultFeedbackView *)source, previousTargetId);
            bActorDispatchPendingActionFeedback(targetTask);
            bActorRecordCompletedAction((bActorState *)target);
        }
    }
}

void bActorCreateDelayedActionEffects(UnkTask *task)
{
    s16 actionKind, actionSubtype;
    UnkTask *targetTask, *createdTask;
    bActorGetOriginalActionKey(task, &actionKind, &actionSubtype);
    targetTask = bActorGetTargetTask(task);
    createdTask = taskCreateAfterCurrent(lbl_803475A8, bActorDelayedActionEffectsTask);
    memAllocFilled(&createdTask->unk24, sizeof(bDelayedActionFeedbackWork), 0);
    ((bDelayedActionFeedbackWork *)createdTask->unk24)->sourceTask = task;
    ((bDelayedActionFeedbackWork *)createdTask->unk24)->targetTask = targetTask;
    ((bDelayedActionFeedbackWork *)createdTask->unk24)->actionKind = actionKind;
    ((bDelayedActionFeedbackWork *)createdTask->unk24)->actionSubtype = actionSubtype;
}

void bActorCreateDelayedSharedMotionReaction(UnkTask *task, s16 actionKind, s16 actionSubtype)
{
    UnkTask *targetTask = bActorGetTargetTask(task);
    UnkTask *createdTask = taskCreateAfterCurrent(lbl_803475A8, bActorDelayedSharedMotionReactionTask);
    memAllocFilled(&createdTask->unk24, sizeof(bDelayedActionFeedbackWork), 0);
    ((bDelayedActionFeedbackWork *)createdTask->unk24)->sourceTask = targetTask;
    ((bDelayedActionFeedbackWork *)createdTask->unk24)->targetTask = task;
    ((bDelayedActionFeedbackWork *)createdTask->unk24)->actionKind = actionKind;
    ((bDelayedActionFeedbackWork *)createdTask->unk24)->actionSubtype = actionSubtype;
}
