#include "game/battle/b_enemy_summon_effect.h"
#include "game/memory.h"
#include "game/battle/b_actor_random_placement.h"

extern bActionSelectionView lbl_80309174[12];
extern bActionSkillView lbl_802AD440[];
extern bActionActorView *lbl_80309DE4[12];
extern UnkTask *lbl_80309700[12];
extern s16 lbl_80309DCC[12];

/* NON_MATCHING: bApplyEnemySummonEffect - Two typed loop/selection forms retain different roster registers and fallback-switch scheduling. */
void bApplyEnemySummonEffect(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind)
{
    bActionSelectionView *sourceAction = &lbl_80309174[sourceSlot];
    s16 *selectedActionId = &sourceAction->actionId;
    s16 skillIndex = *selectedActionId + 36;
    s16 enemyTemplateId = lbl_802AD440[skillIndex].effectValue;
    bActionActorView **enemyActors = &lbl_80309DE4[4];
    UnkTask **enemyTasks = &lbl_80309700[4];
    s16 templateValueSum = 0;
    s32 enemySlot;
    s32 fallbackActionId;

    for (enemySlot = 4; enemySlot < 12; enemySlot++, enemyActors++, enemyTasks++) {
        if (templateValueSum > 3000 && effectKind != 64) break;
        if (*enemyActors == 0) {
            bActionEnemyTemplateView *enemyTemplate = battleGetEnemyTemplate((u8)enemyTemplateId);
            bActionActorView *enemyActor;
#ifdef PORT_GUEST
            if (enemyTemplate == 0) break; /* a battle forced by the tests has loaded only its own enemy */
#endif

            lbl_80309DCC[enemySlot] = enemyTemplateId;
            enemyActor = fn_801E1C7C(0x114);
            lbl_80309DE4[enemySlot] = enemyActor;
            battleInitEnemyActor(enemyActor, enemyTemplate);
            if (lbl_80309700[enemySlot] == 0) {
                bPlaceActorRandomlyOnGrid(enemySlot);
                bCreateActorTaskAtGridPosition((s16)enemySlot);
            }
            lbl_80309174[sourceSlot].targetSlot = enemySlot;
            ((bActionWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = effectKind;
            return;
        }
        if (*enemyTasks != 0) {
            templateValueSum += ((bActionEnemyTemplateView *)(*enemyActors)->definition)->effectMultipliers[15];
        }
    }
    switch (skillIndex) {
    case 103: fallbackActionId = 114; break;
    case 98: fallbackActionId = 107; break;
    case 236: case 237: fallbackActionId = 108; break;
    case 124: case 125: fallbackActionId = 115; break;
    case 64: fallbackActionId = 110; break;
    case 65: fallbackActionId = 98; break;
    case 123: fallbackActionId = 107; break;
    case 110: case 133: fallbackActionId = 112; break;
    case 104: fallbackActionId = 106; break;
    case 85: case 86: fallbackActionId = 113; break;
    case 118: fallbackActionId = 98; break;
    case 114: fallbackActionId = 111; break;
    case 105: case 109: fallbackActionId = 109; break;
    default: fallbackActionId = skillIndex; break;
    }
    *selectedActionId = fallbackActionId;
    lbl_80309174[sourceSlot].targetSlot = (s8)sourceSlot;
    ((bActionWorkView *)lbl_80309700[targetSlot]->unk24)->effectKind = -1;
}
