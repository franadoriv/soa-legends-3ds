#include "game/battle/b_actor_path.h"
#include "game/battle/battle_action_helpers.h"

extern void *memcpy(void *, const void *, u32);
extern void qsort(void *, u32, u32, s32 (*)(const void *, const void *));
extern s32 compareBySecondS32(const void *, const void *);

/* [V] The original has out-of-line calls between these functions. */
#pragma dont_inline on

/* NON_MATCHING: bPathVisitGridCell - pass 1: After two attempts, bounds/queue update scheduling and register allocation differ; all return paths reviewed. */
s32 bPathVisitGridCell(s8 x, s8 y, s8 distance, u8 *grid, s32 actorIndex)
{
    s32 nextWriteIndex;
    s32 cellIndex;
    s32 nextDistance;
    s32 oldDistance;

    if (x > 11) return 0;
    if (y > 11) return 0;
    if (bCanActorTraverseGridAt(x, y, grid, actorIndex) == 0) return 0;
    nextDistance = distance + 1;
    cellIndex = y * 11 + x;
    oldDistance = grid[cellIndex];
    if (oldDistance <= nextDistance && (u8)oldDistance != 0) return 1;
    lbl_80309300[lbl_8034734E].x = x;
    lbl_80309300[lbl_8034734E].y = y;
    grid[cellIndex] = nextDistance;
    nextWriteIndex = lbl_8034734E + 1;
    lbl_8034734E = nextWriteIndex;
    if ((s16)nextWriteIndex >= 0x200) lbl_8034734E = 0;
    return 2;
}

/* NON_MATCHING: bPathExpandGridNeighbors - pass 1: After two attempts, neighbor temporary lifetimes and stack frame differ; all eight calls and corner masks reviewed. */
void bPathExpandGridNeighbors(s8 x, s8 y, u8 *grid, s32 actorIndex, s32 unusedTargetIndex)
{
    s8 down, left, up, right;
    s8 blockedDirections = 0;
    u8 distance = grid[y * 11 + x];

    left = x - 1;
    if (bPathVisitGridCell(left, y, distance, grid, actorIndex) == 0) blockedDirections = 4;
    up = y - 1;
    if (bPathVisitGridCell(x, up, distance, grid, actorIndex) == 0) blockedDirections += 1;
    down = y + 1;
    if (bPathVisitGridCell(x, down, distance, grid, actorIndex) == 0) blockedDirections += 2;
    right = x + 1;
    if (bPathVisitGridCell(right, y, distance, grid, actorIndex) == 0) blockedDirections += 8;
    if (!(blockedDirections & 5)) bPathVisitGridCell(left, up, distance, grid, actorIndex);
    if (!(blockedDirections & 6)) bPathVisitGridCell(left, down, distance, grid, actorIndex);
    if (!(blockedDirections & 9)) bPathVisitGridCell(right, up, distance, grid, actorIndex);
    if (!(blockedDirections & 10)) bPathVisitGridCell(right, down, distance, grid, actorIndex);
}

/* NON_MATCHING: bCanActorTraverseGridAt - pass 1: After two attempts, nested-loop strength reduction and registers differ; every terrain mode and default reviewed. */
s32 bCanActorTraverseGridAt(s8 x, s8 y, u8 *grid, s32 actorIndex)
{
    battleActorStats *actor = lbl_80309DE4[actorIndex];
    s32 footprintSize = (s8)actor->gridWidth;
    s32 terrainMode = actor->traitFlags & 12;
    s32 column, row, offset;
    s32 value;
    u8 *columnStart;

    switch (terrainMode) {
    case 4:
        for (column = 0, columnStart = grid + x; column < footprintSize; column++, columnStart++) {
            for (row = 0, offset = y * 11; row < footprintSize; row++, offset += 11) {
                value = columnStart[offset];
                if (value != actorIndex + 0x50) {
                    if ((u8)value >= 0x7C) return 0;
                    if ((u8)value >= 0x50 && (u8)value <= 0x7F) return 0;
                }
            }
        }
        break;
    case 8:
        for (column = 0, columnStart = grid + x; column < footprintSize; column++, columnStart++) {
            for (row = 0, offset = y * 11; row < footprintSize; row++, offset += 11) {
                value = columnStart[offset];
                if (value != actorIndex + 0x50) {
                    if ((u8)value == 0 || (u8)value >= 0x7D) return 0;
                    if ((u8)value >= 0x50 && (u8)value <= 0x7F) return 0;
                }
            }
        }
        break;
    case 12:
        for (column = 0, columnStart = grid + x; column < footprintSize; column++, columnStart++) {
            for (row = 0, offset = y * 11; row < footprintSize; row++, offset += 11) {
                value = columnStart[offset];
                if (value != actorIndex + 0x50) {
                    if ((u8)value >= 0x7D) return 0;
                    if ((u8)value >= 0x50 && (u8)value <= 0x7F) return 0;
                }
            }
        }
        break;
    }
    return 1;
}

void bPathEnqueueTargetBorderCell(s8 x, s8 y, u8 *grid, s32 actorIndex, s32 targetIndex)
{
    bActorPathWorkView *actorWork;
    bActorPathWorkView *targetWork;
    s32 offset;
    s32 nextWriteIndex;

    if (x >= 0 && x <= 10 && y >= 0 && y <= 10) {
        actorWork = lbl_80309700[actorIndex]->unk24;
        targetWork = lbl_80309700[targetIndex]->unk24;
        if (bCanActorTraverseGridAt(x, y, grid, actorIndex) != 0 &&
            bCanActorOccupyGridAt(actorWork, targetWork, x, y) != 0) {
            lbl_80309300[lbl_8034734E].x = x;
            lbl_80309300[lbl_8034734E].y = y;
            offset = y * 11;
            grid[offset + x] = 1;
            nextWriteIndex = lbl_8034734E + 1;
            lbl_8034734E = nextWriteIndex;
            if ((s16)nextWriteIndex >= 0x200) lbl_8034734E = 0;
        }
    }
}

/* NON_MATCHING: bSearchActorPathToTarget - pass 1: After two attempts, rectangle/queue loop temporaries and frame differ; byte wrapping, saved coordinates and diagonal paths reviewed. */
s32 bSearchActorPathToTarget(s32 actorIndex, s32 targetIndex)
{
    bPathGridPosition origin, destination;
    bActorPathWorkView *actorWork, *targetWork;
    battleActorStats *targetActor;
    u8 *grid, *cell, *row;
    u8 footprintSize, targetWidth, targetY;
    u8 x, y, dx, dy;
    s8 left, top, right, bottom, firstX, scanX, scanY;
    s32 endY, rightEdge, bottomEdge, leftEdge, topEdge;
    s32 deltaX, deltaY, signX, signY;
    s8 distanceX, distanceY;
    s32 adjacent;
    s16 nextReadIndex;
    bPathQueuePoint *queuePoint;

    lbl_8034734E = 0;
    lbl_8034734C = 0;
    actorWork = lbl_80309700[actorIndex]->unk24;
    targetWork = lbl_80309700[targetIndex]->unk24;
    origin = actorWork->gridPosition;
    destination = targetWork->gridPosition;
    memcpy(actorWork->distanceGrid, lbl_80347354, 0x79);
    footprintSize = actorWork->actorStats->gridWidth;
    grid = actorWork->distanceGrid;
    actorWork->routeLength = 0;
    if (lbl_80309730[actorIndex].actionState == 4 && (s8)actorWork->previousPosition.cell.x != 0) {
        for (x = actorWork->previousPosition.cell.x; (s8)x < (s8)actorWork->previousPosition.cell.x + footprintSize; x++) {
            cell = grid + (s8)x + (s8)actorWork->previousPosition.cell.y * 11;
            for (y = actorWork->previousPosition.cell.y; (s8)y < (s8)actorWork->previousPosition.cell.y + footprintSize; y++, cell += 11) {
                *cell = 0x7D;
            }
        }
        for (x = actorWork->gridPosition.cell.x; (s8)x < (s8)actorWork->gridPosition.cell.x + footprintSize; x++) {
            cell = grid + (s8)x + (s8)actorWork->gridPosition.cell.y * 11;
            for (y = actorWork->gridPosition.cell.y; (s8)y < (s8)actorWork->gridPosition.cell.y + footprintSize; y++, cell += 11) {
                *cell = actorIndex + 0x50;
            }
        }
    }
    for (dx = footprintSize; dx-- != 0;) {
        for (dy = footprintSize; dy-- != 0;) {
            if (dx != 0 || dy != 0) {
                s32 offset = ((s8)origin.cell.y + dy) * 11;
                grid[(s8)origin.cell.x + dx + offset] =
                    lbl_80347350[(s8)origin.cell.x + dx + offset];
            }
        }
    }
    targetActor = targetWork->actorStats;
    targetY = destination.cell.y;
    targetWidth = targetActor->gridWidth;
    leftEdge = (s8)destination.cell.x - footprintSize;
    topEdge = (s8)targetY - footprintSize;
    bottomEdge = (s8)targetY + targetActor->gridHeight;
    left = leftEdge;
    top = topEdge;
    bottom = bottomEdge;
    endY = bottomEdge + 1;
    for (scanY = top; scanY < endY; scanY++) {
        bPathEnqueueTargetBorderCell(left, scanY, grid, actorIndex, targetIndex);
    }
    rightEdge = (s8)destination.cell.x + targetWidth;
    right = rightEdge;
    for (scanY = top; scanY < endY; scanY++) {
        bPathEnqueueTargetBorderCell(right, scanY, grid, actorIndex, targetIndex);
    }
    firstX = leftEdge + 1;
    for (scanX = firstX; scanX < rightEdge; scanX++) {
        bPathEnqueueTargetBorderCell(scanX, top, grid, actorIndex, targetIndex);
    }
    for (scanX = firstX; scanX < rightEdge; scanX++) {
        bPathEnqueueTargetBorderCell(scanX, bottom, grid, actorIndex, targetIndex);
    }
    row = grid + (s8)(topEdge + 1) * 11;
    for (scanY = topEdge + 1; scanY < (s8)targetY; scanY++, row += 11) {
        cell = row + firstX;
        for (scanX = firstX; scanX < rightEdge; scanX++, cell++) {
            if ((s8)*cell == 0) *cell = actorIndex + 0x50;
        }
    }
    row = grid + (s8)targetY * 11;
    for (; (s8)targetY < bottomEdge; targetY++, row += 11) {
        cell = row + firstX;
        for (scanX = firstX; scanX < (s8)destination.cell.x; scanX++, cell++) {
            if ((s8)*cell == 0) *cell = actorIndex + 0x50;
        }
    }
    do {
        queuePoint = &lbl_80309300[lbl_8034734C];
        nextReadIndex = lbl_8034734C + 1;
        lbl_8034734C = nextReadIndex;
        x = queuePoint->x;
        y = queuePoint->y;
        if (nextReadIndex >= 0x200) lbl_8034734C = 0;
        deltaX = (s8)actorWork->gridPosition.cell.x - (s8)x;
        signX = deltaX >> 31;
        deltaY = (s8)actorWork->gridPosition.cell.y - (s8)y;
        signY = deltaY >> 31;
        distanceX = (signX ^ deltaX) - signX;
        distanceY = (signY ^ deltaY) - signY;
        if (distanceX + distanceY == 1) {
            adjacent = 1;
        } else if (distanceX == 1 && distanceY == 1) {
            if (bCanActorTraverseGridAt(x, actorWork->gridPosition.cell.y, grid, actorIndex) == 0) {
                adjacent = 0;
            } else if (bCanActorTraverseGridAt(actorWork->gridPosition.cell.x, y, grid, actorIndex) == 0) {
                adjacent = 0;
            } else {
                adjacent = 1;
            }
        } else {
            adjacent = 0;
        }
        if (adjacent != 0) {
            actorWork->routeLength = grid[(s8)y * 11 + (s8)x];
            return 1;
        }
        bPathExpandGridNeighbors(x, y, grid, actorIndex, targetIndex);
    } while (lbl_8034734C != lbl_8034734E);
    return 0;
}

/* NON_MATCHING: bCanActorOccupyGridAt - pass 1: After two attempts, byte extensions and row-loop registers differ; signed dimensions and every terrain/default path reviewed. */
s32 bCanActorOccupyGridAt(bActorPathWorkView *actorWork, bActorPathWorkView *unusedTargetWork, s8 x, s8 y)
{
    s16 actorIndex = actorWork->actorIndex;
    battleActorStats *actor = actorWork->actorStats;
    s32 offset = y * 11;
    s8 width = actor->gridWidth;
    s32 terrainMode = lbl_80309DE4[actorIndex]->traitFlags & 12;
    s8 height = actor->gridHeight;
    u8 *grid = lbl_80347354;
    s32 row, column;
    u8 *cell;
    s32 value;

    for (row = 0; row < height; row++, offset += 11) {
        cell = grid + offset + x;
        for (column = 0; column < width; column++, cell++) {
            value = *cell;
            if (value != actorIndex + 0x50) {
                if ((u8)value >= 0x50 && (u8)value <= 0x7F) return 0;
                switch (terrainMode) {
                case 4:
                    if ((u8)value >= 0x7C) return 0;
                    break;
                case 8:
                    if ((u8)value == 0 || (u8)value >= 0x7D) return 0;
                    break;
                case 12:
                    if ((u8)value >= 0x7D) return 0;
                    break;
                }
            }
        }
    }
    return 1;
}

/* NON_MATCHING: bCanActorFitBesideTarget - pass 1: After two attempts, perimeter counter lifetimes and byte casts schedule differently; all four scans reviewed. */
s32 bCanActorFitBesideTarget(s32 actorIndex, s32 targetIndex)
{
    bActorPathWorkView *actorWork = lbl_80309700[actorIndex]->unk24;
    bActorPathWorkView *targetWork = lbl_80309700[targetIndex]->unk24;
    battleActorStats *actor = actorWork->actorStats;
    battleActorStats *targetActor = targetWork->actorStats;
    u8 targetX = targetWork->gridPosition.cell.x;
    u8 targetY = targetWork->gridPosition.cell.y;
    u8 left = targetX - actor->gridWidth;
    u8 top = targetY - actor->gridHeight;
    u8 targetHeight = targetActor->gridHeight;
    u8 targetWidth = targetActor->gridWidth;
    s32 totalHeight = actor->gridHeight + targetHeight;
    s16 outerCount = totalHeight + 1;
    s16 innerCount;
    s16 perimeterIndex;
    u8 coordinate;
    s8 fixedCoordinate;

    fixedCoordinate = left;
    for (perimeterIndex = 0, coordinate = top; perimeterIndex < outerCount; perimeterIndex++, coordinate++) {
        if (bCanActorOccupyGridAt(actorWork, targetWork, fixedCoordinate, coordinate) != 0) return 1;
    }
    fixedCoordinate = (u8)(targetX + targetWidth);
    for (perimeterIndex = 0, coordinate = top; perimeterIndex < outerCount; perimeterIndex++, coordinate++) {
        if (bCanActorOccupyGridAt(actorWork, targetWork, fixedCoordinate, coordinate) != 0) return 1;
    }
    innerCount = totalHeight - 1;
    fixedCoordinate = top;
    for (perimeterIndex = 0, coordinate = left + 1; perimeterIndex < innerCount; perimeterIndex++, coordinate++) {
        if (bCanActorOccupyGridAt(actorWork, targetWork, coordinate, fixedCoordinate) != 0) return 1;
    }
    fixedCoordinate = (u8)(targetY + targetHeight);
    for (perimeterIndex = 0, coordinate = left + 1; perimeterIndex < innerCount; perimeterIndex++, coordinate++) {
        if (bCanActorOccupyGridAt(actorWork, targetWork, coordinate, fixedCoordinate) != 0) return 1;
    }
    return 0;
}

/* NON_MATCHING: bIsActorAdjacentToTarget - pass 1: After two attempts, perimeter-loop registers differ; signed cell loads and conditional coordinate advances reviewed. */
s32 bIsActorAdjacentToTarget(s32 actorIndex, s32 targetIndex)
{
    u8 targetMarker = targetIndex + 0x50;
    bActorPathWorkView *actorWork = lbl_80309700[actorIndex]->unk24;
    battleActorStats *actor = actorWork->actorStats;
    u8 x = actorWork->gridPosition.cell.x;
    u8 y = actorWork->gridPosition.cell.y;
    u8 width = actor->gridWidth;
    u8 height = actor->gridHeight;
    u8 left = x - 1;
    u8 top = y - 1;
    u8 right, bottom, coordinate;
    s32 count = height + 2;
    s16 perimeterIndex;

    for (perimeterIndex = 0, coordinate = top; perimeterIndex < count; perimeterIndex++) {
        if (left <= 11 && coordinate <= 11) {
            if (targetMarker == (s8)lbl_80347354[left + coordinate * 11]) return 1;
            coordinate++;
        }
    }
    right = x + width;
    for (perimeterIndex = 0, coordinate = top; perimeterIndex < count; perimeterIndex++) {
        if (right <= 11 && coordinate <= 11) {
            if (targetMarker == (s8)lbl_80347354[right + coordinate * 11]) return 1;
            coordinate++;
        }
    }
    for (perimeterIndex = 0, coordinate = x; perimeterIndex < width; perimeterIndex++) {
        if (coordinate <= 11 && top <= 11) {
            if (targetMarker == (s8)lbl_80347354[top * 11 + coordinate]) return 1;
            coordinate++;
        }
    }
    bottom = y + height;
    for (perimeterIndex = 0, coordinate = x; perimeterIndex < width; perimeterIndex++) {
        if (coordinate <= 11 && bottom <= 11) {
            if (targetMarker == (s8)lbl_80347354[bottom * 11 + coordinate]) return 1;
            coordinate++;
        }
    }
    return 0;
}

s32 bEvaluateActorTargetApproach(s32 actorIndex, s32 targetIndex)
{
    bActorPathWorkView *actorWork = lbl_80309700[actorIndex]->unk24;

    actorWork->routeMode = 0;
    if (battleIsSlotActive(targetIndex) == 0) return 0;
    if (bIsActorAdjacentToTarget(actorIndex, targetIndex) != 0) {
        actorWork->routeMode = 1;
        return 1;
    }
    if (bCanActorFitBesideTarget(actorIndex, targetIndex) == 0) return 0;
    if (!(lbl_80309DE4[actorIndex]->traitFlags & 1)) return 0;
    if (bIsActorAdjacentToTarget(actorIndex, targetIndex) != 0) {
        actorWork->routeMode = 2;
        return 2;
    }
    if (bSearchActorPathToTarget(actorIndex, targetIndex) != 0) {
        actorWork->routeMode = 4;
        return 4;
    }
    actorWork->previousPosition.cell.x = 0;
    if (bSearchActorPathToTarget(actorIndex, targetIndex) != 0) {
        actorWork->routeMode = 4;
        return 4;
    }
    return 0;
}

/* NON_MATCHING: bMeasureActorGridDistance - pass 1: After two attempts, loop temporaries add an r31 save and reuse a work pointer; signed distances and repeated vertical delta reviewed. */
void bMeasureActorGridDistance(s32 unusedSourceActorIndex, bActorGridDistanceResult *result, s32 actorIndex,
                 battleActorStats *actor, s8 x, s8 y)
{
    s16 remainingWidth = (s8)actor->gridWidth;
    u8 remainingHeight = actor->gridHeight;
    s32 delta, sign;
    s8 distanceX, distanceY, axisDistance, gridDistance;
    s32 halfMinorDistance;

    delta = (s8)((bActorPathWorkView *)lbl_80309700[actorIndex]->unk24)->gridPosition.cell.x - x;
    sign = delta >> 31;
    distanceX = (sign ^ delta) - sign;
    while (--remainingWidth > 0) {
        delta = remainingWidth + (s8)((bActorPathWorkView *)lbl_80309700[actorIndex]->unk24)->gridPosition.cell.x - x;
        sign = delta >> 31;
        axisDistance = (sign ^ delta) - sign;
        if (distanceX > axisDistance) axisDistance = distanceX;
        distanceX = axisDistance;
    }
    delta = (s8)((bActorPathWorkView *)lbl_80309700[actorIndex]->unk24)->gridPosition.cell.y - y;
    sign = delta >> 31;
    distanceY = (sign ^ delta) - sign;
    while ((s8)--remainingHeight > 0) {
        /* [V] 80083938-8008396C repeats this delta without the loop index. */
        delta = (s8)((bActorPathWorkView *)lbl_80309700[actorIndex]->unk24)->gridPosition.cell.y - y;
        sign = delta >> 31;
        axisDistance = (sign ^ delta) - sign;
        if (distanceY > axisDistance) axisDistance = distanceY;
        distanceY = axisDistance;
    }
    gridDistance = distanceX;
    if (distanceY > distanceX) gridDistance = distanceY;
    result->gridDistance = gridDistance;
    if (distanceY > distanceX) halfMinorDistance = distanceX / 2;
    else halfMinorDistance = distanceY / 2;
    result->separationScore = (s8)(gridDistance + halfMinorDistance);
}

/* NON_MATCHING: bBuildActorDistanceSortedList - pass 1: After two attempts, actor-list setup and registers differ; flag bounds, packed results and full twelve-record sort reviewed. */
void bBuildActorDistanceSortedList(s32 actorIndex, bActorGridDistanceResult *results, s32 candidateFlags)
{
    s32 firstSlot;
    s32 lastSlot;
    s32 candidateIndex;
    bActorGridDistanceResult *result;
    battleActorStats **actorSlot;
    battleActorStats *actor;
    bActorPathWorkView *actorWork;
    s8 x, y;

    firstSlot = 4;
    if (candidateFlags & 1) firstSlot = 0;
    lastSlot = 3;
    if (candidateFlags & 2) lastSlot = 11;
    result = results;
    candidateIndex = firstSlot;
    actorSlot = &lbl_80309DE4[firstSlot];
    actorWork = lbl_80309700[actorIndex]->unk24;
    x = actorWork->gridPosition.cell.x;
    y = actorWork->gridPosition.cell.y;
    do {
        if (candidateIndex != actorIndex) {
            actor = *actorSlot;
            if (battleIsActorActive(actor) != 0) {
                bMeasureActorGridDistance(actorIndex, result, candidateIndex, actor, x, y);
                result->actorIndex = candidateIndex;
                result++;
            }
        }
        candidateIndex++;
        actorSlot++;
    } while (candidateIndex <= lastSlot);
    qsort(results, 12, 12, compareBySecondS32);
}

#define CLEAR_RESULT(i) \
    lbl_80302C08[i].gridDistance = 0x7F; \
    lbl_80302C08[i].actorIndex = -1
#define CLEAR_RESULTS() \
    CLEAR_RESULT(0); CLEAR_RESULT(1); CLEAR_RESULT(2); CLEAR_RESULT(3); \
    CLEAR_RESULT(4); CLEAR_RESULT(5); CLEAR_RESULT(6); CLEAR_RESULT(7); \
    CLEAR_RESULT(8); CLEAR_RESULT(9); CLEAR_RESULT(10); CLEAR_RESULT(11)

/* NON_MATCHING: bFindFarthestActor - pass 1: After two attempts, the reverse-scan pointer is hoisted into a saved register; all twelve slots and signed return reviewed. */
s32 bFindFarthestActor(s32 actorIndex, s32 candidateFlags)
{
    s32 resultIndex;
    bActorGridDistanceResult *result;

    CLEAR_RESULTS();
    bBuildActorDistanceSortedList(actorIndex, lbl_80302C08, candidateFlags);
    result = &lbl_80302C08[11];
    for (resultIndex = 11; resultIndex >= 0; resultIndex--, result--) {
        if (result->gridDistance != 0x7F) return lbl_80302C08[resultIndex].actorIndex;
    }
    return -1;
}

s32 bFindNearestActor(s32 actorIndex, s32 candidateFlags)
{
    CLEAR_RESULTS();
    bBuildActorDistanceSortedList(actorIndex, lbl_80302C08, candidateFlags);
    return lbl_80302C08[0].actorIndex;
}

/* NON_MATCHING: bFindNearestReachableTarget - pass 1: After two attempts, list pointer and signed candidate registers differ; first-candidate call and subsequent sentinel check reviewed. */
s32 bFindNearestReachableTarget(s32 actorIndex, s32 candidateFlags)
{
    bActorGridDistanceResult *result = lbl_80302C08;
    s8 candidateIndex;

    CLEAR_RESULTS();
    bBuildActorDistanceSortedList(actorIndex, lbl_80302C08, candidateFlags);
    candidateIndex = lbl_80302C08[0].actorIndex;
    do {
        if (bEvaluateActorTargetApproach(actorIndex, candidateIndex) != 0) return candidateIndex;
        result++;
        candidateIndex = result->actorIndex;
    } while (candidateIndex != -1);
    return -1;
}

#pragma dont_inline reset
