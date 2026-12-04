/* UNIT_STATUS: Matching */
#include "game/battle/b_action_feedback_dispatch.h"
#include "game/battle/b_status_panel.h"

extern s32 bActionEffectUsesDamageFeedback(s8);
extern s32 bActionEffectIsHpRecovery(s8);
extern void bActorRequestStatusPanelFade(s16, s8, s16, s16);
extern void bActorStartActionFeedback(UnkTask *, s8);
extern void bActorAddStatusPanelIcons(s8, u16);
extern void bActorSetStatusPanelDisplayMode(s8, s16);
extern void bActorSetStatusPanelVisibility(s8, s32);

void bActorApplyPendingStatusPanelFeedback(UnkTask *task, s32 clearPendingFeedback, s16 fadeFrames)
{
    bPendingActionFeedbackActorWorkView *work = task->unk24;
    bPendingActionFeedbackActorView *actor = work->actor;
    if (fadeFrames != 0) bActorRequestStatusPanelFade(actor->slotId, 1, fadeFrames, 1);
    else bActorSetStatusPanelVisibility(actor->slotId, 1);
    if (actor->actionTask != 0) {
        switch (actor->feedbackMode) {
        case 6:
            if (actor->feedbackAmount >= 0) bStatusPanelSetAmount(actor->slotId, actor->feedbackAmount);
            bActorSetStatusPanelDisplayMode(actor->slotId, 6);
            bStatusPanelRemoveIcons(actor->slotId, 0xFD, 1);
            break;
        case 2:
            bActorSetStatusPanelDisplayMode(actor->slotId, 3);
            if (actor->feedbackAmount >= 0) bStatusPanelSetAmount(actor->slotId, actor->feedbackAmount);
            else bStatusPanelSetAmount(actor->slotId, 0);
            break;
        case 1:
            if (actor->feedbackAmount >= 0) bStatusPanelSetAmount(actor->slotId, -actor->feedbackAmount);
            else bStatusPanelSetAmount(actor->slotId, 0);
            /* fall through */
        case 0:
            bActorSetStatusPanelDisplayMode(actor->slotId, 6);
            bStatusPanelRemoveIcons(actor->slotId, 0x700, 1);
            break;
        case 8:
            if (actor->feedbackAmount >= 0) bStatusPanelSetAmount(actor->slotId, actor->feedbackAmount);
            else bStatusPanelSetAmount(actor->slotId, 0);
            bActorSetStatusPanelDisplayMode(actor->slotId, 6);
            bStatusPanelRemoveIcons(actor->slotId, 0xFF, 1);
            break;
        case 4:
            if (actor->feedbackAmount >= 0) {
                bActorSetStatusPanelDisplayMode(actor->slotId, 4);
                bStatusPanelSetAmount(actor->slotId, -actor->feedbackAmount);
            } else bActorSetStatusPanelDisplayMode(actor->slotId, 5);
            bStatusPanelRemoveIcons(actor->slotId, 0x7FB, 0);
            bActorAddStatusPanelIcons(actor->slotId, 4);
            break;
        case 5:
            if (actor->feedbackAmount >= 0) {
                bActorSetStatusPanelDisplayMode(actor->slotId, 4);
                bStatusPanelSetAmount(actor->slotId, -actor->feedbackAmount);
            } else bActorSetStatusPanelDisplayMode(actor->slotId, 5);
            bStatusPanelRemoveIcons(actor->slotId, 0x7FF, 0);
            bActorAddStatusPanelIcons(actor->slotId, 2);
            break;
        case 3: {
            s16 effectIndex;
            if (actor->feedbackAmount >= 0) {
                bActorSetStatusPanelDisplayMode(actor->slotId, 4);
                bStatusPanelSetAmount(actor->slotId, -actor->feedbackAmount);
            } else bActorSetStatusPanelDisplayMode(actor->slotId, 5);
            for (effectIndex = 0; effectIndex < 3; effectIndex++) {
                switch (actor->pendingEffectKinds[effectIndex]) {
                case 3: case 4: case 62:
                    bActorAddStatusPanelIcons(actor->slotId, 1);
                    break;
                case 63:
                    bActorAddStatusPanelIcons(actor->slotId, 0x100);
                    /* fall through */
                case 9: case 10: case 69:
                    bActorAddStatusPanelIcons(actor->slotId, 8);
                    break;
                case 11: case 70:
                    bActorAddStatusPanelIcons(actor->slotId, 0x10);
                    break;
                case 12: case 13: case 71:
                    bActorAddStatusPanelIcons(actor->slotId, 0x20);
                    break;
                case 14: case 72:
                    bActorAddStatusPanelIcons(actor->slotId, 0x40);
                    break;
                case 15:
                    bActorAddStatusPanelIcons(actor->slotId, 1);
                    bActorAddStatusPanelIcons(actor->slotId, 8);
                    bActorAddStatusPanelIcons(actor->slotId, 0x20);
                    break;
                case 20:
                    bActorAddStatusPanelIcons(actor->slotId, 0x400);
                    break;
                case 21:
                    bActorAddStatusPanelIcons(actor->slotId, 0x200);
                    break;
                case 26: case 73:
                    bActorAddStatusPanelIcons(actor->slotId, 0x80);
                    break;
                case 27: case 28:
                    bActorSetStatusPanelDisplayMode(actor->slotId, 6);
                    bStatusPanelRemoveIcons(actor->slotId, 2, 1);
                    break;
                case 33:
                    bActorAddStatusPanelIcons(actor->slotId, 0x100);
                    break;
                }
                actor->pendingEffectKinds[effectIndex] = -1;
            }
            break;
        }
        }
    }
    if (clearPendingFeedback != 0) actor->motionFlags &= ~0x08000000;
    actor->feedbackAmount = -1;
    actor->feedbackMode = -1;
}

#pragma dont_inline on
void bActorStartResultFeedback(UnkTask *task, s8 feedbackMode)
{
    bPendingActionFeedbackActorWorkView *work = task->unk24;
    bPendingActionFeedbackActorView *actor = work->actor;
    s32 amount = 0;
    s32 isDamage = 0;
    switch (actor->feedbackMode) {
    case 5:
        if (actor->feedbackAmount > 0) isDamage = 1;
        break;
    default:
        isDamage = bActionEffectUsesDamageFeedback((s8)actor->receivedEffectKind);
        break;
    }
    if (isDamage != 0 || bActionEffectIsHpRecovery((s8)actor->receivedEffectKind) != 0) {
        amount = actor->feedbackAmount;
        if (amount < 0) amount = 0;
        bActorSetStatusPanelVisibility(actor->slotId, 1);
        bActorSetStatusPanelDisplayMode(actor->slotId, 4);
        if (actor->receivedEffectKind == 66 && actor->slotId < 4) isDamage = 0;
        if (isDamage != 0) amount *= -1;
        bStatusPanelSetAmount(actor->slotId, amount);
        actor->feedbackAmount = -1;
    } else if (feedbackMode != 9) {
        s8 effectIndex;
        for (effectIndex = 0; effectIndex < 3; effectIndex++) {
            if (actor->pendingEffectKinds[effectIndex] >= 0) amount = (s8)(amount + 1);
        }
        if ((s8)amount == 0) feedbackMode = 7;
    }
    if (feedbackMode != 2 && !(actor->motionFlags & 0x04000000)) bActorStartActionFeedback(task, feedbackMode);
}
#pragma dont_inline reset

void bActorDispatchPendingActionFeedback(UnkTask *task)
{
    s8 feedbackMode = 2;
    bPendingActionFeedbackActorWorkView *work = task->unk24;
    bPendingActionFeedbackActorView *actor = work->actor;
    if (!(actor->actionFlags & 0x00100000)) {
        if (actor->actionTask != 0) {
            s8 effectIndex;
            if (!(actor->motionFlags & 0x08000000)) return;
            for (effectIndex = 0; effectIndex < 3; effectIndex++) {
                switch (actor->pendingEffectKinds[effectIndex]) {
                case 29: case 30: feedbackMode = 6; effectIndex = 99; break;
                case 16: feedbackMode = 0; effectIndex = 99; break;
                case 17: feedbackMode = 1; effectIndex = 99; break;
                case 27: case 28: case 47: feedbackMode = 8; effectIndex = 99; break;
                case 8: feedbackMode = 4; effectIndex = 99; break;
                case 6: feedbackMode = 5; effectIndex = 99; break;
                case 3: case 4: case 5: case 7: case 9: case 10: case 11:
                case 12: case 13: case 14: case 15: case 20: case 21: case 26:
                case 33: case 44: case 48: case 49: case 62: case 63: case 68:
                case 69: case 70: case 71: case 72: case 73:
                    feedbackMode = 3;
                    break;
                default:
                    feedbackMode = 2;
                    break;
                case -1:
                    break;
                }
            }
            if (actor->targetStatusFlags & 0x00800000) feedbackMode = 9;
            actor->feedbackMode = feedbackMode;
            if (!(actor->motionFlags & 0x00800000)) bActorStartResultFeedback(task, feedbackMode);
        } else {
            if (!(actor->motionFlags & 0x00800000)) bActorSetStatusPanelVisibility(actor->slotId, 1);
            else {
                actor->motionFlags &= ~0x00800000;
                actor->motionFlags |= 0x08000000;
            }
        }
    }
}
