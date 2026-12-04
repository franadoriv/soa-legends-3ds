#include "game/battle/b_enemy_replacement_summon.h"

extern UnkTask *lbl_80309700[12];
extern bSummonCleanupActionView lbl_80309174[12];
extern bSummonCleanupSkillView lbl_802AD440[];
extern s16 lbl_80309DCC[12];
extern bSummonCleanupActorView *lbl_80309DE4[12];
extern s16 lbl_80347374;

extern void bApplyEnemySummonEffect(s32, s32, s32, s32);
extern s32 battleIsSlotActive(s8);
extern void bClearActorGridFootprint(s32);
extern void bQueueStatusEffectWithDamage(s32, s32, s32, s32);
extern void bQueueActionDamage(s32, s32, s32, s32);



/* NON_MATCHING: bApplyEnemyReplacementSummonEffect - pass 1: Reused second form retains signed-byte loop extensions and pointer/register scheduling differences; full cleanup, forwarding ABI and map-restoration calls reviewed. */
void bApplyEnemyReplacementSummonEffect(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    UnkTask **enemyTaskEntry;
    s16 *enemyTemplateEntry;
    bSummonCleanupActorView **enemyActorEntry;
    s8 enemySlot;
    s16 summonedTemplateId;

    bApplyEnemySummonEffect(sourceSlot, targetSlot, effectMode, effectKind);
    if (((bSummonCleanupWorkView *)lbl_80309700[(s16)targetSlot]->unk24)->effectKind != -1) {
        enemyTaskEntry = &lbl_80309700[4];
        enemyTemplateEntry = &lbl_80309DCC[4];
        enemyActorEntry = &lbl_80309DE4[4];
        enemySlot = 4;
        summonedTemplateId = lbl_802AD440[(s16)(lbl_80309174[(s16)sourceSlot].actionId + 0x24)].effectValue;
        do {
            if (battleIsSlotActive((s8)enemySlot) != 0 &&
                summonedTemplateId != ((bSummonCleanupWorkView *)(*enemyTaskEntry)->unk24)->enemyTemplateId) {
                *enemyTemplateEntry = -3;
                (*enemyActorEntry)->statusFlags |= 0x2000;
                if ((s16)sourceSlot != enemySlot) {
                    bClearActorGridFootprint(enemySlot);
                    (*enemyTaskEntry)->unk18 |= 0x40;
                    *enemyTaskEntry = 0;
                    lbl_80347374 &= ~(1 << enemySlot);
                    (*enemyActorEntry)->statusFlags |= 0x100;
                }
            }
            enemySlot++;
            enemyTemplateEntry++;
            enemyActorEntry++;
            enemyTaskEntry++;
        } while (enemySlot <= 11);
    }
}
