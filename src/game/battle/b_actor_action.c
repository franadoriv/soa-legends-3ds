#include "game/battle/b_actor_action.h"

#define WORK(task) ((bActorActionWork *)(task)->unk24)

/* The compiler unrolls these twelve candidate resets at each call site. */
#define RESET_CANDIDATES() do { \
    s32 resetIndex; \
    for (resetIndex = 0; resetIndex < 12; resetIndex++) { \
        lbl_80302C08[resetIndex].gridDistance = 0x7F; \
        lbl_80302C08[resetIndex].actor = -1; \
    } \
} while (0)

/* NON_MATCHING: bTryDispatchActorAction - pass 1: two typed switch/loop forms retain different register allocation and task-array load scheduling; all cases and four actor checks reviewed. */
s32 bTryDispatchActorAction(s32 actor, s32 requestedTarget) {
    bActorActionStatus *meta;
    UnkTask **task;
    UnkTask **next;
    s32 i;
    s32 target;
    s32 result;
    u32 kind;
    u8 category;
    s8 state;

    target = requestedTarget;
    result = 0;
    WORK(lbl_80309700[actor])->state = 3;
    if (target == -1) {
        if (lbl_80309DE4[actor]->flags & 0x400000) {
            target = actor;
        } else {
            return 1;
        }
    }
    kind = lbl_80309174[actor].kind;
    category = battleGetActionTargetMode(actor);
    switch (kind) {
    case 2:
        if (battleGetAbilityEffect(lbl_80309174[actor].action) == 0x2F) {
            task = lbl_80309700;
            next = task + 1;
            if ((task[0] == 0 || (state = WORK(task[0])->state, state == 3) || state == 1) &&
                (task[1] == 0 || (state = WORK(task[1])->state, state == 3) || state == 1) &&
                (*(++next) == 0 || (state = WORK(*next)->state, state == 3) || state == 1) &&
                (next[1] == 0 || (state = WORK(next[1])->state, state == 3) || state == 1)) {
                meta = lbl_80309730;
                for (i = 0; i <= 3; i++, meta++, task++) {
                    if (*task != 0) {
                        WORK(*task)->flags |= 0x20;
                        WORK(*task)->state = 4;
                        bResolveCurrentActionOnActor((s16)i);
                        if (actor != i) {
                            meta->ready = 0;
                        }
                    }
                }
                result = 1;
            }
        } else {
            result = bTryDispatchNonMagicActionTargets(actor, target, category, kind);
        }
        break;
    case 3:
    case 5:
    case 8:
    case 12:
        result = bTryDispatchNonMagicActionTargets(actor, target, category, kind);
        break;
    case 1:
        result = bTryDispatchMagicTargets(actor, target, category, kind);
        break;
    }
    return result;
}

s16 actorGetActionKind(s32 actor) {
    return WORK(bActorGetTaskByIdOrDefault((s8)actor))->action->kind;
}

s32 bTryMarkActorReady(s32 actor) {
    s16 action;
    u8 category;

    if (lbl_8034733C == 4) {
        return 0;
    }
    if (bIsPresentationWorkIdle() == 1) {
        category = battleGetActionTargetMode(lbl_80347334);
        if (battleIsSlotActive((s8)actor) == 0) {
            lbl_80309730[actor].ready = 1;
            return 1;
        }
        if ((s32)category > 6) {
            action = WORK(bActorGetTaskByIdOrDefault((s8)actor))->action->kind;
            switch (action) {
            case 0xB:
            case 0xC:
            case 0xD:
            case 0x20:
                break;
            default:
                lbl_80309730[actor].ready = 1;
                return 1;
            }
        }
    }
    return 0;
}

/* NON_MATCHING: bAdvanceActorPathWaypoint - pass 1: pointer and indexed structured loops differ in induction and unrolling; sentinel exits, signed deltas and the twenty-step turn scan reviewed. */
void bAdvanceActorPathWaypoint(bActorActionWork *work) {
    s32 index;
    s32 straight;
    s32 turn;
    s32 step;
    s32 x, y;
    s8 dx, dy;
    s8 nextDx, nextDy;
    s8 deltaX, deltaY;
    bGridPosition *corner;

    index = work->pathIndex;
    x = (s8)work->position.x;
    y = (s8)work->position.y;
    if ((s8)work->path[index].x != -1) {
        dx = work->path[index].x - x;
        dy = work->path[index].y - y;
        turn = 0;
        for (straight = 0; straight <= 10; straight++) {
            if ((s8)work->path[index + straight + 1].x == -1) {
                break;
            }
            step = straight + 2;
            deltaX = work->path[index + straight + 1].x - x;
            deltaY = work->path[index + straight + 1].y - y;
            if (deltaX != dx * step || deltaY != dy * step) {
                corner = &work->path[index + straight];
                nextDx = corner[1].x - (s8)corner->x;
                nextDy = corner[1].y - (s8)corner->y;
                if (dx == nextDx || dy == nextDy) {
                    for (turn = 1; turn <= 20; turn++) {
                        if ((s8)corner[turn + 1].x == -1) {
                            break;
                        }
                        step = turn + 2;
                        deltaX = corner[turn + 1].x - (s8)corner->x;
                        deltaY = corner[turn + 1].y - (s8)corner->y;
                        if (deltaX != nextDx * step || deltaY != nextDy * step) {
                            break;
                        }
                    }
                }
                break;
            }
        }
        work->pathIndex = index + straight + turn;
    }
}

/* NON_MATCHING: bPollActorActionReady - pass 1: two ready-flag access forms retain different load scheduling and registers; all 23 switch slots and signed timer wrap reviewed. */
s32 bPollActorActionReady(s32 actor, u32 mode) {
    s16 old;
    s16 action;
    s32 ready;
    s8 *readyFlag;
    bActorActionWork *work;

    work = WORK(bActorGetTaskByIdOrDefault((s8)actor));
    readyFlag = &lbl_80309730[actor].ready;
    ready = *readyFlag;
    action = work->action->kind;
    if (ready != 0) {
        switch (mode) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (action != 2 && action != 7 && action != 0xB && action != 0x20 && action != 0xD) {
                ready = -1;
            }
            break;
        case 4:
            if (action != 3 && action != 6) {
                ready = -1;
            }
            break;
        case 5:
        case 6:
        case 17:
            if (action != 4 && action != 8) {
                ready = -1;
            }
            break;
        case 7:
            if (action != 5) {
                ready = -1;
            }
            break;
        case 8:
            if (action != 0xC) {
                ready = -1;
            }
            break;
        case 9:
            if (action != 0x11) {
                ready = -1;
            }
            break;
        case 10:
            if (action != 0x14) {
                ready = -1;
            }
            break;
        case 18:
            if (action != 0xB && action != 0x20 && action != 0xD && action != 0xC) {
                ready = -1;
            }
            break;
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 19:
        case 20:
        case 21:
        case 22:
            break;
        }
    }
    if (ready == 0 && bIsPresentationWorkIdle() == 1 && lbl_8034733C != 4) {
        old = lbl_80302BF0[actor];
        lbl_80302BF0[actor] = old + 1;
        if (old > 0x1E && lbl_80302BF0[actor] > 0xF0) {
            lbl_80302BF0[actor] = 0;
            *readyFlag = 1;
            return 1;
        }
    }
    return ready;
}

void bActorResumeSavedCallback(UnkTask *task) {
    UnkTask *actorTask;
    s16 actor;
    UnkTaskCallback callback;

    actor = WORK(task)->actor;
    switch (task->unk19[0]) {
    case 0:
        if (bPollActorActionReady(actor, 22) != 0) {
            bSetActorIdleState(actor, 0);
            task->unk19[0] = 1;
        }
        break;
    case 1:
        if (bPollActorActionReady(actor, 0) != 0) {
            actorTask = lbl_80309700[actor];
            callback = WORK(actorTask)->savedCallback;
            if (callback != 0) {
                actorTask->unk0 = callback;
                lbl_80309700[actor]->unk19[0] = 0;
                WORK(lbl_80309700[actor])->savedCallback = 0;
            }
        }
        break;
    }
}

s32 bTryAcquireActorResumeTarget(UnkTask *task) {
    UnkTask *actorTask;
    s16 actor;
    s32 target;

    actor = WORK(task)->actor;
    actorTask = lbl_80309700[actor];
    if (WORK(actorTask)->savedCallback != 0) {
        actorTask->unk0 = bActorResumeSavedCallback;
        lbl_80309700[actor]->unk19[0] = 0;
        if (bPollActorActionReady(actor, 22) != 0) {
            if (actor <= 3) {
                RESET_CANDIDATES();
                bBuildActorDistanceSortedList(actor, lbl_80302C08, 2);
                target = lbl_80302C08[0].actor;
            } else {
                RESET_CANDIDATES();
                bBuildActorDistanceSortedList(actor, lbl_80302C08, 1);
                target = lbl_80302C08[0].actor;
            }
            lbl_80309730[actor].target = target;
            bSetActorIdleState(actor, 2);
        }
        return 1;
    }
    return 0;
}

s32 bTryResetActorActionTask(UnkTask *task) {
    s16 actor;

    actor = WORK(task)->actor;
    if ((u32)(lbl_8034733C - 5) <= 1 || lbl_8034733C == 3 || lbl_80347348 == 1) {
        lbl_80347374 &= ~(1 << actor);
        lbl_80309700[actor]->unk0 = (UnkTaskCallback)bTryAcquireActorResumeTarget;
        lbl_80309700[actor]->unk19[0] = 0;
        WORK(task)->state = 0;
        return 1;
    }
    return 0;
}

void bActorAcquireResumeTarget(UnkTask *task) {
    UnkTask *actorTask;
    s16 actor;
    s32 target;

    actor = WORK(task)->actor;
    actorTask = lbl_80309700[actor];
    if (WORK(actorTask)->savedCallback != 0) {
        actorTask->unk0 = bActorResumeSavedCallback;
        lbl_80309700[actor]->unk19[0] = 0;
        if (bPollActorActionReady(actor, 22) != 0) {
            if (actor <= 3) {
                RESET_CANDIDATES();
                bBuildActorDistanceSortedList(actor, lbl_80302C08, 2);
                target = lbl_80302C08[0].actor;
            } else {
                RESET_CANDIDATES();
                bBuildActorDistanceSortedList(actor, lbl_80302C08, 1);
                target = lbl_80302C08[0].actor;
            }
            lbl_80309730[actor].target = target;
            bSetActorIdleState(actor, 2);
        }
    }
}

/* NON_MATCHING: bClearActorGridFootprint - pass 1: cached-bounds and draft-shaped do-while forms differ in registers and frame allocation; cached coordinates/bounds and byte-wrapped loop tests preserved. */
void bClearActorGridFootprint(s32 actor) {
    s32 row;
    s32 offset;
    s8 column;
    s8 height;
    s8 width;
    s8 x;
    bActorActionWork *work;

    width = lbl_80309DE4[actor]->width;
    height = lbl_80309DE4[actor]->height;
    work = WORK(lbl_80309700[actor]);
    x = work->position.x;
    offset = (s8)work->position.y * 11;
    row = 0;
    do {
        s32 start = x + offset;
        column = 0;
        do {
            lbl_80347354[start + column] = lbl_80347350[start + column];
            column++;
        } while (column < width);
        row++;
        offset += 11;
    } while ((s8)row < height);
}

/* NON_MATCHING: bPlanActorStepAway - pass 1: two typed coordinate/call forms retain different register allocation and signed-byte scheduling; all direction/fallback paths, grid reloads and position restoration reviewed. */
void bPlanActorStepAway(bActorActionWork *work, s32 candidateFlags) {
    bGridPosition savedPosition;
    s16 actor;
    u8 *occupancyGrid;
    s32 previousSeparationScore;
    s32 negativeYSign;
    s32 negativeXSign;
    s32 diagonalYSign;
    s32 diagonalXSign;
    s8 awayDeltaY;
    s8 positiveDiagonalX;
    s8 positiveXNegativeY;
    s8 negativeXPositiveY;
    s8 negativeDiagonalY;
    s8 positiveX;
    s8 positiveDiagonalY;
    s8 positiveXNegativeYRow;
    s8 negativeX;
    s8 negativeXPositiveYRow;
    s8 negativeDiagonalX;
    s8 awayDeltaX;
    u8 destinationY;
    u8 destinationX;
    bActorActionWork *nearestWork;

    actor = work->actor;
    RESET_CANDIDATES();
    bBuildActorDistanceSortedList(actor, lbl_80302C08, candidateFlags);
    savedPosition = work->position;
    previousSeparationScore = lbl_80302C08[0].separationScore;
    if ((s8) lbl_80302C08[0].actor == -1) {
        work->path[0].x = 0U;
        work->path[0].y = 0U;
        return;
    }
    destinationX = savedPosition.x;
    occupancyGrid = lbl_80347354;
    destinationY = savedPosition.y;
    nearestWork = WORK(lbl_80309700[lbl_80302C08[0].actor]);
    awayDeltaX = (s8) destinationX - nearestWork->position.x;
    awayDeltaY = (s8) savedPosition.y - nearestWork->position.y;
    if (awayDeltaX == 0) {
        if (awayDeltaY > 0) {
            if (bCanActorTraverseGridAt(destinationX, (s8) ((s8) savedPosition.y + 1), occupancyGrid, actor) != 0) {
                destinationY += 1;
            } else if ((s8) destinationX > 5) {
                if (bCanActorTraverseGridAt((s8) ((s8) destinationX - 1), destinationY, occupancyGrid, actor) != 0) {
                    destinationX -= 1;
                } else if (bCanActorTraverseGridAt((s8) ((s8) destinationX + 1), destinationY, occupancyGrid, actor) != 0) {
                    destinationX += 1;
                }
            } else if (bCanActorTraverseGridAt((s8) ((s8) destinationX + 1), destinationY, occupancyGrid, actor) != 0) {
                destinationX += 1;
            } else if (bCanActorTraverseGridAt((s8) ((s8) destinationX - 1), destinationY, occupancyGrid, actor) != 0) {
                destinationX -= 1;
            }
        } else if (bCanActorTraverseGridAt(destinationX, (s8) ((s8) savedPosition.y - 1), occupancyGrid, actor) != 0) {
            destinationY -= 1;
        } else if ((s8) destinationX > 5) {
            if (bCanActorTraverseGridAt((s8) ((s8) destinationX - 1), destinationY, occupancyGrid, actor) != 0) {
                destinationX -= 1;
            } else if (bCanActorTraverseGridAt((s8) ((s8) destinationX + 1), destinationY, lbl_80347354, actor) != 0) {
                destinationX += 1;
            }
        } else if (bCanActorTraverseGridAt((s8) ((s8) destinationX + 1), destinationY, lbl_80347354, actor) != 0) {
            destinationX += 1;
        } else if (bCanActorTraverseGridAt((s8) ((s8) destinationX - 1), destinationY, lbl_80347354, actor) != 0) {
            destinationX -= 1;
        }
    }
    if (awayDeltaX > 0) {
        if (awayDeltaY == 0) {
            positiveX = (s8) destinationX + 1;
            if (bCanActorTraverseGridAt(positiveX, destinationY, lbl_80347354, actor) != 0) {
                destinationX += 1;
            } else if ((s8)destinationY > 5) {
                if (bCanActorTraverseGridAt(positiveX, (s8) (destinationY - 1), lbl_80347354, actor) != 0) {
                    destinationX += 1;
                    destinationY -= 1;
                } else if (bCanActorTraverseGridAt(positiveX, (s8) (destinationY + 1), occupancyGrid, actor) != 0) {
                    destinationX += 1;
                    destinationY += 1;
                }
            } else if (bCanActorTraverseGridAt(positiveX, (s8) (destinationY + 1), occupancyGrid, actor) != 0) {
                destinationX += 1;
                destinationY += 1;
            } else if (bCanActorTraverseGridAt(positiveX, (s8) (destinationY - 1), occupancyGrid, actor) != 0) {
                destinationX += 1;
                destinationY -= 1;
            }
        }
        if (awayDeltaY > 0) {
            positiveDiagonalX = (s8) destinationX + 1;
            positiveDiagonalY = destinationY + 1;
            if (bCanActorTraverseGridAt(positiveDiagonalX, positiveDiagonalY, occupancyGrid, actor) != 0) {
                destinationX += 1;
                destinationY += 1;
            } else if (awayDeltaX > awayDeltaY) {
                if (bCanActorTraverseGridAt(positiveDiagonalX, destinationY, occupancyGrid, actor) != 0) {
                    destinationX += 1;
                } else if (bCanActorTraverseGridAt(destinationX, positiveDiagonalY, occupancyGrid, actor) != 0) {
                    destinationY += 1;
                }
            } else if (bCanActorTraverseGridAt(destinationX, positiveDiagonalY, occupancyGrid, actor) != 0) {
                destinationY += 1;
            } else if (bCanActorTraverseGridAt(positiveDiagonalX, destinationY, occupancyGrid, actor) != 0) {
                destinationX += 1;
            }
        }
        if (awayDeltaY < 0) {
            positiveXNegativeY = (s8) destinationX + 1;
            positiveXNegativeYRow = destinationY - 1;
            if (bCanActorTraverseGridAt(positiveXNegativeY, positiveXNegativeYRow, occupancyGrid, actor) != 0) {
                destinationX += 1;
                destinationY -= 1;
            } else {
                negativeYSign = awayDeltaY >> 0x1F;
                if (awayDeltaX > (s32) ((negativeYSign ^ awayDeltaY) - negativeYSign)) {
                    if (bCanActorTraverseGridAt(positiveXNegativeY, destinationY, occupancyGrid, actor) != 0) {
                        destinationX += 1;
                    } else if (bCanActorTraverseGridAt(destinationX, positiveXNegativeYRow, occupancyGrid, actor) != 0) {
                        destinationY -= 1;
                    }
                } else if (bCanActorTraverseGridAt(destinationX, positiveXNegativeYRow, occupancyGrid, actor) != 0) {
                    destinationY -= 1;
                } else if (bCanActorTraverseGridAt(positiveXNegativeY, destinationY, occupancyGrid, actor) != 0) {
                    destinationX += 1;
                }
            }
        }
    }
    if (awayDeltaX < 0) {
        if (awayDeltaY == 0) {
            negativeX = (s8) destinationX - 1;
            if (bCanActorTraverseGridAt(negativeX, destinationY, occupancyGrid, actor) != 0) {
                destinationX -= 1;
            } else if ((s8)destinationY > 5) {
                if (bCanActorTraverseGridAt(negativeX, (s8) (destinationY - 1), occupancyGrid, actor) != 0) {
                    destinationX -= 1;
                    destinationY -= 1;
                } else if (bCanActorTraverseGridAt(negativeX, (s8) (destinationY + 1), occupancyGrid, actor) != 0) {
                    destinationX -= 1;
                    destinationY += 1;
                }
            } else if (bCanActorTraverseGridAt(negativeX, (s8) (destinationY + 1), occupancyGrid, actor) != 0) {
                destinationX -= 1;
                destinationY += 1;
            } else if (bCanActorTraverseGridAt(negativeX, (s8) (destinationY - 1), occupancyGrid, actor) != 0) {
                destinationX -= 1;
                destinationY -= 1;
            }
        }
        if (awayDeltaY > 0) {
            negativeXPositiveY = (s8) destinationX - 1;
            negativeXPositiveYRow = destinationY + 1;
            if (bCanActorTraverseGridAt(negativeXPositiveY, negativeXPositiveYRow, occupancyGrid, actor) != 0) {
                destinationX -= 1;
                destinationY += 1;
            } else {
                negativeXSign = awayDeltaX >> 0x1F;
                if ((s32) ((negativeXSign ^ awayDeltaX) - negativeXSign) > awayDeltaY) {
                    if (bCanActorTraverseGridAt(negativeXPositiveY, destinationY, occupancyGrid, actor) != 0) {
                        destinationX -= 1;
                    } else if (bCanActorTraverseGridAt(destinationX, negativeXPositiveYRow, occupancyGrid, actor) != 0) {
                        destinationY += 1;
                    }
                } else if (bCanActorTraverseGridAt(destinationX, negativeXPositiveYRow, occupancyGrid, actor) != 0) {
                    destinationY += 1;
                } else if (bCanActorTraverseGridAt(negativeXPositiveY, destinationY, occupancyGrid, actor) != 0) {
                    destinationX -= 1;
                }
            }
        }
        if (awayDeltaY < 0) {
            negativeDiagonalX = (s8) destinationX - 1;
            negativeDiagonalY = destinationY - 1;
            if (bCanActorTraverseGridAt(negativeDiagonalX, negativeDiagonalY, occupancyGrid, actor) != 0) {
                destinationX -= 1;
                destinationY -= 1;
            } else {
                diagonalXSign = awayDeltaX >> 0x1F;
                diagonalYSign = awayDeltaY >> 0x1F;
                if ((s32) ((diagonalXSign ^ awayDeltaX) - diagonalXSign) > (s32) ((diagonalYSign ^ awayDeltaY) - diagonalYSign)) {
                    if (bCanActorTraverseGridAt(negativeDiagonalX, destinationY, occupancyGrid, actor) != 0) {
                        destinationX -= 1;
                    } else if (bCanActorTraverseGridAt(destinationX, negativeDiagonalY, occupancyGrid, actor) != 0) {
                        destinationY -= 1;
                    }
                } else if (bCanActorTraverseGridAt(destinationX, negativeDiagonalY, occupancyGrid, actor) != 0) {
                    destinationY -= 1;
                } else if (bCanActorTraverseGridAt(negativeDiagonalX, destinationY, occupancyGrid, actor) != 0) {
                    destinationX -= 1;
                }
            }
        }
    }
    work->position.x = destinationX;
    work->position.y = destinationY;
    RESET_CANDIDATES();
    bBuildActorDistanceSortedList(actor, lbl_80302C08, candidateFlags);
    work->position.x = savedPosition.x;
    work->position.y = savedPosition.y;
    if (previousSeparationScore < (s32) lbl_80302C08[0].separationScore) {
        work->path[0].x = destinationX;
        work->path[0].y = destinationY;
        return;
    }
    work->path[0].x = 0U;
    work->path[0].y = 0U;
}
