#include "game/battle/b_action_feedback_results.h"
#include "game/battle/b_presentation.h"
#include "game/battle/b_actor_helpers.h"
#include "game/battle/b_actor_action_state.h"
#include "game/battle/b_status_panel.h"

extern bActionFeedbackContextView lbl_8030A10C;
extern UnkTask *lbl_80347394;
extern s16 lbl_80347378;
extern s32 lbl_8034733C;
extern UnkTask *bEffectCreateCountedTask(UnkTaskCallback);
extern s32 bGetMldFileRefCountTotal(s32), bActorGetResult(s32);
extern void bCommandDispatchActionRanges(UnkTask *, s16, s16, bActorCommandEntry *, bActorCommandNode *);

static inline void bActorFeedbackSetPanelDisplayMode(s8 actorId, s16 displayMode)
{
    UnkTask *gateTask = lbl_80347394;
    if ((gateTask != 0 && (((bActionFeedbackGateWorkView *)gateTask->unk24)->flags & 0x10)) ||
        (gateTask == 0 && actorId >= 0)) bStatusPanelSetDisplayMode(actorId, displayMode);
}

static inline void bActorFeedbackAddPanelIcons(s8 actorId, u16 iconMask)
{
    UnkTask *gateTask = lbl_80347394;
    if ((gateTask != 0 && (((bActionFeedbackGateWorkView *)gateTask->unk24)->flags & 0x10)) ||
        (gateTask == 0 && actorId >= 0)) bStatusPanelAddIcons(actorId, iconMask);
}

static inline void bActorFeedbackSetPanelVisibility(s8 actorId, s32 show)
{
    UnkTask *gateTask = lbl_80347394;
    if ((gateTask != 0 && (((bActionFeedbackGateWorkView *)gateTask->unk24)->flags & 0x10)) ||
        (gateTask == 0 && actorId >= 0)) {
        s16 animationState = bStatusPanelGetAnimationState(actorId);
        if (animationState >= 3 || animationState < 1) {
            if (show) {
                if (lbl_8034733C >= 10 || lbl_8034733C < 7) bStatusPanelShow(actorId);
            } else bStatusPanelHide(actorId);
        }
    }
}

static inline void bActorFeedbackRestorePanel(s8 actorId, s16 fadeFrames)
{
    bActorFeedbackSetPanelDisplayMode(actorId, 9);
    if (fadeFrames != 0) {
        bStatusPanelGetAnimationState(actorId);
        bStatusPanelRequestFade(actorId, 1, fadeFrames, 1);
    } else bActorFeedbackSetPanelVisibility(actorId, 1);
}

void bActorStartActionFeedback(UnkTask *task, s8 feedbackMode)
{
    bActionFeedbackActorView *actor = ((bActionFeedbackActorWorkView *)task->unk24)->actor;
    UnkTask *feedbackTask = bEffectCreateCountedTask(bActorActionFeedbackTask);
    bActionFeedbackWork *work;
    memAllocFilled(&feedbackTask->unk24, sizeof(bActionFeedbackWork), 0);
    work = feedbackTask->unk24;
    work->effectKinds[0] = actor->pendingEffectKinds[0];
    work->effectKinds[1] = actor->pendingEffectKinds[1];
    work->effectKinds[2] = actor->pendingEffectKinds[2];
    work->feedbackMode = feedbackMode;
    work->actorTask = task;
}

/* NON_MATCHING: bActorClearBusyIfFeedbackIdle - Five signed-mask, cached-flags, context-pointer and early-exit forms retain only volatile register allocation; full signed shift, active test and halfword clear sequence agree. */
void bActorClearBusyIfFeedbackIdle(s16 actorId)
{
    u32 activeFeedbackActorMask = lbl_8030A10C.activeFeedbackActorMask;
    u32 actorMask = 1u << actorId;
    if (activeFeedbackActorMask & actorMask) return;
    lbl_80347378 &= ~actorMask;
}

void bActorRefreshChangedStatusIcons(void)
{
    if (!(lbl_8030A10C.flags & 0x10000000)) {
        bActorClearChangedStatusIconsForSide(0);
        bActorClearChangedStatusIconsForSide(1);
        bActorSnapshotStatusFlags();
    }
}

/* NON_MATCHING: bActorActionFeedbackTask - A three-worker permuter run and loop-index declaration hoist fix saved-register allocation; the shared bActorIsTaskRegistered signed-byte prototype still omits the reference's caller byte extension. */
void bActorActionFeedbackTask(UnkTask *task)
{
    bActionFeedbackWork *work = task->unk24;
    bActionFeedbackActorView *actor;
    s16 effectIndex;
    s16 reactionAction = -1;
    if (task->unk19[0] != 0 && bActorIsTaskRegistered(work->actorId) == 0) {
        task->unk19[0] = 6;
        actor = 0;
    } else {
        actor = ((bActionFeedbackActorWorkView *)
            ((bActionFeedbackWork *)task->unk24)->actorTask->unk24)->actor;
        if (actor->actionTask == 0) task->unk19[0] = 6;
    }
    switch (task->unk19[0]) {
    case 0:
        lbl_80347378 |= 1u << actor->slotId;
        actor->flags |= 0x01000000;
        work->actorId = actor->slotId;
        lbl_8030A10C.activeFeedbackActorMask |= 1u << work->actorId;
        if (lbl_8034733C != 5) break;
        if ((s16)bGetMldFileRefCountTotal(1) != 0 && !(lbl_8030A10C.flags & 0x20000000)) break;
        if (actor->motionComplete == 0) break;
        task->unk19[0] = 1;
        lbl_8030A10C.flags |= 0x20000000;
        /* fall through */
    case 1:
        task->unk19[0] = 3;
        bActorFeedbackSetPanelVisibility(actor->slotId, 1);
        switch (work->feedbackMode) {
        case 9:
            bActorFeedbackSetPanelVisibility(actor->slotId, 0);
            bCommandDispatchActionRanges(((bActionFeedbackWork *)task->unk24)->actorTask,
                33, -1, lbl_8030A10C.sharedCommands, lbl_8030A10C.sharedCommandNodes);
            task->unk19[0] = 2;
            /* fall through */
        case 7:
            bActorFeedbackRestorePanel(actor->slotId, 0);
            break;
        case 6:
            bActorFeedbackSetPanelDisplayMode(actor->slotId, 6);
            bStatusPanelRemoveIcons(actor->slotId, 0xFD, 1);
            break;
        case 1:
            if (actor->feedbackAmount >= 0) bStatusPanelSetAmount(actor->slotId, -actor->feedbackAmount);
            else bStatusPanelSetAmount(actor->slotId, 0);
            /* fall through */
        case 0:
            bActorFeedbackSetPanelDisplayMode(actor->slotId, 6);
            bStatusPanelRemoveIcons(actor->slotId, 0x700, 1);
            break;
        case 8:
            if (actor->feedbackAmount >= 0) bStatusPanelSetAmount(actor->slotId, actor->feedbackAmount);
            else bStatusPanelSetAmount(actor->slotId, 0);
            bActorFeedbackSetPanelDisplayMode(actor->slotId, 6);
            bStatusPanelRemoveIcons(actor->slotId, 0xFF, 1);
            break;
        case 4:
            bStatusPanelRemoveIcons(actor->slotId, 0x7FB, 0);
            bActorFeedbackAddPanelIcons(actor->slotId, 4);
            reactionAction = 22;
            break;
        case 5:
            if (actor->feedbackAmount >= 0) {
                bActorFeedbackSetPanelDisplayMode(actor->slotId, 4);
                bStatusPanelSetAmount(actor->slotId, -actor->feedbackAmount);
            } else bActorFeedbackSetPanelDisplayMode(actor->slotId, 5);
            bStatusPanelRemoveIcons(actor->slotId, 0x7FF, 0);
            bActorFeedbackAddPanelIcons(actor->slotId, 2);
            break;
        case 3: {
            for (effectIndex = 0; effectIndex < 3; effectIndex++) {
                s16 effectKind = work->effectKinds[effectIndex];
                switch (effectKind) {
                case 48: case 49: bActorFeedbackSetPanelDisplayMode(actor->slotId, 10); break;
                case 44: bActorFeedbackSetPanelDisplayMode(actor->reactionSourceId, 4); break;
                default: if (effectKind >= 0) bActorFeedbackSetPanelDisplayMode(actor->slotId, 5); break;
                }
                /* [V] The reference reloads this entry after the preceding
                 * state call; that call may alias the work array. */
                switch (work->effectKinds[effectIndex]) {
                case 48: case 49:
                    bStatusPanelSetAmount(actor->slotId, actor->feedbackAmount);
                    break;
                case 44: {
                    s16 resultAmount = bActorGetResult(actor->slotId);
                    bActorFeedbackSetPanelVisibility(actor->reactionSourceId, 1);
                    bStatusPanelSetAmount(actor->reactionSourceId, resultAmount);
                    task->unk19[0] = 4;
                    break;
                }
                case 3: case 4: case 62:
                    bActorFeedbackAddPanelIcons(actor->slotId, 1);
                    reactionAction = 20;
                    break;
                case 63:
                    bActorFeedbackAddPanelIcons(actor->slotId, 0x100);
                    /* fall through */
                case 9: case 10: case 69:
                    bActorFeedbackAddPanelIcons(actor->slotId, 8);
                    reactionAction = 23;
                    break;
                case 11: case 70:
                    bActorFeedbackAddPanelIcons(actor->slotId, 0x10);
                    reactionAction = 24;
                    break;
                case 12: case 13: case 71:
                    bActorFeedbackAddPanelIcons(actor->slotId, 0x20);
                    reactionAction = 25;
                    break;
                case 14: case 72:
                    bActorFeedbackAddPanelIcons(actor->slotId, 0x40);
                    reactionAction = 26;
                    break;
                case 20: bActorFeedbackAddPanelIcons(actor->slotId, 0x400); break;
                case 21: bActorFeedbackAddPanelIcons(actor->slotId, 0x200); break;
                case 26: case 73:
                    bActorFeedbackAddPanelIcons(actor->slotId, 0x80);
                    reactionAction = 28;
                    break;
                case 27: case 28: bStatusPanelRemoveIcons(actor->slotId, 2, 0); break;
                case 33: bActorFeedbackAddPanelIcons(actor->slotId, 0x100); break;
                case 7:
                    bStatusPanelRemoveIcons(actor->slotId, 0x7FB, 0);
                    bActorFeedbackAddPanelIcons(actor->slotId, 4);
                    reactionAction = 22;
                    break;
                case 5: case 6: case 68:
                    bStatusPanelRemoveIcons(actor->slotId, 0x7FD, 0);
                    bActorFeedbackAddPanelIcons(actor->slotId, 2);
                    reactionAction = 21;
                    break;
                }
                actor->pendingEffectKinds[effectIndex] = -1;
            }
            break;
        }
        }
        if (reactionAction != 21 && reactionAction >= 0) {
            bActorWork *actorWork = ((bActionFeedbackWork *)task->unk24)->actorTask->unk24;
            if (bActorModelFileNameToPartyIndex(actorWork->resource->fileName) >= 0 && (s8)bActorClassifyRemainingSides() == 1) reactionAction = -1;
        }
        if (reactionAction >= 0) {
            switch (reactionAction) {
            case 22:
                bCommandDispatchActionRanges(((bActionFeedbackWork *)task->unk24)->actorTask,
                    30, reactionAction, lbl_8030A10C.sharedCommands, lbl_8030A10C.sharedCommandNodes);
                task->unk19[0] = 2;
                break;
            default:
                if (!(actor->motionFlags & 0x100)) {
                    bCommandDispatchActionRanges(((bActionFeedbackWork *)task->unk24)->actorTask,
                        30, reactionAction, lbl_8030A10C.sharedCommands, lbl_8030A10C.sharedCommandNodes);
                    task->unk19[0] = 2;
                }
                break;
            }
        }
        break;
    case 2:
        if ((s16)bGetMldFileRefCountTotal(1) == 0) task->unk19[0] = 5;
        break;
    case 3:
        if (work->delayFrames >= 20) task->unk19[0] = 5;
        else work->delayFrames++;
        break;
    case 4:
        if ((s16)bStatusPanelGetAnimationState(actor->reactionSourceId) != 3) task->unk19[0] = 5;
        break;
    case 5:
        if ((s16)bStatusPanelGetAnimationState(actor->slotId) != 3) {
            actor->flags &= ~0x01000000;
            bActorClearChangedStatusIcons(actor->slotId);
            bActorSnapshotStatusFlagsById(actor->slotId);
            task->unk19[0] = 6;
        }
        break;
    case 6: {
        s16 busyActorMask = lbl_80347378;
        u32 actorMask = 1u << work->actorId;
        u32 activeFeedbackActorMask = lbl_8030A10C.activeFeedbackActorMask;
        lbl_80347378 = busyActorMask & ~actorMask;
        actorMask = 1u << work->actorId;
        lbl_8030A10C.activeFeedbackActorMask = activeFeedbackActorMask & ~actorMask;
        task->unk18 |= 0x40;
        lbl_8030A10C.activeTaskCount--;
        break;
    }
    }
}

void bActorRestoreStatusPanel(s8 actorId, s16 fadeFrames)
{
    bActorFeedbackRestorePanel(actorId, fadeFrames);
}
