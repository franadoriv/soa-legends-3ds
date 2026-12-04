#include "game/battle/b_actor_task_init.h"
#include "game/memory.h"
#include "game/battle/b_combat_status.h"

extern s16 lbl_80309DCC[12];
extern UnkTask *lbl_80309700[12];
extern UnkTask *lbl_803475A8;
extern bPlacementActorView *lbl_80309DE4[12];
extern bPlacementTableView lbl_803097F0;
extern bPlacementActionView lbl_80309174[12];
extern bPlacementCommandStateView lbl_80309730[12];
extern const f32 lbl_80348AD8;
extern const f32 lbl_80348AC8;

/* The other units' headers declare incompatible partial views of these tables. */
extern void bActorAcquireResumeTarget(UnkTask *);
extern void bSetActorIdleState(s32, s32);

/* ORIGINAL_BUG: bCreateActorTaskAtGridPosition - an actor width or height outside 1..3 leaves worldX (f31) or worldY (f30) unassigned before its position store. */
/* NON_MATCHING: bCreateActorTaskAtGridPosition - two forms retain different coordinate registers, an argument extension and a compiler-generated conversion-bias relocation; all creation and dimension paths reviewed. */
void bCreateActorTaskAtGridPosition(s16 actorSlot)
{
    UnkTask *actorTask;
    bPlacementActorWork *actorWork;
    bPlacementActorView *actorData;
    bPlacementActionView *actionPlan;
    s16 actorId;
    u8 gridWidth, gridHeight;
    u8 gridX, gridY;
    f32 worldX, worldY;

    actorId = lbl_80309DCC[actorSlot];
    lbl_80309700[actorSlot] = 0;
    if (actorId != -1) {
        actorTask = taskCreateAfterCurrent(lbl_803475A8, bActorAcquireResumeTarget);
        lbl_80309700[actorSlot] = actorTask;
        actorWork = fn_801E1A74(0xD4, 1);
        actorTask->unk24 = actorWork;
        actorWork->actor = actorSlot;
        actorWork->definition = lbl_80309DE4[actorSlot];
        actorWork->resource = actorId;
        ((bPlacementActorWork *)lbl_80309700[actorSlot]->unk24)->savedCallback = 0;
        actorData = actorWork->definition;
        gridX = lbl_803097F0.entries[actorSlot].x;
        gridWidth = actorData->width;
        gridHeight = actorData->height;
        gridY = lbl_803097F0.entries[actorSlot].y;
        switch ((s8)gridWidth) {
        case 1:
            worldX = (f32)((s8)gridX * 15 - 75);
            break;
        case 2:
            worldX = (f32)((s8)gridX * 15 - 75);
            worldX += lbl_80348AD8;
            break;
        case 3:
            worldX = (f32)((s8)gridX * 15 - 75);
            worldX += lbl_80348AC8;
            break;
        }
        switch ((s8)gridHeight) {
        case 1:
            worldY = (f32)((s8)gridY * 15 - 75);
            break;
        case 2:
            worldY = (f32)((s8)gridY * 15 - 75);
            worldY += lbl_80348AD8;
            break;
        case 3:
            worldY = (f32)((s8)gridY * 15 - 75);
            worldY += lbl_80348AC8;
            break;
        }
        lbl_803097F0.entries[actorSlot].worldX = worldX;
        lbl_803097F0.entries[actorSlot].worldY = worldY;
        actorWork->x = gridX;
        actorWork->y = gridY;
        actorWork->unkE = 0;
        actorWork->unkF = 0;
        actionPlan = &lbl_80309174[actorSlot];
        actionPlan->unk10 = 0;
        actionPlan->unk14 = 0;
        actionPlan->unk16 = 0;
        actionPlan->unk18 = 0;
        actionPlan->unk1A = 0;
        actionPlan->unk1C[0] = 0;
        bUpdateLowHpFlag(actorSlot);
        bSetActorIdleState(actorSlot, 0);
        lbl_80309730[actorSlot].target = actorSlot;
    }
}
