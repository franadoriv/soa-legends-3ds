/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_action_effect.h"
#include "game/battle/b_actor_result.h"
#include "game/battle/b_actor.h"

extern s32 battleGetAbilityEffect(s32), battleGetEnemySkillEffect(s32), battleGetActorActionEffect(s32);

s32 bActorUpdateActionEffectAndTestStatusReaction(UnkTask *task)
{
    s16 actionKind, actionSubtype;
    bActorResultFeedbackView *actor;
    bActorGetOriginalActionKey(task, &actionKind, &actionSubtype);
    actor = ((bActorResultWorkView *)task->unk24)->actor;
    if (actor->actionTask != 0) {
        switch (actionKind) {
        case 24: actor->actionEffectKind = battleGetAbilityEffect(actionSubtype); break;
        case 29: actor->actionEffectKind = battleGetEnemySkillEffect(actionSubtype); break;
        default: actor->actionEffectKind = battleGetActorActionEffect(actor->slotId); break;
        }
    } else actor->actionEffectKind = 0;
    switch ((s8)actor->actionEffectKind) {
    case 0: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
    case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17:
    case 24: case 25: case 26: case 65: case 68: case 69:
    case 70: case 71: case 72: case 73: return 1;
    default: return 0;
    }
}
