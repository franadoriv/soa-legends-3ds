#include "game/battle/b_actor_action_helpers.h"
#include "game/battle/b_battle_calculations.h"
#include "game/battle/b_actor_command.h"

extern s32 battleGetActionTargetMode(s32);
extern s32 battleIsSlotActive(s8);
extern s32 bGetActorSelectedActionEffect(s16);
extern void bResolveCurrentActionOnActor(s16);
extern f32 bGridRowToWorldZ(s8, u8);
extern f32 bGridColumnToWorldX(s8, u8);
extern s32 rand(void);

s32 bIsCurrentActionTarget(s32 candidateSlot)
{
    s32 targetSlot;
    u8 targetMode;

    targetSlot = lbl_80309174[lbl_80347334].targetSlot;
    targetMode = battleGetActionTargetMode(lbl_80347334);
    if (candidateSlot == targetSlot) {
        return 1;
    }
    switch (targetMode) {
    case 2:
        if (candidateSlot < 4) {
            return 1;
        }
        break;
    case 4:
        if (candidateSlot >= 4) {
            return 1;
        }
        break;
    case 6:
        return 1;
    }
    if (candidateSlot >= 0x20 && candidateSlot < 0x60 && candidateSlot >= 4) {
        return 1;
    }
    if (candidateSlot >= 0x60 && candidateSlot < 4) {
        return 1;
    }
    return 0;
}

void bStartActorGridMove(s16 actorSlot)
{
    lbl_80309730[actorSlot].actionState = 4;
    lbl_80309730[actorSlot].ready = 0;
    lbl_80302BF0[actorSlot] = 0;
}

void bResetActorActionState(s16 actorSlot, s32 actionState)
{
    lbl_80309730[actorSlot].actionState = actionState;
    lbl_80309730[actorSlot].ready = 0;
    lbl_80302BF0[actorSlot] = 0;
}

void bChangeActorActionState(s16 actorSlot, s32 actionState)
{
    bActorPendingResultView *work = lbl_80309700[actorSlot]->unk24;

    if (work->flags & 0x20) {
        work->flags &= ~0x20;
        lbl_80309730[actorSlot].actionState = 0x12;
    }
    if (actionState != lbl_80309730[actorSlot].actionState) {
        lbl_80309730[actorSlot].actionState = actionState;
        lbl_80309730[actorSlot].ready = 0;
        lbl_80302BF0[actorSlot] = 0;
    }
}

/* NON_MATCHING: bSetActorIdleState - pass 1: Index/work registers differ after explicit state and index lifetimes; both parity branches and default reviewed. */
void bSetActorIdleState(s32 actorSlot, s32 idleState)
{
    s32 requestedState = actorSlot;
    s16 slotIndex = actorSlot;
    s32 lowHpVariant = 0;
    UnkTask *task = lbl_80309700[slotIndex];
    bActorPendingResultView *work;

    if (task != 0) {
        work = task->unk24;
        if (work->flags & 0x20) {
            work->flags &= ~0x20;
            lbl_80309730[slotIndex].actionState = 0x12;
        }
        if (lbl_80309DE4[slotIndex]->flags & 0x8000) {
            lowHpVariant = 1;
        }
        switch (idleState) {
        case 0:
        case 1:
            requestedState = lowHpVariant != 0;
            break;
        case 2:
        case 3:
            requestedState = 2;
            if (lowHpVariant != 0) {
                requestedState = 3;
            }
            break;
        }
        switch (lbl_80309730[slotIndex].actionState) {
        case 0:
        case 2:
            if (requestedState == 0 || requestedState == 2) {
                lbl_80309730[slotIndex].actionState = requestedState;
                return;
            }
            break;
        case 1:
        case 3:
            if (requestedState == 1 || requestedState == 3) {
                lbl_80309730[slotIndex].actionState = requestedState;
                return;
            }
            break;
        }
        bChangeActorActionState(slotIndex, requestedState);
    }
}

/* NON_MATCHING: bRestoreGridFootprintAndMarkActor - pass 1: Grid-loop unrolling/register allocation differs after structured counter/coordinate probes; signed starts and byte strides reviewed. */
#pragma dont_inline on
void bRestoreGridFootprintAndMarkActor(bActorActionGridView *position, s16 actorSlot, s16 footprintSize, s8 restoreX, s8 restoreY)
{
    s32 x;
    s32 y;
    s32 column = restoreX;
    u8 currentX = position->x;
    u8 currentY = position->y;
    s32 currentColumn;
    s32 row;

    for (x = 0; x < footprintSize; x++, column++) {
        for (y = 0; y < footprintSize; y++) {
            lbl_80347354[restoreY + y].cells[column] = lbl_80347350[restoreY + y].cells[column];
        }
    }
    currentColumn = (s8) currentX;
    for (x = 0; x < footprintSize; x++, currentColumn++) {
        for (y = 0, row = (s8) currentY; y < footprintSize; y++, row++) {
            lbl_80347354[row].cells[currentColumn] = actorSlot + 0x50;
        }
    }
}
#pragma dont_inline reset

/* NON_MATCHING: bClearActorGridMoveTrail - pass 1: Absolute-value temporaries/register allocation differ after preventing grid-helper inlining; signed deltas/division and all loop paths reviewed. */
void bClearActorGridMoveTrail(bActorActionGridView *position, s16 actorSlot)
{
    u8 previousX = position->previousX;
    u8 x = position->x;
    u8 y = position->y;
    u8 previousY = position->previousY;
    s8 dx;
    s8 dy;
    s8 steps;
    s8 stepX;
    s8 stepY;
    s8 footprintSize;
    s32 offsetX;
    s32 offsetY;
    s32 step;

    if ((s8) x != (s8) previousX || (s8) y != (s8) previousY) {
        dx = (s8) previousX - x;
        dy = (s8) previousY - y;
        footprintSize = lbl_80309DE4[actorSlot]->footprintWidth;
        if (((dx >> 31) ^ dx) - (dx >> 31) > ((dy >> 31) ^ dy) - (dy >> 31)) {
            steps = ((dx >> 31) ^ dx) - (dx >> 31);
            stepX = dx / steps;
            stepY = dy / steps;
        } else {
            steps = ((dy >> 31) ^ dy) - (dy >> 31);
            stepX = dx / steps;
            stepY = dy / steps;
        }
        offsetY = 0;
        offsetX = 0;
        for (step = 0; step < steps; step++) {
            bRestoreGridFootprintAndMarkActor(position, actorSlot, footprintSize, (s8) ((s8) previousX - offsetX), (s8) ((s8) previousY - offsetY));
            offsetY += stepY;
            offsetX += stepX;
        }
    }
}

/* NON_MATCHING: bTryReserveActorGridPosition - pass 1: Grid loop/address registers differ after size and coordinate lifetime probes; collision, empty-size and position stores reviewed. */
s32 bTryReserveActorGridPosition(bActorActionGridView *position, s8 gridX, s8 gridY, s16 actorSlot)
{
    s32 x;
    s32 y;
    s32 column = gridX;
    s32 marker = actorSlot + 0x50;
    u8 footprintSize = lbl_80309DE4[actorSlot]->footprintWidth;
    s8 cell;
    u8 oldX;
    u8 oldY;

    for (x = 0; x < (s8) footprintSize; x++, column++) {
        for (y = 0; y < (s8) footprintSize; y++) {
            cell = lbl_80347354[gridY + y].cells[column];
            if (cell >= 0x50 && cell < 0x60 && cell != marker) {
                return 0;
            }
        }
    }
    oldY = position->y;
    oldX = position->x;
    position->previousX = oldX;
    position->previousY = oldY;
    column = gridX;
    for (x = 0; x < (s8) footprintSize; x++, column++) {
        for (y = 0; y < (s8) footprintSize; y++) {
            lbl_80347354[gridY + y].cells[column] = marker;
        }
    }
    position->x = gridX;
    position->y = gridY;
    lbl_803097F0.entries[actorSlot].x = bGridColumnToWorldX(gridX, footprintSize);
    lbl_803097F0.entries[actorSlot].y = bGridRowToWorldZ(gridY, footprintSize);
    return 1;
}

s32 bTryPrepareCounterattack(s16 attackerSlot, s16 defenderSlot)
{
    bActorCombatStatsView *defender = lbl_80309DE4[defenderSlot];
    u32 flags = defender->flags;

    if (flags & 0x6D00) {
        return 0;
    }
    if ((defenderSlot < 4 && attackerSlot < 4) || (defenderSlot >= 4 && attackerSlot >= 4)) {
        return 0;
    }
    if ((s32) lbl_80309730[defenderSlot].hitResult == 2) {
        return 0;
    }
    if (!(flags & 2) && !(flags & 0x800000)) {
        if (defender->baseCounterattackGain == 0) {
            return 0;
        }
        if (rand() % 100 >= defender->counterattackChance) {
            return 0;
        }
    }
    if (lbl_80309730[attackerSlot].actionState == 7) {
        if (!(lbl_80309DE4[defenderSlot]->attributes & 0x80)) {
            return 0;
        }
        lbl_80309174[defenderSlot].x = 1;
    } else if (!(lbl_80309DE4[defenderSlot]->attributes & 0x40)) {
        lbl_80309174[defenderSlot].x = 1;
    } else {
        lbl_80309174[defenderSlot].x = 0;
    }
    flags = defender->flags;
    if ((flags & 2) || (flags & 0x800000)) {
        defender->counterattackChance = 100;
    } else {
        defender->counterattackChance = 0;
    }
    return 1;
}

/* NON_MATCHING: bResolveAttackHit - pass 1: Saved field-address registers differ after explicit pointer lifetimes; result overrides, redirection and defeat paths reviewed. */
void bResolveAttackHit(s16 targetSlot, s16 attackerSlot)
{
    bActorPendingResultView *work = lbl_80309700[targetSlot]->unk24;
    bActorActionGridView *plan;
    bActorStateRecordView *actorState;
    u8 *resultField;
    u8 *planCounterattackPending;
    u8 *planResponseTarget;
    u8 *planResponseMode;
    u8 *stateCounterattackPending;
    u8 *stateResponseTarget;
    u8 *stateResponseMode;
    u8 *stateTarget;
    s32 hitResult;
    s32 rolledHitResult;
    s16 damage;
    s8 inflictedEffect;

    work->effectCodes[0] = 0;
    work->effectCodes[1] = -1;
    work->effectCodes[2] = -1;
    work->effectCodes[3] = -1;
    hitResult = bRollAttackHitResult(attackerSlot, targetSlot);
    rolledHitResult = hitResult;
    if (hitResult != 0) {
        if (lbl_80309DE4[targetSlot]->flags & 4) {
            hitResult = 4;
        } else if (lbl_80309DE4[targetSlot]->flags & 1) {
            hitResult = 3;
        }
    }
    resultField = &lbl_80309730[targetSlot].hitResult;
    *resultField = hitResult;
    lbl_80309174[targetSlot].hitResult = rolledHitResult;
    damage = bCalcPhysicalAttackDamage(attackerSlot, targetSlot, hitResult, rolledHitResult);
    work->damage = damage;
    plan = &lbl_80309174[targetSlot];
    planCounterattackPending = &plan->counterattackPending;
    *planCounterattackPending = 0;
    *planCounterattackPending = 0;
    actorState = &lbl_80309730[targetSlot];
    planResponseTarget = &plan->responseTarget;
    stateResponseTarget = &actorState->responseTarget;
    planResponseMode = &plan->x;
    stateResponseMode = &actorState->responseMode;
    stateTarget = &actorState->targetSlot;
    stateCounterattackPending = &actorState->counterattackPending;
    *planResponseTarget = targetSlot;
    *stateCounterattackPending = 0;
    *stateResponseTarget = targetSlot;
    *stateResponseMode = *planResponseMode;
    *stateTarget = *planResponseTarget;
    if (hitResult != 0 && (hitResult != 4 || (lbl_80309DE4[targetSlot]->flags & 0x800000))) {
        if (lbl_80309DE4[targetSlot]->health > damage) {
            bRollAttackSecondaryEffect(attackerSlot, targetSlot);
            if (targetSlot == lbl_80309174[attackerSlot].targetSlot) {
                inflictedEffect = lbl_80309174[targetSlot].inflictedEffect;
                switch (inflictedEffect) {
                case 5:
                case 6:
                case 0x44:
                    break;
                default:
                    if (bTryPrepareCounterattack(attackerSlot, targetSlot) != 0) {
                        bResolveCurrentActionOnActor(attackerSlot);
                        *planCounterattackPending = 1;
                        *planResponseTarget = attackerSlot;
                        *stateCounterattackPending = 1;
                        *stateResponseTarget = attackerSlot;
                        *stateResponseMode = *planResponseMode;
                        *stateTarget = *planResponseTarget;
                    }
                    break;
                }
            }
        } else {
            *resultField = 5;
            *planCounterattackPending = 0;
            *stateCounterattackPending = 0;
            *planResponseTarget = targetSlot;
            *stateResponseTarget = targetSlot;
        }
    }
}

/* NON_MATCHING: bResolveCounterattackHit - pass 1: Call setup and saved result-address registers differ after pointer-lifetime probe; unused arguments to constant-return callee omitted. */
void bResolveCounterattackHit(s16 targetSlot, s16 attackerSlot)
{
    bActorPendingResultView *work = lbl_80309700[targetSlot]->unk24;
    u8 *resultField;
    s32 hitResult;
    s32 baseHitResult;
    s16 damage;

    work->effectCodes[0] = 0;
    work->effectCodes[1] = -1;
    work->effectCodes[2] = -1;
    work->effectCodes[3] = -1;
    hitResult = bGetCounterattackHitResult();
    baseHitResult = hitResult;
    if (hitResult != 0) {
        if (lbl_80309DE4[targetSlot]->flags & 4) {
            hitResult = 4;
        } else if (lbl_80309DE4[targetSlot]->flags & 1) {
            hitResult = 3;
        }
    }
    resultField = &lbl_80309730[targetSlot].hitResult;
    *resultField = hitResult;
    lbl_80309174[targetSlot].hitResult = baseHitResult;
    damage = bCalcPhysicalAttackDamage(attackerSlot, targetSlot, hitResult, baseHitResult);
    work->damage = damage;
    if (damage != 0) {
        if (lbl_80309DE4[targetSlot]->health > damage) {
            bRollAttackSecondaryEffect(attackerSlot, targetSlot);
            return;
        }
        *resultField = 5;
    }
}

/* NON_MATCHING: bDispatchPendingActorResult - pass 1: Saved argument/kind and work-pointer registers differ after return-width and cast probes; every sentinel and pending-flag path reviewed. */
void bDispatchPendingActorResult(s16 actorSlot, s16 commandState)
{
    s32 effectKind;
    bActorPendingResultView *work;

    effectKind = bGetActorSelectedActionEffect(lbl_80347334);
    if ((s8) effectKind == 0x1B || (s8) effectKind == 0x1C || (s8) effectKind == 0x2F || (s8) effectKind == 0x27 || battleIsSlotActive((s8) actorSlot) != 0) {
        work = lbl_80309700[actorSlot]->unk24;
        if (work->resultPending != 0 && (work->damage != -1 || work->effectCodes[0] != -1 || work->effectCodes[1] != -1 || work->effectCodes[2] != -1 || work->effectCodes[3] != -1)) {
            work->resultPending = 0;
            bApplyActorCommand(actorSlot, commandState, (s8) effectKind);
        }
    }
}
