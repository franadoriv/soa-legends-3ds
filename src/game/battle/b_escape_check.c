#include "game/battle/b_escape_check.h"
#include "game/system/game_state.h"

extern s32 rand(void);
extern s32 playerCalcRank(void);
extern s32 lbl_80347344;
extern bEscapeEncounterStateView *lbl_80347390;
extern const bEscapeRankBonusView lbl_802C8E54[24];
extern bEscapeActorStatsView *lbl_80309DE4[];

s32 bRollEscapeSuccess(s32 actorSlot)
{
    s32 escapeRoll = rand() % 101;
    s32 escapeChance;

    if (actorSlot < 4) {
        if (lbl_80347344 == 2) return 1;
        escapeChance = lbl_80347390->partyEscapeChanceOverride;
        if (escapeChance == -1) {
            s8 characterId = gameState.party[actorSlot];
            s32 baseEscapeChance = 80 - lbl_80347390->escapeDifficulty;
            escapeChance = 4 * gameState.characters[characterId].level + baseEscapeChance;
            if (gameState.party[actorSlot] == 0)
                escapeChance += lbl_802C8E54[(s8)playerCalcRank()].escapeChanceBonus;
        }
    } else {
        escapeChance = lbl_80347390->enemyEscapeChanceOverride;
        if (escapeChance == -1) {
            s32 partyToEnemyStatPercent = lbl_80309DE4[0]->unk88 * 100;
            partyToEnemyStatPercent /= lbl_80309DE4[actorSlot]->unk88;
            escapeChance = 200 - partyToEnemyStatPercent;
        }
    }
    return escapeRoll <= escapeChance;
}
