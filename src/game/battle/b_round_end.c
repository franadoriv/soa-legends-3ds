#include "game/battle/b_round_end.h"
#include "game/battle/b_combat_status.h"
#include "game/battle/b_actor_command.h"
#include "game/battle/b_presentation_wait.h"
#include "game/battle/battle_action_helpers.h"
#include "game/battle/b_actor_behavior.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#endif

extern s32 rand(void);
/* [I] Their owning headers declare incompatible views of the shared banks. */
extern void bRestorePartySpiritForRound(void);
extern void bSetActorIdleState(s32, s32);
extern s32 bPollActorActionReady(s32, u32);
extern void bChangeActorActionState(s16, s32);
extern void bClearActorGridFootprint(s32);

u32 bRoundEndDefeatCountdown;
bRoundEndPendingDefeatState bRoundEndPendingDefeats;

static s32 classify_groups(void)
{
    s32 activeSides = 0;
    s32 actorSlot;
    for (actorSlot = 0; actorSlot <= 3; actorSlot++) {
        if (battleIsSlotActive((s8)actorSlot)) {
            activeSides = 1;
            break;
        }
    }
    for (actorSlot = 4; actorSlot <= 11; actorSlot++) {
        if (battleIsSlotActive((s8)actorSlot)) {
            activeSides += 2;
            break;
        }
    }
    return activeSides;
}

static s32 cap_hp(s32 maximum, s32 value)
{
    if (value > maximum) {
        value = maximum;
    }
    return value;
}

static s32 has_pending(s32 actorSlot)
{
    return (bRoundEndPendingDefeats.actorMask & (1u << actorSlot)) != 0;
}

static inline void reset_rows(s32 row, bTurnCompletionCommandView *plan,
                       u8 unkD_value, bTurnCompletionActorStateView *meta, u8 unkE_value)
{
    do {
        plan->commandKind = -1;
        plan->targetSlot = row;
        plan->actionId = -1;
        meta->targetSlot = row;
        row++;
        plan->unkD = unkD_value;
        plan->unkE = unkE_value;
        meta->hitResult = -1;
        plan++;
        meta++;
    } while (row < 12);
}

/* NON_MATCHING: bUpdateRoundEnd - Two source forms retain different row-reset/HP registers and a simplified pending-bit predicate; all eight states and repeated accesses were reviewed. */
void bUpdateRoundEnd(void)
{
    s32 actorSlot;
    s32 effectIndex;
    bRoundEndActorStatsView *actorStats;
    bResultCharacterRecordView *partyRecords;
    if (lbl_80347378 != 0) {
        return;
    }
    if (bIsPresentationWorkIdle() != 1) {
        return;
    }
    switch (lbl_80347338) {
    case 0:
        lbl_80347344 = 1;
        bRoundEndPendingDefeats.actorMask = 0;
        partyRecords = (bResultCharacterRecordView *)&gameState;
        for (actorSlot = 0; actorSlot <= 11; actorSlot++) {
            actorStats = (bRoundEndActorStatsView *)lbl_80309DE4[actorSlot];
            if (battleIsSlotActive((s8)actorSlot)) {
                s32 healedHp;
                s16 statusDamage;
                u32 statusFlags;
                bRoundEndActorWorkView *actorWork;
                ((bRoundEndActorWorkView *)lbl_80309700[actorSlot]->unk24)->unk38 = 0;
                ((bRoundEndActorWorkView *)lbl_80309700[actorSlot]->unk24)->damageAmount = 0;
                if ((actorStats->statusFlags & 0x40000) && actorStats->hpRegeneration >= 1) {
                    actorStats->currentHp = cap_hp(actorStats->maximumHp,
                        (s32)((u32)actorStats->hpRegeneration + (u32)actorStats->currentHp));
                }
                healedHp = (s32)((u32)actorStats->equipmentHpRegeneration + (u32)actorStats->currentHp);
                if (healedHp > actorStats->maximumHp) {
                    healedHp = actorStats->maximumHp;
                }
                actorStats->currentHp = healedHp;
                statusFlags = actorStats->statusFlags;
                if ((statusFlags & 0x80) && !(statusFlags & 0x6100)) {
                    if (actorSlot <= 3) {
                        statusDamage = 2 * partyRecords[actorSlot].primaryStat2;
                    } else {
                        statusDamage = 2 * actorStats->definition->primaryStat2;
                    }
#ifdef PORT_GUEST
                    if (actorSlot <= 3 && port_cheat(PORT_CHEAT_HEALTH)) statusDamage = 0;
#endif
                    actorWork = (bRoundEndActorWorkView *)lbl_80309700[actorSlot]->unk24;
                    actorWork->damageAmount = statusDamage;
                    if ((s32)((u32)actorStats->currentHp - (u32)actorWork->damageAmount) <= 0) {
                        bRoundEndPendingDefeats.actorMask |= 1u << actorSlot;
                    } else {
                        bApplyActorCommand((s16)actorSlot, 0, 0);
                    }
                }
                if ((actorStats->statusFlags & 0x800) && rand() % 100 < 25) {
                    actorStats->statusFlags &= ~0xC00;
                }
                if (actorStats->statusFlags & 0x4000) {
                    actorStats->statusRoundsRemaining--;
                    if (actorStats->statusRoundsRemaining <= 0) {
                        actorStats->statusFlags &= ~0x4000;
                    }
                }
                actorStats->statusFlags &= ~1;
                statusFlags = actorStats->statusFlags;
                if ((statusFlags & 2) || (statusFlags & 0x800000)) {
                    actorStats->statusFlags &= ~2;
                    actorStats->statusFlags &= ~0x800000;
                    if (actorStats->counterattackGain != 0 || actorStats->counterattackGainModifier != 0) {
                        actorStats->counterattackGain -= actorStats->counterattackGainModifier;
                        actorStats->counterattackGainModifier = 0;
                        actorStats->counterattackChance = 1;
                    }
                }
                actorStats->statusFlags &= ~0x02000000;
                actorStats->statusFlags &= ~4;
                actorStats->statusFlags &= ~8;
                actorStats->statusFlags &= ~0x10;
                actorStats->statusFlags &= ~0x40;
                for (effectIndex = 0; effectIndex < 16; effectIndex++) {
                    actorStats->effectMultipliers[effectIndex] = actorStats->baseEffectMultipliers[effectIndex];
                }
                bUpdateLowHpFlag((s16)actorSlot);
            }
            if (actorStats != 0) {
                actorStats->statusFlags &= ~8;
            }
        }
        if (battlePartySuppressesSpirit()) {
            ((bRoundEndSpiritView *)lbl_80347390)->currentSpirit = 0;
            ((bRoundEndSpiritView *)lbl_80347390)->availableSpirit = 0;
        } else {
            bRestorePartySpiritForRound();
        }
#ifdef PORT_GUEST
        for (actorSlot = 0; actorSlot <= 3 && port_cheat(PORT_CHEAT_MAGIC); actorSlot++) {
            actorStats = (bRoundEndActorStatsView *)lbl_80309DE4[actorSlot];
            if (actorStats != 0) actorStats->currentMp = actorStats->maximumMp;
        }
#endif
        lbl_80347338 = 50;
        break;
    case 50:
        for (actorSlot = 0; actorSlot <= 11; actorSlot++) {
            if (battleIsSlotActive((s8)actorSlot)) {
                bSetActorIdleState((s16)actorSlot, 0);
            }
        }
        lbl_80347338 = 51;
        break;
    case 51:
        for (actorSlot = 0; actorSlot <= 11; actorSlot++) {
            if (battleIsSlotActive((s8)actorSlot) && !bPollActorActionReady((s16)actorSlot, 0)) {
                break;
            }
        }
        if (bRoundEndPendingDefeats.actorMask != 0) {
            lbl_80347338 = 10;
        } else {
            lbl_80347338 = 1;
        }
        break;
    case 1:
        if (lbl_80347376 != 0) {
            break;
        }
        switch (classify_groups()) {
        case 0:
        case 2:
            if (lbl_8034736C != 0) {
                lbl_8034736C->unk19[0] = 0xFF;
            }
            lbl_8034733C = 8;
            lbl_80347338 = 0;
            break;
        case 1:
            if (lbl_8034736C != 0) {
                lbl_8034736C->unk19[0] = 0xFF;
            }
            lbl_8034733C = 7;
            lbl_80347338 = 0;
            break;
        default:
            lbl_80347340++;
            lbl_80347328 = -1;
            reset_rows(0, lbl_80309174, 0, lbl_80309730, 0);
            lbl_8034733C = 2;
            lbl_80347338 = 0;
            for (actorSlot = 0; actorSlot <= 3; actorSlot++) {
                if (battleIsSlotActive((s8)actorSlot) && !(((bRoundEndActorStatsView *)lbl_80309DE4[actorSlot])->statusFlags & 0x6D00)) {
                    lbl_80347330 = actorSlot;
                    lbl_8034732C = actorSlot;
                    lbl_8034733C = 1;
                    lbl_80347338 = 0;
                    break;
                }
            }
            break;
        }
        break;
    case 10:
        if (lbl_80347378 != 0) {
            break;
        }
        for (actorSlot = 0; actorSlot <= 11; actorSlot++) {
            if (bRoundEndPendingDefeats.actorMask & (1u << actorSlot)) {
                bApplyActorCommand((s16)actorSlot, 0, 0);
                bChangeActorActionState((s16)actorSlot, 0xE);
            }
        }
        lbl_80347338 = 11;
        break;
    case 11:
        if (lbl_80347378 != 0) {
            break;
        }
        for (actorSlot = 0; actorSlot <= 11; actorSlot++) {
            u32 actorMask = 1u << actorSlot;
            if ((s8)has_pending(actorSlot)) {
                if (!bPollActorActionReady(actorSlot, 0xE)) {
                    break;
                }
                bRoundEndPendingDefeats.actorMask &= ~actorMask;
                if (actorSlot >= 4) {
                    bClearActorGridFootprint(actorSlot);
                    lbl_80309700[actorSlot]->unk18 |= 0x40;
                    lbl_80309700[actorSlot] = 0;
                } else {
                    lbl_80309700[actorSlot]->unk0 = bActorRestoreActiveSlot;
                    lbl_80309700[actorSlot]->unk19[0] = 0;
                }
                lbl_80309DCC[actorSlot] = -2;
                lbl_80347374 &= ~actorMask;
            }
        }
        lbl_80347338 = 1;
        break;
    case 100:
        for (actorSlot = 4; actorSlot <= 11; actorSlot++) {
            if (battleIsSlotActive((s8)actorSlot)) {
                bSetActorIdleState((s16)actorSlot, 0);
            }
        }
        bRoundEndDefeatCountdown = 100;
        lbl_80347338 = 101;
        break;
    case 101:
        {
            s32 countdownBeforeUpdate = (s32)bRoundEndDefeatCountdown;
            bRoundEndDefeatCountdown = (u32)countdownBeforeUpdate - 1;
            if (countdownBeforeUpdate > 0) {
                break;
            }
            lbl_8034733C = 8;
            lbl_80347338 = 0;
        }
        break;
    }
}
