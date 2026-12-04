#include "game/battle/b_action_target_dispatch.h"

extern s32 battleGetAbilityEffect(u32);
extern s32 battleIsSlotActive(s8);
extern void bResolveCurrentActionOnActor(s16);
extern u32 shipCrewCountActiveByType(void);
extern s32 battleGetEnemySkillEffect(u32);
extern s32 battleGetItemEffect(u32);

#define WORK(slot) ((bTargetDispatchWorkView *)lbl_80309700[(slot)]->unk24)
#define RESET_WORK(slot) \
    WORK(slot)->resultAmount = 0; \
    WORK(slot)->secondaryResultAmount = 0; \
    WORK(slot)->effectKind0 = -1; \
    WORK(slot)->effectKind1 = -1; \
    WORK(slot)->effectKind2 = -1; \
    WORK(slot)->effectKind3 = -1

/* [V] All eleven calls to bResolveNonMagicActionOnTarget are in bTryDispatchNonMagicActionTargets. Its r31 is
 * initialized to zero, set only to one, and preserved across calls. At the
 * table/default entries that do not define r31, both possible values miss
 * every category test in bResolveNonMagicActionOnTarget. The C records those two test results
 * directly, without manufacturing a category value. See ignored build/proof. */

#define APPLY_INITIAL_RANGE(first, last) \
    for (slotIndex = (first); slotIndex <= (last); slotIndex++) { \
        if (battleIsSlotActive((s8)slotIndex) != 0) { \
            s32 resolutionState = WORK(slotIndex)->resolutionState; \
            if (resolutionState != 3 && resolutionState != 1) return dispatched; \
        } \
    } \
    for (slotIndex = (first); slotIndex <= (last); slotIndex++) bResolveNonMagicActionOnTarget(sourceSlot, slotIndex)

/* NON_MATCHING: bTryDispatchNonMagicActionTargets - pass 1: context-proof retry only; complete typed range loops retain all early returns and the 0x53 special case, with different branch/register layout. */
s32 bTryDispatchNonMagicActionTargets(s32 sourceSlot, s32 targetSlot, s32 targetMode, s32 actionKind)
{
    s32 slotIndex;
    s32 dispatched = 0;
    u32 crewCounts;
    switch (targetMode) {
    case 1:
    case 3:
        if (WORK(targetSlot)->resolutionState == 3 || WORK(targetSlot)->resolutionState == 1) {
            dispatched = 1;
            if (lbl_80309174[sourceSlot].actionId == 0x53) {
                bResolveNonMagicActionOnTarget(sourceSlot, targetSlot);
                WORK(targetSlot)->resolutionState = 5;
                lbl_80309730[targetSlot].ready = 1;
            } else {
                bResolveNonMagicActionOnTarget(sourceSlot, targetSlot);
            }
        }
        break;
    case 0:
        dispatched = 1;
        bResolveNonMagicActionOnTarget(sourceSlot, targetSlot);
        break;
    case 5:
        bResolveNonMagicActionOnTarget(sourceSlot, targetSlot);
        dispatched = 1;
        break;
    case 2:
        APPLY_INITIAL_RANGE(0, 3);
        dispatched = 1;
        break;
    case 4:
        APPLY_INITIAL_RANGE(4, 11);
        dispatched = 1;
        break;
    case 6:
        if (actionKind == 8) {
            crewCounts = shipCrewCountActiveByType();
            if (crewCounts & 0xFF00) { APPLY_INITIAL_RANGE(0, 3); }
            if (crewCounts & 0xFF) { APPLY_INITIAL_RANGE(4, 11); }
        } else {
            APPLY_INITIAL_RANGE(0, 11);
        }
        dispatched = 1;
        break;
    default:
        if (targetMode >= 0x20 && targetMode < 0x60) {
            APPLY_INITIAL_RANGE(4, 11);
        } else if (targetMode >= 0x60) {
            APPLY_INITIAL_RANGE(0, 3);
        }
        dispatched = 1;
        break;
    }
    return dispatched;
}

#undef APPLY_INITIAL_RANGE

/* NON_MATCHING: bResolveNonMagicActionOnTarget - Category switches retain the inherited-register context proof; dispatch and register allocation remain different. */
void bResolveNonMagicActionOnTarget(s32 sourceSlot, s32 targetSlot)
{
    s32 effectKind;
    s32 hasEffectKind = 0;
    switch (lbl_80309174[sourceSlot].actionKind) {
    case 3:
    case 8:
        effectKind = 0;
        goto classify;
    case 5:
        effectKind = battleGetItemEffect(lbl_80309174[sourceSlot].actionId);
        goto classify;
    case 12:
        /* [V] The table enters at 8007F078, making both calls. */
        effectKind = battleGetEnemySkillEffect(battleGetEnemySkillEffect(sourceSlot));
        goto classify;
    case 2:
        effectKind = battleGetAbilityEffect((u32)lbl_80309174[sourceSlot].actionId);
classify:
        hasEffectKind = 1;
        break;
    }
    if (battleIsSlotActive((s8)targetSlot) != 0) {
        if ((lbl_80309DE4[targetSlot]->statusFlags & 0x40) && hasEffectKind) {
            switch (effectKind) {
            case 3:
            case 4:
            case 5:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 0x1A:
            case 0x3E:
            case 0x44:
            case 0x45:
            case 0x46:
            case 0x47:
            case 0x48:
            case 0x49:
                WORK(targetSlot)->resolutionState = 5;
                return;
            }
        }
        WORK(targetSlot)->flags |= 0x20;
        WORK(targetSlot)->resolutionState = 4;
        bResolveCurrentActionOnActor((s16)targetSlot);
        if (sourceSlot != targetSlot) lbl_80309730[targetSlot].ready = 0;
    } else if (lbl_80309DE4[targetSlot] != 0 && lbl_80309700[targetSlot] != 0) {
        if (hasEffectKind) {
            switch (effectKind) {
            case 0x1B:
            case 0x1C:
            case 0x27:
            case 0x2F:
                bResolveCurrentActionOnActor((s16)targetSlot);
                if (sourceSlot != targetSlot) lbl_80309730[targetSlot].ready = 0;
                return;
            }
        }
        RESET_WORK(targetSlot);
    }
}

#define APPLY_RANGE(first, last) \
    for (slotIndex = (first), actorTasks = &lbl_80309700[(first)]; slotIndex <= (last); slotIndex++, actorTasks++) { \
        if (battleIsSlotActive((s8)slotIndex) != 0) { \
            s32 resolutionState = ((bTargetDispatchWorkView *)(*actorTasks)->unk24)->resolutionState; \
            if (resolutionState != 3 && resolutionState != 1) { \
                return dispatched; \
            } \
        } \
    } \
    for (dispatchSlotIndex = (first); dispatchSlotIndex <= (last); dispatchSlotIndex++) { \
        bResolveMagicOnTarget(sourceSlot, dispatchSlotIndex); \
    }

/* NON_MATCHING: bTryDispatchMagicTargets - pass 1: structured range loops and external switch-table relocation differ; all seven table targets and range/default paths reviewed. */
s32 bTryDispatchMagicTargets(s32 sourceSlot, s32 targetSlot, s32 targetMode, s32 actionKind)
{
    s32 slotIndex;
    s32 dispatchSlotIndex;
    UnkTask **actorTasks;
    u32 crewCounts;
    s32 dispatched = 0;

    switch (targetMode) {
    case 1:
    case 3:
        if (WORK(targetSlot)->resolutionState == 3 || WORK(targetSlot)->resolutionState == 1) {
            dispatched = 1;
            bResolveMagicOnTarget(sourceSlot, targetSlot);
        }
        break;
    case 0:
        dispatched = 1;
        bResolveCurrentActionOnActor((s16)targetSlot);
        break;
    case 5:
        if (!(lbl_80309DE4[sourceSlot]->statusFlags & 0x18)) {
            bResolveCurrentActionOnActor((s16)sourceSlot);
        } else {
            RESET_WORK(sourceSlot);
        }
        dispatched = 1;
        break;
    case 2:
        APPLY_RANGE(0, 3);
        dispatched = 1;
        break;
    case 4:
        APPLY_RANGE(4, 11);
        dispatched = 1;
        break;
    case 6:
        if (actionKind == 8) {
            crewCounts = shipCrewCountActiveByType();
            if (crewCounts & 0xFF00) {
                APPLY_RANGE(0, 3);
            }
            if (crewCounts & 0xFF) {
                APPLY_RANGE(4, 11);
            }
        } else {
            APPLY_RANGE(0, 11);
        }
        dispatched = 1;
        break;
    default:
        if (targetMode >= 0x20 && targetMode < 0x60) {
            APPLY_RANGE(4, 11);
            dispatched = 1;
        } else if (targetMode >= 0x60) {
            APPLY_RANGE(0, 3);
            dispatched = 1;
        } else {
            dispatched = 1;
        }
        break;
    }
    return dispatched;
}

#undef APPLY_RANGE

/* NON_MATCHING: bResolveMagicOnTarget - pass 1: corrected m2c's irregular switch and full-width indices; actionKind branch layout/register allocation remain different after assembly review. */
void bResolveMagicOnTarget(s32 sourceSlot, s32 targetSlot)
{
    UnkTask *targetTask;
    bTargetDispatchWorkView *targetWork;
    s32 effectKind;

    if (battleIsSlotActive((s8)targetSlot) != 0 && (lbl_80309DE4[targetSlot]->statusFlags & 8)) {
        WORK(targetSlot)->resolutionState = 5;
        return;
    }
    if (battleIsSlotActive((s8)sourceSlot) != 0 && (lbl_80309DE4[sourceSlot]->statusFlags & 0x200)) {
        targetTask = lbl_80309700[targetSlot];
        if (targetTask != 0) {
            ((bTargetDispatchWorkView *)targetTask->unk24)->resolutionState = 5;
        }
    } else if (battleIsSlotActive((s8)targetSlot) != 0) {
        if (lbl_80309DE4[targetSlot]->statusFlags & 0x40) {
            effectKind = battleGetAbilityEffect((u32)lbl_80309174[sourceSlot].actionId);
            switch (effectKind) {
            case 3:
            case 5:
            case 7:
            case 9:
            case 11:
            case 12:
            case 14:
            case 0x1A:
                WORK(targetSlot)->resolutionState = 5;
                return;
            }
        }
        targetWork = WORK(targetSlot);
        targetWork->flags |= 0x20;
        WORK(targetSlot)->resolutionState = 4;
        if (!(lbl_80309DE4[targetSlot]->statusFlags & 0x18)) {
            bResolveCurrentActionOnActor((s16)targetSlot);
            if (sourceSlot != targetSlot) {
                lbl_80309730[targetSlot].ready = 0;
            }
        } else {
            WORK(targetSlot)->resolutionState = 5;
            RESET_WORK(targetSlot);
        }
    } else if (lbl_80309DE4[targetSlot] != 0 && lbl_80309700[targetSlot] != 0) {
        effectKind = battleGetAbilityEffect((u32)lbl_80309174[sourceSlot].actionId);
        switch (effectKind) {
        case 0x1B:
        case 0x1C:
        case 0x2F:
            if (!(lbl_80309DE4[targetSlot]->statusFlags & 0x18)) {
                bResolveCurrentActionOnActor((s16)targetSlot);
                if (sourceSlot != targetSlot) {
                    lbl_80309730[targetSlot].ready = 0;
                }
            } else {
                WORK(targetSlot)->resolutionState = 5;
                RESET_WORK(targetSlot);
            }
            break;
        default:
            RESET_WORK(targetSlot);
            break;
        }
    }
}

#undef RESET_WORK
#undef WORK
