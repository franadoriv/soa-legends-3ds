#include "game/battle/b_action_route.h"

#pragma dont_inline on

extern bActionEffectPlanView lbl_80309174[];
extern bAbilityEffectDefinitionView lbl_802C4BF0[];
extern bItemSkillEffectDefinitionView lbl_802AD440[], lbl_802C7C34[];
extern UnkTask *lbl_80309700[];
extern s8 lbl_80347334;
extern u8 *lbl_80347354;

extern s32 battleIsSlotActive(s32);
extern s32 bDispatchActionEffect(s32, s32, s32, s32);
extern void bResolveAttackHit(s32, s32);
extern void bResolveCounterattackHit(s32, s32);
extern void bDispatchPendingActorResult(s32, s32);

s8 bGetActorSelectedActionEffect(s16 actorSlot)
{
    s16 actionId;
    s32 currentActorSlot = lbl_80347334;

    if (actorSlot == lbl_80309174[currentActorSlot].targetSlot && lbl_80309174[currentActorSlot].actionKind == 3) {
        return 0;
    }
    switch (lbl_80309174[actorSlot].actionKind) {
    case 3:
        return 0;
    case 1:
    case 2:
    case 8:
        actionId = lbl_80309174[actorSlot].actionId;
        if (actorSlot < 4) {
            return (s8)lbl_802C4BF0[actionId].effectKind;
        }
        return (s8)lbl_802AD440[actionId].skillEffectKind;
    case 5:
        return (s8)lbl_802C7C34[lbl_80309174[actorSlot].actionId - 240].itemEffectKind;
    case 12:
        return (s8)lbl_802AD440[lbl_80309174[actorSlot].actionId + 36].skillEffectKind;
    default:
        return 0;
    }
}

/* NON_MATCHING: bGetCurrentActorSelectedActionEffect - pass 1: disabling automatic inlining retains an extra return sign extension; the selected actor and returned byte agree with the reference. */
s32 bGetCurrentActorSelectedActionEffect(void)
{
    return bGetActorSelectedActionEffect(lbl_80347334);
}

/* NON_MATCHING: bResolveCurrentActionOnActor - pass 1: two type/inlining forms retain different saved registers and byte conversions; all switch targets and follow-up calls were reviewed. */
void bResolveCurrentActionOnActor(s32 actorSlot)
{
    s16 actionId;
    s32 currentActorSlot;
    u8 effectKind;

    effectKind = bGetActorSelectedActionEffect(lbl_80347334);
    if ((s8)effectKind == 0x1B || (s8)effectKind == 0x1C || (s8)effectKind == 0x2F || (s8)effectKind == 0x27 ||
        battleIsSlotActive((s8)actorSlot) != 0) {
        ((bActionRouteWorkView *)lbl_80309700[(s16)actorSlot]->unk24)->route.action.resultPending = 1;
        currentActorSlot = lbl_80347334;
        switch (lbl_80309174[currentActorSlot].actionKind) {
        case 3:
            if (currentActorSlot != (s16)actorSlot) {
                bResolveAttackHit(actorSlot, currentActorSlot);
                return;
            }
            bResolveCounterattackHit(actorSlot, lbl_80309174[(s16)actorSlot].targetSlot);
            return;
        case 1:
            bDispatchActionEffect(currentActorSlot, actorSlot, 1, (s8)effectKind);
            return;
        case 2:
            bDispatchActionEffect(currentActorSlot, actorSlot, 1, (s8)effectKind);
            if (currentActorSlot <= 3) {
                actionId = lbl_80309174[currentActorSlot].actionId;
                if ((s32)lbl_802C4BF0[actionId].effectMode == 2 && actionId != 0x38) {
                    bDispatchPendingActorResult(actorSlot, 0xA);
                    return;
                }
            }
            break;
        case 5:
            bDispatchActionEffect(currentActorSlot, actorSlot, 4, (s8)effectKind);
            return;
        case 8:
            if (lbl_80309174[currentActorSlot].actionId == 0x3D) {
                bDispatchActionEffect(currentActorSlot, actorSlot, 2, (s8)effectKind);
                return;
            }
            bDispatchActionEffect(currentActorSlot, actorSlot, 3, (s8)effectKind);
            return;
        case 12:
            bDispatchActionEffect(currentActorSlot, actorSlot, 5, (s8)effectKind);
            if ((s8)effectKind == 0x27) {
                bDispatchPendingActorResult(actorSlot, 0xA);
            }
            break;
        }
    }
}

/* NON_MATCHING: bActorRouteHasMovingStartAndMultipleSegments - pass 1: the typed routePoint cursor adds a base adjustment and changes registers; sentinel tests and the invariant initial delta follow every reference loop path. */
s32 bActorRouteHasMovingStartAndMultipleSegments(s32 actorSlot)
{
    s32 segmentCount = 0;
    s8 initialDeltaX, initialDeltaY;
    bActionRouteWorkView *actorWork = lbl_80309700[actorSlot]->unk24;
    bRouteGridPoint *routePoint = actorWork->route.points;

    if ((s8)routePoint[0].x == -1) {
        return 0;
    }
    if ((s8)routePoint[1].x == -1) {
        return 0;
    }
    initialDeltaX = routePoint[0].x - actorWork->gridPosition.x;
    initialDeltaY = routePoint[0].y - actorWork->gridPosition.y;
    /* [V] 800823A4-800823C8 retain these initial deltas on every iteration. */
    do {
        if (initialDeltaX != 0 || initialDeltaY != 0) {
            ++segmentCount;
        }
    } while ((s8)(routePoint++)[2].x != -1);
    return segmentCount >= 2;
}

/* NON_MATCHING: bBuildActorRouteFromDistanceGrid - pass 1: two typed loop forms retain cursor, saved-register and scheduling differences; previous-coordinate deltas, distanceGrid writes and the terminal byte follow the reference. */
u8 bBuildActorRouteFromDistanceGrid(bActionRouteWorkView *actorWork)
{
    bRouteGridPoint gridPosition;
    bRouteGridPoint previousStepDelta;
    u8 routeLength;
    u8 remainingDistance;
    u8 previousX, previousY;
    bRouteGridPoint *routeOutput;
    s8 *distanceGrid;

    if (actorWork->routeMode == 1 || actorWork->routeMode == 2) {
        actorWork->routeLength = 0;
        return 0;
    }
    routeLength = actorWork->routeLength;
    routeOutput = actorWork->route.points;
    remainingDistance = routeLength;
    distanceGrid = actorWork->distanceGrid;
    gridPosition.x = actorWork->gridPosition.x;
    gridPosition.y = actorWork->gridPosition.y;
    previousStepDelta.x = 0;
    previousStepDelta.y = 0;
    for (; (s8)remainingDistance > 0; --remainingDistance) {
        previousX = gridPosition.x;
        previousY = gridPosition.y;
        bStepToRouteDistanceNeighbor(&gridPosition, remainingDistance, distanceGrid, &previousStepDelta);
        previousStepDelta.x = previousX - gridPosition.x;
        previousStepDelta.y = previousY - gridPosition.y;
        routeOutput->x = gridPosition.x;
        routeOutput->y = gridPosition.y;
        ++routeOutput;
        lbl_80347354[(s8)gridPosition.y * 11 + (s8)gridPosition.x] = remainingDistance + 0x60;
    }
    actorWork->route.points[(s8)routeLength].x = -1;
    return routeLength;
}

/* NON_MATCHING: bStepToRouteDistanceNeighbor - pass 2: the permuter and three manual forms leave an extra directionCode sign extension and register differences; all eight preferred moves, signed-byte conversions and the ordered fallback were checked against the reference. */
s32 bStepToRouteDistanceNeighbor(bRouteGridPoint *gridPosition, s32 requiredDistance, s8 *distanceGrid,
                bRouteGridPoint *previousStepDelta)
{
    s8 directionCode;
    u8 x;
    /* The permuter chose this storage width; every use converts the loaded byte to s8. */
    long long y;

    x = gridPosition->x;
    y = gridPosition->y;
    directionCode = ((s8)previousStepDelta->x + 1) * 16 + 1;
    directionCode += previousStepDelta->y;
    switch (directionCode) {
    case 0:
        if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[-12]) {
            gridPosition->y = (s8)y - 1;
            gridPosition->x = (s8)x - 1;
            return 1;
        }
        break;
    case 1:
        if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[-1]) {
            gridPosition->x = (s8)x - 1;
            return 1;
        }
        break;
    case 2:
        if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[10]) {
            gridPosition->y = (s8)y + 1;
            gridPosition->x = (s8)x - 1;
            return 1;
        }
        break;
    case 16:
        if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[-11]) {
            gridPosition->y = (s8)y - 1;
            return 1;
        }
        break;
    case 18:
        if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[11]) {
            gridPosition->y = (s8)y + 1;
            return 1;
        }
        break;
    case 32:
        if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[-10]) {
            gridPosition->y = (s8)y - 1;
            gridPosition->x = (s8)x + 1;
            return 1;
        }
        break;
    case 33:
        if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[1]) {
            gridPosition->x = (s8)x + 1;
            return 1;
        }
        break;
    case 34:
        if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[12]) {
            gridPosition->y = (s8)y + 1;
            gridPosition->x = (s8)x + 1;
            return 1;
        }
        break;
    }
    if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[-1]) {
        gridPosition->x = (s8)x - 1;
    } else if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[1]) {
        gridPosition->x = (s8)x + 1;
    } else if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[-11]) {
        gridPosition->y = (s8)y - 1;
    } else if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[11]) {
        gridPosition->y = (s8)y + 1;
    } else if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[-12]) {
        gridPosition->y = (s8)y - 1;
        gridPosition->x = (s8)x - 1;
    } else if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[10]) {
        gridPosition->y = (s8)y + 1;
        gridPosition->x = (s8)x - 1;
    } else if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[-10]) {
        directionCode = y;
        gridPosition->y = directionCode - 1;
        gridPosition->x = (s8)x + 1;
    } else if ((s8)requiredDistance == (distanceGrid + (s8)y * 11 + (s8)x)[12]) {
        gridPosition->y = (s8)y + 1;
        gridPosition->x = (s8)x + 1;
    } else {
        return 0;
    }
    return 1;
}
