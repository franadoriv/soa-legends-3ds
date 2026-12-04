/* UNIT_STATUS: Matching */
#include "game/battle/b_action_feedback_classify.h"
#include "game/battle/b_status_panel.h"

s32 bActionEffectUsesDamageFeedback(s8 effectKind)
{
    switch (effectKind) {
    case 0: case 4: case 6: case 8: case 17: case 44: case 62:
    case 65: case 66: case 68: case 69: case 70: case 71: case 72: case 73:
        return 1;
    default: return 0;
    }
}

s32 bActionEffectIsHpRecovery(s8 effectKind)
{
    switch (effectKind) {
    case 31: case 32: return 1;
    default: return 0;
    }
}

s32 bActionEffectUsesStatusReaction(s16 effectKind)
{
    switch (effectKind) {
    case 3: case 4: case 5: case 6: case 7: case 8: case 9:
    case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17:
    case 24: case 25: case 26: case 62:
    case 68: case 69: case 70: case 71: case 72: case 73: return 1;
    default: return 0;
    }
}

void bActorRequestStatusPanelFade(s16 actorId, s8 fadeRequest, s16 fadeFrames, s16 delayFrames)
{
    s32 animationState = bStatusPanelGetAnimationState(actorId);
    switch (fadeRequest) {
    case 2:
        if ((s16)animationState != 0) return;
        break;
    }
    bStatusPanelRequestFade(actorId, fadeRequest, fadeFrames, delayFrames);
}
