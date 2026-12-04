/* UNIT_STATUS: Matching */
#include "game/battle/b_actor_fade.h"

extern UnkTask *bActorFindTaskById(u32);
extern s32 fn_800154BC(UnkTask *);

void bActorClearFadeFlagByIdList(u8 *actorIds, s32 modelFilterMode, s32 actorCount)
{
    /* [V] A negative count byte leaves the incoming 32-bit pointer word
     * in the register subsequently narrowed to the signed loop limit. */
    s8 loopCount;
    s8 modelFilter;
    s8 actorIndex;
    UnkTask *actorTask;
    u8 *actorIdList = actorIds;

    if ((s8)actorCount >= 0) actorIds = (u8 *)actorCount;
    modelFilter = modelFilterMode;
    loopCount = (s8)(u32)actorIds;
    for (actorIndex = 0; actorIndex < loopCount; actorIndex++) {
        actorTask = bActorFindTaskById(actorIdList[actorIndex]);
        if (modelFilter == 1 && fn_800154BC(actorTask)) actorTask = 0;
        if (actorTask != 0) {
            bActorAnimationWork *actorWork = actorTask->unk24;
            actorWork->actor->motionFlags &= 0x7FFFFFFF;
        }
    }
}
