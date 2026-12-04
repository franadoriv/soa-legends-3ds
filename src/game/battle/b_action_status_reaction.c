/* UNIT_STATUS: Matching */
#include "game/battle/b_action_status_reaction.h"
#include "game/battle/b_actor_command.h"

extern s32 bActionEffectUsesStatusReaction(s16);
extern UnkTask *lbl_80347394;

s32 bActorAllowsActionStatusReaction(UnkTask *task)
{
    bActionStatusReactionWorkView *work = task->unk24;
    bActionStatusReactionActorView *actor = work->actor;
    if (actor->actionTask != 0) return bActionEffectUsesStatusReaction(actor->actionEffectKind);
    else {
        bBattleTaskWorkView *root = lbl_80347394->unk24;
        return (root->unk3C >> 10) & 1;
    }
}
