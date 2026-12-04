#include "game/field/map_scene_and_menu_models.h"
#include "game/memory.h"

extern struct { s32 previous, area; u8 suffix; } lbl_80311AC0;
extern struct { f32 x, y, z; } lbl_8030A2E8;
extern struct { u32 x, y, z; } lbl_8030A2DC;
extern s32 lbl_803473B8;
extern const char lbl_802B1448[];
extern UnkTask *lbl_80346D70, *lbl_803475A8;
extern void mapRequestWarpSavingPlayerPose(const char *);
extern s32 mapIsModelFileLoaded(const char *);
extern void mapUnloadModelFile(const char *);
extern void *mapRequestModelFile(const char *);
extern statusMenuPreviewActorView *taskGetWorkById(u16);
extern s32 texLoadTexList(statusMenuTextureList *);
extern s32 texListRelease(statusMenuTextureList *, s32);
extern u32 strlen(const char *);
extern char *strcpy(char *, const char *);

#define SLOTS ((statusMenuModelSlots *) lbl_80346D70->unk24)

/* NON_MATCHING: mapIsSkyTravelScene - pass 1: repeated scene-address load scheduling. */
s32 mapIsSkyTravelScene(void)
{
    if (lbl_80311AC0.area == 0x63 ||
        (lbl_80311AC0.area == 0x7A && lbl_80311AC0.suffix == 0x61) ||
        (lbl_80311AC0.area == 0x7D && lbl_80311AC0.suffix == 0x61) ||
        (lbl_80311AC0.area == 0x7D && lbl_80311AC0.suffix == 0x62) ||
        (lbl_80311AC0.area == 0x7D && lbl_80311AC0.suffix == 0x64) ||
        (lbl_80311AC0.area == 0x7F &&
         ((s8) lbl_80311AC0.suffix == 0x61 || (s8) lbl_80311AC0.suffix == 0x62))) {
        return 1;
    }
    return 0;
}

void mapRequestSkyMapWarpAtPosition(f32 x, f32 y, f32 z)
{
    mapRequestWarpSavingPlayerPose(lbl_802B1448);
    lbl_8030A2E8.x = x;
    lbl_8030A2DC.x = 0;
    lbl_8030A2E8.y = y;
    lbl_8030A2E8.z = z;
    lbl_8030A2DC.y = 0;
    lbl_8030A2DC.z = 0;
    lbl_803473B8 = 1;
}

s32 statusMenuPollModelSlot(s32 slotIndex)
{
    statusMenuPreviewActorView *previewActor;
    if (SLOTS->fileNames[slotIndex] != 0) {
        if (mapIsModelFileLoaded(SLOTS->fileNames[slotIndex]) == 1) {
            previewActor = taskGetWorkById(0x752F);
            if (previewActor != 0) texLoadTexList(previewActor->modelFile->records->textureList);
            return slotIndex;
        }
        return -1;
    }
    return slotIndex;
}

void statusMenuReleaseModelSlot(s32 slotIndex)
{
    statusMenuPreviewActorView *previewActor;
    if (SLOTS->fileNames[slotIndex] != 0) {
        previewActor = taskGetWorkById(0x752F);
        if (previewActor != 0) texListRelease(previewActor->modelFile->records->textureList, 0);
        mapUnloadModelFile(SLOTS->fileNames[slotIndex]);
        memFree(SLOTS->fileNames[slotIndex]);
        SLOTS->fileNames[slotIndex] = 0;
    }
}

s32 statusMenuRequestModelSlot(const char *fileName, s8 slotIndex)
{
    if (SLOTS->fileNames[slotIndex] == 0) {
        SLOTS->fileNames[slotIndex] = fn_801E1C7C(strlen(fileName));
        strcpy(SLOTS->fileNames[slotIndex], fileName);
        mapRequestModelFile(fileName);
        return slotIndex;
    }
    return -1;
}

void statusMenuRequestModelSlotTaskStop(void)
{
    lbl_80346D70->unk19[0] = 2;
}

void statusMenuCreateModelSlotTask(void)
{
    s32 slotIndex;
    lbl_80346D70 = taskCreateAfterCurrent(lbl_803475A8, statusMenuModelSlotTask);
    lbl_80346D70->unk24 = fn_801E1C7C(0x80);
    for (slotIndex = 0; slotIndex < 32; slotIndex++) SLOTS->fileNames[slotIndex] = 0;
}

/* NON_MATCHING: statusMenuModelSlotTask - pass 1: cleanup loop and duplicated null branch layout. */
void statusMenuModelSlotTask(UnkTask *task)
{
    s32 slotIndex;
    statusMenuPreviewActorView *previewActor;
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (task == 0) task->unk19[0] = 2;
        break;
    case 2:
        for (slotIndex = 0; slotIndex < 32; slotIndex++) {
            if (SLOTS->fileNames[slotIndex] != 0) {
                previewActor = taskGetWorkById(0x752F);
                if (previewActor != 0) texListRelease(previewActor->modelFile->records->textureList, 0);
                mapUnloadModelFile(SLOTS->fileNames[slotIndex]);
                memFree(SLOTS->fileNames[slotIndex]);
                SLOTS->fileNames[slotIndex] = 0;
            }
        }
        task->unk19[0] = 0xFF;
        break;
    case 0xFF:
        task->unk18 |= 0x40;
        break;
    }
}
