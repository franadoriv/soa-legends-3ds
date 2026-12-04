#ifndef GAME_FIELD_FLD_SCENERY_H
#define GAME_FIELD_FLD_SCENERY_H

#include "game/task.h"

/* [V] Offsets, widths, table strides and 0x2C0-byte task records are checked
 * against 800C6890-800C8D90. [I] Historical declarations remain unknown. */
typedef struct fldVec3 { f32 x, y, z; } fldVec3;
typedef struct fldCellCoordinates { s32 x, y, z; } fldCellCoordinates;
typedef struct fldMldValueList {
    s32 count;
    u32 values[1];
} fldMldValueList;
typedef struct fldMldModelBlock { void *model; } fldMldModelBlock;
typedef struct fldMldModelList {
    s32 count;
    fldMldModelBlock *values[1];
} fldMldModelList;
typedef struct fldMldRecord {
    u8 unk0[0x10];
    fldMldValueList *parameters;
    fldMldModelList *models;
    u32 unk18;
    fldMldValueList *motions;
} fldMldRecord;
typedef struct fldMldFile { u32 count; } fldMldFile;
typedef struct fldSceneryWork {
    u8 unk0[8];
    s32 unk8;
    f32 unkC, unk10;
    u32 unk14, unk18;
    f32 unk1C;
    u8 unk20[0xC];
    s32 unk2C;
    u8 unk30[8];
    fldVec3 position;
    s32 unk44;
    u32 unk48, unk4C;
    fldVec3 scale;
    u8 unk5C[0x88];
    void *model, *motion, *secondaryMotion;
    u8 unkF0[0x10];
    void *textureList;
    fldVec3 referencePosition;
    u8 unk110[0x58];
    s16 unk168;
    u8 cellX, cellZ;
    u16 unk16C;
    s16 unk16E;
    u8 unk170[6];
    u16 drawMode;
    u8 unk178[8];
    s32 unk180;
    u8 unk184[0x44];
    fldMldRecord *modelData;
    u8 unk1CC[0x20];
    u8 textureListLoaded;
    u8 unk1ED[0x5F];
    f32 scrollRemainderX, scrollRemainderZ;
    u8 unk254[8];
    fldMldFile *cellFile;
    s32 *cellUnloadFlag;
    u8 unk264[0x1C];
} fldSceneryWork;
typedef struct fldCellObjectTask {
    UnkTask task;
    fldSceneryWork work;
} fldCellObjectTask;
typedef struct fldCellStreamWork {
    u8 previousState, unk1[3];
    fldCellCoordinates coordinates;
    fldMldFile *file;
    void *loadRequest;
    fldCellObjectTask *objects;
    s32 unloadRequested;
    u32 nextObjectIndex;
} fldCellStreamWork;
typedef struct fldCellLoadRequest { u32 unk0; void *data; } fldCellLoadRequest;

void fldKaminariFlashTask(UnkTask *task);
void fldKaminari(UnkTask *task);
void fldAster(UnkTask *task);
void fldMoon(UnkTask *task);
void fldWall(UnkTask *task);
void fldbaseIsland(UnkTask *task);
void fldCloudScroll2(UnkTask *task);
void fldCloudScroll(UnkTask *task);
void fldCloud(UnkTask *task);
void fldSky(UnkTask *task);
void NoPutfldIsland(UnkTask *task);
void fldStorm2(UnkTask *task);
void fldGoscript(UnkTask *task);
void fldIsland(UnkTask *task);
s32 fldHasEntryPreloads(void);
s32 fldPollEntryPreloads(void);
void fldLoadFieldTileFiles(void);
void fldPrepareCellMldLoad(s32 result, fldCellLoadRequest *request);
void fldCellStreamTask(UnkTask *task);
s32 fldUpdateCellObjectTasks(fldCellStreamWork *work, s32 ordered);
s32 fldInitCellObjectTasksBatch(UnkTask *task, u32 count);
void fldClearCellTaskTable(void);
void stage0099(UnkTask *task);
s8 fldClassifyRelativeCell(fldVec3 *position, fldCellCoordinates *grid);

#endif
