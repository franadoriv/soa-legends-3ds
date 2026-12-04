#include "game/battle/b_encounter_actors.h"
#include "game/memory.h"

extern bPlacementActorStatsView *lbl_80309DE4[12];
extern bEncounterPositionTableView lbl_803097F0;
extern bPartyActionSelectionView lbl_80309174[12];
extern bPartyActionPlaybackView lbl_80309730[12];
extern UnkTask *lbl_80309700[12];
extern bPlacementTerrainMapView lbl_80309E5C;
extern bConsumableItemActionView lbl_802C7C34[];
extern bEncounterPlacementRosterView *lbl_80347384;
extern bPartyActionSpiritView *lbl_80347390;
extern u8 *lbl_80347350, *lbl_80347354;
extern u8 lbl_80347340;
extern s32 lbl_80347344;

extern s32 rand(void);
extern void *fn_802AC710(void *, const void *, u32);
extern void bRollEncounterInitiative(void);
extern void bUpdateLowHpFlag(s16);
extern void bSetActorIdleState(s16, s32);
extern void bChangeActorActionState(s16, s32);
extern s32 bPollActorActionReady(s16, s32);
extern s32 bTryDispatchActorAction(s16, s8);
extern s32 bIsPresentationWorkIdle(void);
extern s32 battleIsSlotActive(s8);
extern void battleConsumeItem(s16);
extern void bApplyActorCommand(s16, s16, s16);
extern void bPartyActorAcquireResumeTarget(UnkTask *);


/* NON_MATCHING: bPlaceEncounterActorsOnGrid - pass 1: Typed position-array addressing, retry branch layout and register allocation differ; full assembly reviewed including restart after 51 failed placements and every direction mode. */
void bPlaceEncounterActorsOnGrid(void)
{
    bPlacementActorStatsView **actorDefinitions;
    bPlacementActorStatsView *definition;
    bEncounterActorPosition *position;
    bEncounterSlotPlacement *placement;
    s32 actorSlot, failedPlacements, footprintAvailable;
    s32 slotIndex;
    s16 terrainClass;
    u8 width, height, terrainCell;
    s8 x, y, columnOffset, rowOffset;
    u8 *gridColumn;

restart:
    failedPlacements = 0;
    actorDefinitions = lbl_80309DE4;
    position = lbl_803097F0.entries;
    for (actorSlot = 0; actorSlot < 12; actorSlot++, actorDefinitions++, position++) {
        definition = *actorDefinitions;
        if (definition != 0) {
            placement = &lbl_80347384->entries[actorSlot];
            if (placement->actor != 0xFF) {
                if (placement->x == -1) {
                    if (actorSlot < 4) {
                        width = 1;
                        height = 1;
                        do {
                            x = rand() % 10 + 1;
                            y = rand() % 5 + 6;
                        } while ((s8)lbl_80347354[y * 11 + x] != 0);
                    } else {
                        width = definition->width;
                        height = definition->height;
                        terrainClass = definition->terrainFlags & 0xC;
                        do {
                            x = rand() % 10 + 1;
                            y = rand() % 5 + 1;
                            footprintAvailable = 1;
                            columnOffset = 0;
                            do {
                                gridColumn = lbl_80347354 + x + columnOffset;
                                rowOffset = 0;
                                do {
                                    if (terrainClass == 4 || terrainClass == 0) {
                                        if ((s8)gridColumn[(y + rowOffset) * 11] != 0) {
                                            footprintAvailable = 0;
                                            break;
                                        }
                                    } else if (terrainClass == 8) {
                                        if ((s8)gridColumn[(y + rowOffset) * 11] != 0x7C) {
                                            footprintAvailable = 0;
                                            break;
                                        }
                                    } else if (terrainClass == 12) {
                                        terrainCell = gridColumn[(y + rowOffset) * 11];
                                        if ((s8)terrainCell != 0 && (s8)terrainCell != 0x7C) {
                                            footprintAvailable = 0;
                                            break;
                                        }
                                    }
                                    rowOffset++;
                                } while (rowOffset < (s8)height);
                                columnOffset++;
                            } while (columnOffset < (s8)width);
                            if (footprintAvailable != 1 && ++failedPlacements > 50) {
                                bBuildBorderedTerrainGrid();
                                for (slotIndex = 0; slotIndex < 12; slotIndex++) {
                                    lbl_80347384->entries[slotIndex].x = -1;
                                }
                                goto restart;
                            }
                        } while (footprintAvailable != 1);
                    }
                    placement->x = x;
                    placement->y = y;
                } else {
                    x = placement->x;
                    y = placement->y;
                    width = definition->width;
                    height = definition->height;
                }
                columnOffset = 0;
                do {
                    rowOffset = 0;
                    do {
                        lbl_80347354[(y + rowOffset) * 11 + x + columnOffset] = actorSlot + 0x50;
                        rowOffset++;
                    } while (rowOffset < (s8)height);
                    columnOffset++;
                } while (columnOffset < (s8)width);
                position->x = x;
                position->y = y;
            }
        }
    }
    position = lbl_803097F0.entries;
    switch (lbl_80347344) {
    case 0:
        for (slotIndex = 0; slotIndex <= 11; slotIndex++, position++) {
            if (battleIsSlotActive((s8)slotIndex) != 0) {
                position->flags = 0;
            }
        }
        break;
    case 2:
        for (slotIndex = 0; slotIndex <= 11; slotIndex++, position++) {
            if (battleIsSlotActive((s8)slotIndex) != 0) {
                position->flags = 0x8000;
            }
        }
        break;
    case 1:
    default:
        for (slotIndex = 0; slotIndex <= 3; slotIndex++, position++) {
            if (battleIsSlotActive((s8)slotIndex) != 0) {
                position->flags = 0x8000;
            }
        }
        position = &lbl_803097F0.entries[4];
        for (slotIndex = 4; slotIndex <= 11; slotIndex++, position++) {
            if (battleIsSlotActive((s8)slotIndex) != 0) {
                position->flags = 0;
            }
        }
        break;
    }
}

void bSetupEncounterActorTasks(void)
{
    s16 actorSlot;

    lbl_80347354 = 0;
    lbl_80347350 = 0;
    bBuildBorderedTerrainGrid();
    bRollEncounterInitiative();
    bPlaceEncounterActorsOnGrid();
    actorSlot = 0;
    do {
        bCreateActorTaskAtGridPosition(actorSlot);
        actorSlot++;
    } while (actorSlot < 12);
    lbl_80347340 = 1;
}

/* NON_MATCHING: bPartyActorUseItem - pass 1: Action/randomConsumptionFlag pointer lifetimes and switch registers differ after two typed dispatch attempts; signed chance, all states and callback transitions reviewed against the full assembly. */
void bPartyActorUseItem(UnkTask *task)
{
    bPartyActionTaskWorkView *work = task->unk24;
    s16 actorSlot = work->actor;
    s32 target = (s8)lbl_80309174[actorSlot].target;
    s32 itemIndex = lbl_80309174[actorSlot].action - 240;
    u8 *randomConsumptionFlag;
    bConsumableItemActionView *itemDefinition;
    bPartyActionPlaybackView *command;

    switch (task->unk19[0]) {
    case 0:
        if (bPollActorActionReady(actorSlot, 22) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 1;
            if (itemIndex != -1) {
                randomConsumptionFlag = &lbl_80309174[actorSlot].itemConsumedRandomly;
                *randomConsumptionFlag = 0;
                itemDefinition = &lbl_802C7C34[itemIndex];
                if ((s8)itemDefinition->chance > rand() % 100) {
                    battleConsumeItem((s16)(itemIndex + 240));
                    *randomConsumptionFlag = 1;
                    if ((s32)itemDefinition->chance == 100) {
                        *randomConsumptionFlag = 0;
                    }
                }
            }
        }
        break;
    case 1:
        if (bPollActorActionReady(actorSlot, 0) != 0 && bTryDispatchActorAction(actorSlot, target) != 0) {
            bChangeActorActionState(actorSlot, 13);
            command = &lbl_80309730[actorSlot];
            command->target = target;
            command->action = itemIndex;
            task->unk19[0] = 11;
        }
        break;
    case 11:
        if (bPollActorActionReady(actorSlot, 13) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 13;
        }
        break;
    case 13:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            itemDefinition = &lbl_802C7C34[itemIndex];
            if (actorSlot == target || itemDefinition->targetMode == 2) {
                if (bIsPresentationWorkIdle() != 1) {
                    break;
                }
            }
            bUpdateLowHpFlag(actorSlot);
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 12;
        }
        break;
    case 12:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            work->flags |= 1;
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}

/* NON_MATCHING: bPartyActorRunCrewSpecial - pass 2: Task/work/target registers still differ after the timed permuter and three manual probes; actorSlot conversion preserves the signed call argument, and all states were reviewed against assembly. */
void bPartyActorRunCrewSpecial(UnkTask *task)
{
    bPartyActionTaskWorkView *work = task->unk24;
    s16 actorSlot = work->actor;
    s32 target = (s8)lbl_80309174[actorSlot].target;
    s16 savedEffectAmount;
    bPartyActionPlaybackView *command;

    switch (task->unk19[0]) {
    case 0:
        if (bPollActorActionReady(actorSlot, 22) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 1;
        }
        break;
    case 1:
        if (bPollActorActionReady(0, 0) != 0 && bTryDispatchActorAction(actorSlot, target) != 0) {
            savedEffectAmount = work->pendingEffectAmount;
            work->pendingEffectAmount = lbl_80347390->currentSpirit;
            lbl_80309174[actorSlot].reservedCost = 0;
            bApplyActorCommand(actorSlot, 0, 100);
            work->pendingEffectAmount = savedEffectAmount;
            bChangeActorActionState(actorSlot, 12);
            command = &lbl_80309730[actorSlot];
            command->target = target;
            command->action = 60;
            task->unk19[0] = 11;
        }
        break;
    case 11:
        if (bPollActorActionReady((u32)actorSlot, 21) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 12;
        }
        break;
    case 12:
        if (bPollActorActionReady(actorSlot, 22) != 0 && bIsPresentationWorkIdle() == 1) {
            work->flags |= 1;
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}
