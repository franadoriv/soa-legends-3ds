#ifndef GAME_FIELD_MAP_SCENE_AND_MENU_MODELS_H
#define GAME_FIELD_MAP_SCENE_AND_MENU_MODELS_H

#include "types.h"
#include "game/task.h"

typedef struct statusMenuModelSlots { char *fileNames[32]; } statusMenuModelSlots;
typedef struct statusMenuTextureList statusMenuTextureList;
typedef struct statusMenuModelRecordView {
    u8 pad00[0x20];
    statusMenuTextureList *textureList;
} statusMenuModelRecordView;
typedef struct statusMenuModelFileView {
    u8 pad00[4];
    statusMenuModelRecordView *records;
} statusMenuModelFileView;
typedef struct statusMenuPreviewActorView {
    u8 pad00[0x1CC];
    statusMenuModelFileView *modelFile;
} statusMenuPreviewActorView;

s32 mapIsSkyTravelScene(void);
void mapRequestSkyMapWarpAtPosition(f32 x, f32 y, f32 z);
s32 statusMenuPollModelSlot(s32 slotIndex);
void statusMenuReleaseModelSlot(s32 slotIndex);
s32 statusMenuRequestModelSlot(const char *fileName, s8 slotIndex);
void statusMenuRequestModelSlotTaskStop(void);
void statusMenuCreateModelSlotTask(void);
void statusMenuModelSlotTask(UnkTask *task);

#endif
