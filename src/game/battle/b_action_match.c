#include "game/battle/b_action_match.h"

static inline s32 matches(s16 conditionKind, s16 conditionSubtype, s16 actionKind, s16 actionSubtype)
{
    if (conditionKind == actionKind) {
        switch (conditionKind) {
        case 24:
        case 29:
        case 30:
            if (actionSubtype == conditionSubtype) {
                return 1;
            }
            break;
        default:
            return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: bActorMatchesActionCondition - Four real helper, type and flag-local variants retain the complete predicate; only volatile R6/R7/R8 allocation differs. */
s32 bActorMatchesActionCondition(bActionConditionView *condition, bActionMatchActorView *actor)
{
    s32 result = 0;
    if (actor->actionKind == 11 || actor->actionKind == 32) {
        if (condition->matchMode != 2) {
            return 0;
        }
        result = matches(condition->actionKind, condition->actionSubtype, actor->reactionSourceKind, actor->reactionSourceSubtype);
        if (actor->actionFlags & 0x1000) {
            result = matches(condition->actionKind, condition->actionSubtype, 32, actor->reactionSourceSubtype);
        }
    }
    if (!(actor->actionFlags & 0x800)) {
        if (matches(condition->actionKind, condition->actionSubtype, actor->actionKind, actor->actionSubtype)) {
            result = 1;
        }
    }
    if (actor->actionFlags & 0x4000) {
        result = matches(condition->actionKind, condition->actionSubtype, actor->overrideActionKind, actor->overrideActionSubtype);
    }
    return result;
}

s32 bActionMatches(s16 conditionKind, s16 conditionSubtype, s16 actionKind, s16 actionSubtype)
{
    return matches(conditionKind, conditionSubtype, actionKind, actionSubtype);
}
