#include "game/battle/b_actor_random_placement.h"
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



/* NON_MATCHING: bPlaceActorRandomlyOnGrid - pass 1: Signed dimension caching, column-pointer strength reduction and register allocation differ; all terrain and retry paths reviewed against the full assembly. */
void bPlaceActorRandomlyOnGrid(s32 actorSlot)
{
    bPlacementActorView *definition = lbl_80309DE4[actorSlot];
    u8 width = definition->width;
    u8 height = definition->height;
    s32 terrain = definition->terrainFlags & 0xC;
    s8 signedWidth = width;
    s8 signedHeight = height;
    s8 x, y, dx, dy;
    s32 available;
    u8 *column;
    u8 cell;

    do {
        x = rand() % 10 + 1;
        y = rand() % 10 + 1;
        available = 1;
        dx = 0;
        do {
            column = lbl_80347354 + x + dx;
            dy = 0;
            do {
                if (terrain == 4) {
                    if ((s8)column[(y + dy) * 11] != 0) {
                        available = 0;
                        break;
                    }
                } else if (terrain == 8) {
                    if ((s8)column[(y + dy) * 11] != 0x7C) {
                        available = 0;
                        break;
                    }
                } else if (terrain == 12) {
                    cell = column[(y + dy) * 11];
                    if ((s8)cell != 0 && (s8)cell != 0x7C) {
                        available = 0;
                        break;
                    }
                } else if ((s8)column[(y + dy) * 11] != 0) {
                    available = 0;
                    break;
                }
                dy++;
            } while (dy < signedHeight);
            dx++;
        } while (dx < signedWidth);
    } while (available != 1);

    dx = 0;
    do {
        dy = 0;
        do {
            lbl_80347354[(y + dy) * 11 + x + dx] = actorSlot + 0x50;
            dy++;
        } while (dy < (s8)height);
        dx++;
    } while (dx < (s8)width);
    lbl_803097F0.entries[actorSlot].x = x;
    lbl_803097F0.entries[actorSlot].y = y;
}
