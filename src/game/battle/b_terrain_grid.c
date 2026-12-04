#include "game/battle/b_terrain_grid.h"
#include "game/memory.h"

extern bPlacementActorView *lbl_80309DE4[12];
extern bPlacementTableView lbl_803097F0;
extern bPlacementActionView lbl_80309174[12];
extern bPlacementCommandStateView lbl_80309730[12];
extern UnkTask *lbl_80309700[12];
extern bPlacementMapView lbl_80309E5C;
extern bItemUseDefinitionView lbl_802C7C34[];
extern bFormationRosterView *lbl_80347384;
extern bActorPlacementState *lbl_80347390;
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



void bBuildBorderedTerrainGrid(void)
{
    u8 *terrain;
    u8 *destination;
    s16 row, col, topCol, borderRow, bottomCol;
    u8 *borderCell;
    /* Source and destination cursors for the current row. */
    u8 *rowCells[2];

    if (lbl_80347354 == 0) {
        lbl_80347354 = fn_801E1C7C(121);
    }
    destination = lbl_80347354;
    terrain = lbl_80309E5C.terrain;
    for (row = 0; row < 9; row++) {
        rowCells[0] = terrain;
        rowCells[1] = destination;
        for (col = 0; col < 9; col++) {
            switch (*rowCells[0]) {
            case 1:
                rowCells[1][12] = 0x7D;
                break;
            case 2:
            case 4:
                rowCells[1][12] = 0x7C;
                break;
            case 3:
            default:
                rowCells[1][12] = 0;
                break;
            }
            rowCells[0]++;
            rowCells[1]++;
        }
        terrain += 9;
        destination += 11;
    }
    borderCell = lbl_80347354;
    for (topCol = 0; topCol < 11; topCol++) {
        *borderCell++ = 0x7F;
    }
    for (borderRow = 0; borderRow < 9; borderRow++) {
        borderCell[0] = 0x7F;
        borderCell[10] = 0x7F;
        borderCell += 11;
    }
    for (bottomCol = 0; bottomCol < 11; bottomCol++) {
        *borderCell++ = 0x7F;
    }
    if (lbl_80347350 == 0) {
        lbl_80347350 = fn_801E1C7C(121);
    }
    fn_802AC710(lbl_80347350, lbl_80347354, 121);
}
