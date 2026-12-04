#include "game/battle/b_action_effect_dispatch.h"
#include "game/battle/b_regeneration_stat_boost.h"
#include "game/battle/b_ability_mp_recovery.h"
#include "game/battle/b_simple_action_effects.h"
#include "game/battle/b_damage_status_effects.h"
#include "game/battle/b_enemy_replacement_summon.h"
#include "game/battle/b_hp_mp_recovery.h"
#include "game/battle/b_full_mp_recovery.h"
#include "game/battle/b_mp_recovery.h"
#include "game/battle/b_enemy_summon_effect.h"
#include "game/battle/b_crew_action_effects.h"
#include "game/battle/b_full_hp_revival.h"
#include "game/battle/b_hp_drain.h"
#include "game/battle/b_spirit_effects.h"
#include "game/battle/b_hp_regeneration.h"
#include "game/battle/b_ailment_cure.h"
#include "game/battle/b_status_revival.h"
#include "game/battle/b_stat_modifier_effects.h"
#include "game/battle/b_triple_status_effect.h"
#include "game/battle/b_status_effect_queue.h"
#include "game/battle/b_status_effect_results.h"
#include "game/battle/b_defeat_status_effects.h"
#include "game/battle/b_status_action_results.h"
#include "game/battle/b_hp_recovery.h"
#include "game/battle/b_action_damage.h"
#include "game/battle/battle_action_helpers.h"

extern UnkTask *lbl_80309700[12];
extern bEffectDispatchActorView *lbl_80309DE4[12];
extern bEffectDispatchSelectionView lbl_80309174[12];
extern bEffectDispatchResultStateView lbl_80309730[12];
extern bEffectDispatchAbilityView lbl_802C4BF0[];
extern bEffectDispatchSkillView lbl_802AD440[];
extern bEffectDispatchEncounterView *lbl_80347390;

bActionEffectHandler bActionEffectHandlers[79] = {
    (bActionEffectHandler)bQueueActionDamage,
    (bActionEffectHandler)bApplyGuardEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bQueueRestrictedStatusEffect,
    (bActionEffectHandler)bQueueStatusEffectWithDamage,
    (bActionEffectHandler)bQueueInstantDefeatAttempt,
    (bActionEffectHandler)bQueueInstantDefeatOrDamage,
    (bActionEffectHandler)bQueueStatusReset,
    (bActionEffectHandler)bQueueStatusResetAndDamage,
    (bActionEffectHandler)bQueueStatusEffect9,
    (bActionEffectHandler)bQueueStatusEffect10,
    (bActionEffectHandler)bQueueStatusEffect11,
    (bActionEffectHandler)bQueueStatusEffects12And13,
    (bActionEffectHandler)bQueueStatusEffects12And13,
    (bActionEffectHandler)bQueueStatusEffect14,
    (bActionEffectHandler)bQueueTripleStatusEffects,
    (bActionEffectHandler)bQueueDispel,
    (bActionEffectHandler)bQueueDispelAndDamage,
    (bActionEffectHandler)bQueueStatModifierEffect,
    (bActionEffectHandler)bQueueStatModifierEffect,
    (bActionEffectHandler)bQueueStatModifierEffect,
    (bActionEffectHandler)bQueueStatModifierEffect,
    (bActionEffectHandler)bQueueStatModifierEffect,
    (bActionEffectHandler)bQueueStatModifierEffect,
    (bActionEffectHandler)bQueueStatModifierEffect,
    (bActionEffectHandler)bQueueStatModifierEffect,
    (bActionEffectHandler)bQueueStatModifierEffect,
    (bActionEffectHandler)bQueueHalfHpRevivalWithStatusClear,
    (bActionEffectHandler)bQueueFullHpRevivalWithStatusClear,
    (bActionEffectHandler)bQueueAilmentCure,
    (bActionEffectHandler)bQueueAilmentCure,
    (bActionEffectHandler)bQueueHpRecovery,
    (bActionEffectHandler)bQueueFullHpRecovery,
    (bActionEffectHandler)bQueueHpRegeneration,
    (bActionEffectHandler)bQueueSpiritRecovery,
    (bActionEffectHandler)bQueueFullSpiritRecovery,
    (bActionEffectHandler)bQueueRestrictedActionEffect,
    (bActionEffectHandler)bQueueRestrictedActionEffect,
    (bActionEffectHandler)bQueueRestrictedActionEffect,
    (bActionEffectHandler)bQueueActionEffectAndMarkHit,
    (bActionEffectHandler)bQueueRestrictedActionEffect,
    (bActionEffectHandler)bQueueGuardAndSpiritRecovery,
    (bActionEffectHandler)bQueueStatusImmunity,
    (bActionEffectHandler)bApplyEnemySummonEffect,
    (bActionEffectHandler)bQueueHpDrain,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bQueueRestrictedActionEffect,
    (bActionEffectHandler)bQueueFullHpRevival,
    (bActionEffectHandler)bQueueMpRecovery,
    (bActionEffectHandler)bQueueFullMpRecovery,
    (bActionEffectHandler)bQueueHpAndMpRecovery,
    (bActionEffectHandler)bQueueFullHpAndMpRecovery,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bQueueDamageAndSelfDefeat,
    (bActionEffectHandler)bQueueStatusDamageAndSelfDefeat,
    (bActionEffectHandler)bQueueInterruptibleHpRegeneration,
    (bActionEffectHandler)bApplyEnemyReplacementSummonEffect,
    (bActionEffectHandler)bQueueDefaultActionDamage,
    (bActionEffectHandler)bQueueCrewActionEffect,
    (bActionEffectHandler)bQueueRestrictedActionEffect,
    (bActionEffectHandler)bQueueDamageWithInstantDefeatAttempt,
    (bActionEffectHandler)bQueueDamageWithEffect69,
    (bActionEffectHandler)bQueueDamageWithEffect70,
    (bActionEffectHandler)bQueueDamageWithEffect71,
    (bActionEffectHandler)bQueueDamageWithEffect72,
    (bActionEffectHandler)bQueueDamageWithEffect73,
    (bActionEffectHandler)bQueueUnconditionalActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bNoOpActionEffect,
    (bActionEffectHandler)bQueueRestrictedAbilityMpRecovery,
    (bActionEffectHandler)bQueueRegenerationAndStatBoosts
};

/* NON_MATCHING: bDispatchActionEffect - Two forms and one match-only permuter run retain saved-register and address-scheduling differences. */
s32 bDispatchActionEffect(s32 sourceSlot, s32 targetSlot, s32 effectMode, s32 effectKind)
{
    s32 targetIndex = (s16)targetSlot;
    ((bEffectDispatchWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind0 = -1;
    ((bEffectDispatchWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind1 = -1;
    ((bEffectDispatchWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind2 = -1;
    ((bEffectDispatchWorkView *)lbl_80309700[targetIndex]->unk24)->effectKind3 = -1;
    ((bEffectDispatchWorkView *)lbl_80309700[targetIndex]->unk24)->resultAmount = -1;
    if ((s8)effectKind != 27 && (s8)effectKind != 28 && (s8)effectKind != 47 && (s8)effectKind != 39) {
        if (battleIsSlotActive((s8)targetSlot) == 0) return 0;
    }
    if (lbl_80309DE4[targetIndex]->statusFlags & 0x10) {
        lbl_80309730[targetIndex].hitResult = 4;
        return 0;
    }
    if ((u32)effectMode - 1U <= 1U || effectMode == 3) {
        s32 sourceIndex = (s16)sourceSlot;
        s32 actionId;
        lbl_80309730[sourceIndex].hitResult = 1;
        actionId = lbl_80309174[sourceIndex].actionId;
        if (sourceIndex < 4) {
            if (lbl_802C4BF0[actionId].effectMode == 0) {
                if (bCheckActionEffectAllowed(sourceSlot, targetSlot) == 0) return 0;
            }
        } else {
            if ((s32)lbl_802AD440[actionId].unk15 == 1) {
                if (bCheckActionEffectAllowed(sourceSlot, targetSlot) == 0) return 0;
            }
        }
    }
    if (effectMode == 5) {
        s32 actionId = lbl_80309174[(s16)sourceSlot].actionId;
        actionId += 36;
        if ((s32)lbl_802AD440[actionId].unk15 == 1) {
            if (bCheckActionEffectAllowed(sourceSlot, targetSlot) == 0) return 0;
        }
    }
    if ((s8)effectKind < 0) return 0;
    if ((s8)effectKind >= 0 && (s8)effectKind <= 78) {
        bActionEffectHandlers[(s8)effectKind](sourceSlot, targetSlot, effectMode, effectKind);
        return 1;
    }
    return 0;
}

/* NON_MATCHING: bCheckActionEffectAllowed - Two declaration forms retain scratch-register and address-scheduling differences in the typed sourceActor/configuration accesses. */
s32 bCheckActionEffectAllowed(s32 sourceSlot, s32 targetSlot)
{
    s32 targetIndex = (s16)targetSlot;
    s32 sourceIndex = (s16)sourceSlot;
    lbl_80309730[targetIndex].hitResult = 1;
    {
        bEffectDispatchActorView *sourceActor = lbl_80309DE4[sourceIndex];
        bEffectDispatchActorView *targetActor = lbl_80309DE4[targetIndex];
        s32 targetStatusFlags;
        if (sourceActor->statusFlags & 0x200) {
            lbl_80309730[targetIndex].hitResult = 0;
            lbl_80309730[sourceIndex].hitResult = 0;
            return 0;
        }
        if (sourceIndex <= 3) {
            if (lbl_802C4BF0[lbl_80309174[sourceIndex].actionId].spiritCost > lbl_80347390->currentSpirit) {
                lbl_80309730[targetIndex].hitResult = 6;
                lbl_80309730[sourceIndex].hitResult = 6;
                return 0;
            }
        }
        targetStatusFlags = targetActor->statusFlags;
        if (targetStatusFlags & 8) {
            lbl_80309730[targetIndex].hitResult = 4;
            return 0;
        }
        if ((s16)sourceSlot <= 3) {
            if ((s16)targetSlot <= 3) return 1;
        } else {
            if ((s16)targetSlot >= 4) return 1;
        }
        if (targetStatusFlags & 0x10) {
            lbl_80309730[targetIndex].hitResult = 2;
            return 0;
        }
        if (targetStatusFlags & 8) lbl_80309730[targetIndex].hitResult = 3;
        return 1;
    }
}
