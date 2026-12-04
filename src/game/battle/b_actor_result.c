#include "game/battle/b_actor_result.h"
#include "game/battle/b_actor.h"
#include "game/battle/b_escape_check.h"

extern void bDispatchPendingActorResult(s32, s32);
extern s32 bActorGetResult(s32);
extern UnkTask *lbl_80309700[];
extern bEscapeActorStatsView *lbl_80309DE4[];
extern bActorHitResultStateView lbl_80309730[];

static inline bActorResultWorkView *work_at(s32 targetIndex)
{
    return lbl_80309700[targetIndex]->unk24;
}

void bActorRecordTargetResult(bActorResultFeedbackView *source, s8 targetId)
{
    UnkTask *targetTask = bActorGetTaskByIdOrDefault(targetId);
    s32 targetIndex = targetId;
    s32 firstDefeatEffectKind;
    bActorResultFeedbackView *target = ((bActorResultWorkView *)targetTask->unk24)->actor;
    if (lbl_80309700[targetIndex] != 0 && target->actionTask != 0) {
        s32 healthBeforeResult = lbl_80309DE4[target->slotId]->currentHp;
        bDispatchPendingActorResult(targetIndex, 1);
        target->motionFlags |= 0x08000000;
        target->feedbackAmount = bActorGetResult(targetIndex);
        target->pendingEffectKinds[0] = work_at(targetIndex)->effectKind0;
        target->pendingEffectKinds[1] = work_at(targetIndex)->effectKind1;
        target->pendingEffectKinds[2] = work_at(targetIndex)->effectKind2;
        target->receivedEffectKind = source->actionEffectKind;
        switch (source->actionKind) {
        case 24: target->motionFlags |= 0x100; break;
        default: target->motionFlags &= ~0x100; break;
        }
        target->flags &= 0x0FFFFFFF;
        if (targetId != source->slotId) {
            switch (lbl_80309730[targetIndex].hitResult) {
            case 0:
                target->flags |= 0x80000000;
                break;
            case 5: {
                s32 hasDefeatResult = 0;
                if (healthBeforeResult > target->feedbackAmount) {
                    s8 effectIndex;
                    firstDefeatEffectKind = 5;
                    for (effectIndex = 0; effectIndex < 3; effectIndex++) {
                        s16 effectKind = target->pendingEffectKinds[effectIndex];
                        if (effectKind == firstDefeatEffectKind || effectKind == 6 || effectKind == 68) {
                            hasDefeatResult = 1;
                            break;
                        }
                    }
                } else {
                    if (healthBeforeResult == 0) hasDefeatResult = 0;
                    else hasDefeatResult = 1;
                }
                if (hasDefeatResult) target->flags |= 0x40000000;
                break;
            }
            }
            if (lbl_80309730[targetIndex].counterattackPending != 0) target->flags |= 0x20000000;
        }
    }
}
