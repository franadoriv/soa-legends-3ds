/* UNIT_STATUS: Matching */
#include "game/battle/b_combat_status.h"
#include "game/battle/b_actor_model_id.h"

extern UnkTask *lbl_80309700[];
extern bActorHitResultView lbl_80309730[];
extern bEscapeActorStatsView *lbl_80309DE4[];

void bUpdateLowHpFlag(s16 actorSlot)
{
    bActorIdentityView *actorIdentity = lbl_80309700[actorSlot]->unk24;
    s16 lowHpThreshold = lbl_80309DE4[actorSlot]->maximumHp;
    bEscapeActorStatsView *combatStats;

    if ((s16)bActorResolveBaseModelId(actorIdentity->actorId) == 0xC6) lowHpThreshold /= 2;
    else lowHpThreshold /= 4;
    combatStats = lbl_80309DE4[actorSlot];
    if (lowHpThreshold >= combatStats->currentHp) combatStats->statusFlags |= 0x8000;
    else combatStats->statusFlags &= ~0x8000;
}

void bAccumulateCounterattackChance(s16 actorSlot)
{
    s32 hitResult = lbl_80309730[actorSlot].hitResult;
    if (hitResult != 0 && hitResult != 4) {
        bEscapeActorStatsView *combatStats = lbl_80309DE4[actorSlot];
        combatStats->counterattackChance += combatStats->counterattackGain;
    }
}
