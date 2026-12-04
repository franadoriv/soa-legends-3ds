#include "game/field/fld_scenery.h"
#include "game/memory.h"

extern void actorDrawStaticModel(fldSceneryWork *work);
extern void actorDrawMotion(fldSceneryWork *work);
extern void actorDrawBillboardNodeHierarchy(fldSceneryWork *work);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern void texLoadTexList(void *texture);
extern void texListRelease(void *texture, s32 mode);
extern UnkTask *fldCreateObjectTask(UnkTask *parent, UnkTaskCallback callback);
extern void memCopy(void *dst, void *src, u32 size);
extern void gfxPushClipZ(void);
extern void gfxPopClipZ(void);
extern void gfxSetClipZ(f32 a, f32 b);
extern void njClipZ(f32 a, f32 b);
extern void fn_8029CE6C(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f);
extern f32 njScalor2(fldVec3 *vector);
extern f32 fn_80291A5C(f32 value);
extern void lightStackPush(void);
extern void lightStackPop(void);
extern void lightSetRenderer1AmbientColor(f32 x, f32 y, f32 z);
extern void lightSetAmbientColor(f32 x, f32 y, f32 z);
extern f32 fn_80291888(f32 value);
extern void modelOffsetUv(void *model, s32 x, s32 z, s32 mode);
extern void drawSetAlphaReference(s32 value);
extern void drawResetAlphaReference(void);
extern void *memset(void *dst, s32 value, u32 size);
extern fldSceneryWork *lbl_80347450;
extern f32 lbl_80347560, lbl_80346788, lbl_8034678C;
typedef struct fldSceneryInputView { u32 unk0[2]; u32 unk8; } fldSceneryInputView;
extern fldSceneryInputView *lbl_80311A60[];
typedef struct fldSceneryCameraView { u8 unk0[0x94]; fldVec3 ambientColor; } fldSceneryCameraView;
extern fldSceneryCameraView lbl_8030E830;

typedef struct fldCellVariantKeyEntry { const char *key; s32 index; } fldCellVariantKeyEntry;
typedef struct fldCellFileStateTable {
    char names[6][7][16];
    u8 status[6][7];
    u8 padding[2];
} fldCellFileStateTable;
typedef struct fldCellTaskPointerTable {
    UnkTask *tasks[6][7];
    u32 padding;
} fldCellTaskPointerTable;

fldMldFile *fldCellPreloads[6][7];
fldCellFileStateTable fldCellFileState;
fldCellTaskPointerTable fldCellTaskTable;
s32 fldEntryFileRequestCount;
void *fldEntryFileRequests[2];
s32 fldCellPreloadsReady, fldCellPreloadMode, fldCellObjectCount;
__declspec(section ".sdata") fldVec3 fldGridFogRange;

const char fldCellVariantKey11[4] = "11";
const char fldCellVariantKey12[4] = "12";
const char fldCellVariantKey20[4] = "20";
const char fldCellVariantKey21[4] = "21";
const char fldCellVariantKey30[4] = "30";
const char fldCellVariantKey34[4] = "34";
const char fldCellVariantKey22[4] = "22";
const char fldCellVariantKey23[4] = "23";
const char fldCellVariantKey33[4] = "33";
const char fldCellVariantKey32[4] = "32";
const char fldCellVariantKey42[4] = "42";
const char fldCellVariantKey43[4] = "43";
const char fldCellVariantKey44[4] = "44";
const char fldCellVariantKey45[4] = "45";
const char fldCellVariantKey52[4] = "52";
const char fldCellVariantKey53[4] = "53";
const char fldCellVariantKey54[4] = "54";
const char fldCellVariantKey04[4] = "04";
const char fldCellVariantKey05[4] = "05";
const char fldCellVariantKey06[4] = "06";
const char fldCellVariantKey13[4] = "13";
const char fldCellVariantKey16[4] = "16";
const char fldCellVariantKey24[4] = "24";
const char fldCellVariantKey25[4] = "25";
const char fldCellVariantKey26[4] = "26";
const char fldCellVariantKey31[4] = "31";
const char fldCellVariantKey55[4] = "55";
fldCellVariantKeyEntry fldCellVariantKeys[] = {
    {fldCellVariantKey11,57}, {fldCellVariantKey12,58}, {fldCellVariantKey20,59}, {fldCellVariantKey21,60},
    {fldCellVariantKey30,61}, {fldCellVariantKey34,62}, {fldCellVariantKey22,45}, {fldCellVariantKey23,46},
    {fldCellVariantKey33,47}, {fldCellVariantKey32,7}, {fldCellVariantKey42,8}, {fldCellVariantKey43,9},
    {fldCellVariantKey44,10}, {fldCellVariantKey45,11}, {fldCellVariantKey52,12}, {fldCellVariantKey53,13},
    {fldCellVariantKey54,14}, {fldCellVariantKey04,67}, {fldCellVariantKey05,68}, {fldCellVariantKey06,69},
    {fldCellVariantKey13,70}, {fldCellVariantKey16,71}, {fldCellVariantKey24,72}, {fldCellVariantKey25,73},
    {fldCellVariantKey26,74}, {fldCellVariantKey31,75}, {fldCellVariantKey55,15}, {0,0}
};

/* [V] Four 13-sample tracks used by fldKaminariFlashTask. */
f32 fldKaminariFlashTracks[4][13] = {
    {100,100,100,87.5f,75,62.5f,50,37.5f,25,12.5f,12.5f,12.5f,0},
    {100,50,0,0,0,0,0,0,0,0,0,0,0},
    {0,100,50,0,0,0,0,0,0,0,0,0,0},
    {0,0,100,87.5f,75,62.5f,50,37.5f,25,12.5f,12.5f,12.5f,0}
};

void fldKaminariFlashTask(UnkTask *task)
{
    fldSceneryWork *work = task->unk24;
    f32 zero = 0.0f;
    s32 trackIndex;
    switch (task->unk19[0]) {
    case 0:
        for (trackIndex = 0; trackIndex < 4; trackIndex++) {
            if (fldKaminariFlashTracks[trackIndex][work->unk180 / 2] != zero) {
                work->model = work->modelData->models->values[work->unk168 * 4 + trackIndex]->model;
                work->unk1C = fldKaminariFlashTracks[trackIndex][work->unk180 / 2] / 100.0f - 1.0f;
                actorDrawStaticModel(work);
            }
        }
        if (++work->unk180 >= 24) {
            task->unk19[0] = 255;
        }
        break;
    case 254:
        break;
    case 255:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void fldKaminari(UnkTask *task)
{
    fldSceneryWork *work;
    fldSceneryWork *child;
    switch (task->unk19[0]) {
    case 0:
        work = task->unk24;
        texLoadTexList(work->textureList);
        task->unk19[0] = 1;
        break;
    case 1:
        if (lbl_80311A60[0]->unk8 & 0x400) {
            child = fldCreateObjectTask(task, fldKaminariFlashTask)->unk24;
            child->unk16E = 3;
            memCopy(&child->position, &lbl_80347450->position, 0x24);
            child->position.y = 200.0f;
            child->scale.y = 1.0f;
            child->scale.z = 1.0f;
            child->scale.x = 1.0f;
            work = task->unk24;
            child->textureList = work->textureList;
            work = task->unk24;
            child->modelData = work->modelData;
            work = task->unk24;
            child->unk168 = work->unk180++;
            work = task->unk24;
            if (work->unk180 > 2) {
                work->unk180 = 0;
            }
        }
        break;
    case 254:
        break;
    case 255:
        work = task->unk24;
        texListRelease(work->textureList, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

static inline void follow_grid(fldSceneryWork *work, fldCellCoordinates *grid)
{
    f32 x = (s32)((8400.0f - lbl_80347450->position.x) / 2400.0f);
    f32 z = (s32)((7200.0f - lbl_80347450->position.z) / 2400.0f);
    f32 offsetX = 8400.0f + (-(2400.0f * x) - 1200.0f);
    f32 offsetZ = 7200.0f + (-(2400.0f * z) - 1200.0f);
    work->position.x = (work->referencePosition.x + offsetX) - 2400.0f * grid->x;
    work->position.y = work->referencePosition.y;
    work->position.z = (work->referencePosition.z + offsetZ) - 2400.0f * grid->z;
}

void fldAster(UnkTask *task)
{
    fldCellCoordinates grid;
    fldSceneryWork *work = task->unk24;
    f32 x, z;
    s32 enabled = 1;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    x = (8400.0f + 2400.0f * -(f32)grid.x) - 1200.0f;
    z = (7200.0f + 2400.0f * -(f32)grid.z) - 1200.0f;
    if (lbl_80347450 != 0) {
        fldClassifyRelativeCell(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80347560, -1200.0f);
    switch (task->unk19[0]) {
    case 0:
        if (*work->cellUnloadFlag != 1) {
            if (work->textureList != 0) {
                work->textureListLoaded = 1;
                texLoadTexList(work->textureList);
            } else {
                work->textureListLoaded = 0;
            }
            work->unkC = -1100.0f;
            work->unk10 = -1200.0f;
            work->unk8 = 1;
            work->unk2C = 1;
            work->position.x -= x;
            work->position.z -= z;
            work->referencePosition.x = work->position.x;
            work->referencePosition.y = work->position.y;
            work->referencePosition.z = work->position.z;
            work->unk16E = 1;
            task->unk20 = -60000.0f;
            work->drawMode &= 0xFF;
            task->unk19[0] = 1;
        } else {
            task->unk19[0] = 255;
            task->unk20 = 0.0f;
        }
        break;
    case 1:
        if (*work->cellUnloadFlag != 1) {
            follow_grid(work, &grid);
            fn_8029CE6C(6, 128, 0, 6, 128, 1);
            actorDrawBillboardNodeHierarchy(work);
            fn_8029CE6C(4, 0, 0, 7, 0, 1);
            break;
        }
        task->unk19[0] = 255;
        task->unk20 = 0.0f;
        /* fall through */
    case 255:
        if (work->textureList != 0 && work->textureListLoaded == enabled) {
            texListRelease(work->textureList, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 254:
        break;
    }
    gfxPopClipZ();
}

void fldMoon(UnkTask *task)
{
    fldVec3 vector;
    fldSceneryWork *work;
    f32 length;
    gfxPushClipZ();
    gfxSetClipZ(-1.1f, -5000.0f);
    work = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        if (work->textureList != 0) {
            texLoadTexList(work->textureList);
        }
        work->drawMode = 4;
        work->drawMode = 0;
        work->drawMode = 0;
        work->unk2C = 0;
        work->unkC = -2000.0f;
        work->unk10 = -2100.0f;
        work->unk8 = 1;
        work->unk16E = 1;
        work->scale.x = 5.0f;
        work->scale.y = 5.0f;
        work->scale.z = 5.0f;
        task->unk19[0] = 10;
        break;
    case 10:
        if (lbl_80347450 == 0) {
            return;
        }
        vector.x = lbl_80347450->position.x - work->position.x;
        vector.y = 0.0f;
        vector.z = lbl_80347450->position.z - work->position.z;
        length = njScalor2(&vector);
        if (length <= 4000000.0f) {
            work->position.y = fn_80291A5C(4064256.0f - length);
        }
        lightStackPush();
        lightSetRenderer1AmbientColor(1.0f, 1.0f, 1.0f);
        actorDrawStaticModel(work);
        lightStackPop();
        break;
    case 255:
        if (work->textureList != 0) {
            texListRelease(work->textureList, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 254:
        break;
    }
    gfxPopClipZ();
}

void fldWall(UnkTask *task) { fldIsland(task); }
void fldbaseIsland(UnkTask *task) { fldIsland(task); }
void fldCloudScroll2(UnkTask *task) { fldCloud(task); }
void fldCloudScroll(UnkTask *task) { fldCloud(task); }

void fldCloud(UnkTask *task)
{
    fldSceneryWork *work;
    f32 x, z;
    s32 mode;
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80347560, -1200.0f);
    work = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        if (work->textureList != 0) {
            texLoadTexList(work->textureList);
        }
        work->unk2C = 0;
        work->drawMode = 1;
        work->scrollRemainderX = 0.0f;
        work->scrollRemainderZ = 0.0f;
        work->unk48 = 0;
        task->unk19[0] = 1;
        break;
    case 1:
        work->position.x = lbl_80347450->position.x;
        work->position.z = lbl_80347450->position.z;
        work->scrollRemainderX += lbl_80347450->position.x - lbl_80347450->referencePosition.x;
        work->scrollRemainderZ -= lbl_80347450->position.z - lbl_80347450->referencePosition.z;
        x = fn_80291888(work->scrollRemainderX);
        work->scrollRemainderX -= x;
        z = fn_80291888(work->scrollRemainderZ);
        work->scrollRemainderZ -= z;
        mode = -1;
        if (x != 0.0f && z != 0.0f) {
            mode = 2;
        } else if (x != 0.0f) {
            mode = 0;
        } else if (z != 0.0f) {
            mode = 1;
        }
        if (mode != -1) {
            modelOffsetUv(work->model, (s32)x, (s32)z, mode);
        }
        actorDrawStaticModel(work);
        break;
    case 254:
        break;
    case 255:
        if (work->textureList != 0) {
            texListRelease(work->textureList, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

void fldSky(UnkTask *task)
{
    fldSceneryWork *work;
    gfxPushClipZ();
    lbl_80346788 = -1.0f;
    lbl_8034678C = -60000.0f;
    njClipZ(-1.0f, -60000.0f);
    gfxSetClipZ(-1.0f, -65535.0f);
    work = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        if (work->textureList != 0) {
            texLoadTexList(work->textureList);
        }
        work->drawMode = 4;
        work->drawMode = 3;
        work->drawMode = 0;
        work->unk18 = 0x100;
        work->unk2C = 0;
        work->unk8 = 0;
        task->unk19[0] = 1;
        break;
    case 1:
        if (lbl_80347450 != 0) {
            work->position.x = lbl_80347450->position.x;
            work->position.y = lbl_80347450->position.y;
            work->position.z = lbl_80347450->position.z;
        }
        lightStackPush();
        lightSetAmbientColor(lbl_8030E830.ambientColor.x, lbl_8030E830.ambientColor.y, lbl_8030E830.ambientColor.z);
        actorDrawStaticModel(work);
        lightStackPop();
        break;
    case 254:
        break;
    case 255:
        if (work->textureList != 0) {
            texListRelease(work->textureList, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

void NoPutfldIsland(UnkTask *task) { mapReleaseTaskRecordAndCollider(task); }

void fldStorm2(UnkTask *task)
{
    fldCellCoordinates grid;
    fldSceneryWork *work = task->unk24;
    f32 x, z;
    s32 enabled = 1;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    x = (8400.0f + 2400.0f * -(f32)grid.x) - 1200.0f;
    z = (7200.0f + 2400.0f * -(f32)grid.z) - 1200.0f;
    if (lbl_80347450 != 0) {
        fldClassifyRelativeCell(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80347560, -1200.0f);
    switch (task->unk19[0]) {
    case 0: case 254:
        if (*work->cellUnloadFlag != 1) {
            if (work->textureList != 0) {
                work->textureListLoaded = 1;
                texLoadTexList(work->textureList);
            } else {
                work->textureListLoaded = 0;
            }
            work->unkC = -1100.0f;
            work->unk10 = -1200.0f;
            work->unk8 = 0;
            work->unk8 = 1;
            work->unk2C = 0;
            work->unk2C = 1;
            work->drawMode = 0;
            work->position.x -= x;
            work->position.z -= z;
            work->referencePosition.x = work->position.x;
            work->referencePosition.y = work->position.y;
            work->referencePosition.z = work->position.z;
            task->unk19[0] = 1;
        } else {
            task->unk19[0] = 255;
        }
        break;
    case 1:
        work->drawMode |= 0x2000;
        if (*work->cellUnloadFlag != 1) {
            follow_grid(work, &grid);
            lightStackPush();
            lightSetRenderer1AmbientColor(1.0f, 1.0f, 1.0f);
            modelOffsetUv(work->model, 3, 0, 0);
            work->secondaryMotion = work->modelData->motions->count > 0 ? (void *)work->modelData->motions->values[0] : 0;
            if (work->motion == 0) {
                actorDrawStaticModel(work);
            } else {
                work->secondaryMotion = work->modelData->motions->count > 1 ? (void *)work->modelData->motions->values[1] : 0;
                actorDrawMotion(work);
            }
            lightStackPop();
            break;
        }
        task->unk19[0] = 255;
        /* fall through */
    case 255:
        if (work->textureList != 0 && work->textureListLoaded == enabled) {
            texListRelease(work->textureList, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

void fldGoscript(UnkTask *task)
{
    fldCellCoordinates grid;
    fldSceneryWork *work = task->unk24;
    f32 x, z;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    x = (8400.0f + 2400.0f * -(f32)grid.x) - 1200.0f;
    z = (7200.0f + 2400.0f * -(f32)grid.z) - 1200.0f;
    if (lbl_80347450 != 0) {
        fldClassifyRelativeCell(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    switch (task->unk19[0]) {
    case 0: case 254:
        if (*work->cellUnloadFlag != 1) {
            work->position.x -= x;
            work->position.z -= z;
            work->referencePosition.x = work->position.x;
            work->referencePosition.y = work->position.y;
            work->referencePosition.z = work->position.z;
            task->unk19[0] = 1;
        } else {
            task->unk19[0] = 255;
        }
        break;
    case 1:
        if (*work->cellUnloadFlag != 1) {
            follow_grid(work, &grid);
            break;
        }
        task->unk19[0] = 255;
        /* fall through */
    case 255:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void fldIsland(UnkTask *task)
{
    fldCellCoordinates grid;
    fldSceneryWork *work = task->unk24;
    f32 x, z;
    s32 depth;
    s32 active;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    x = (8400.0f + 2400.0f * -(f32)grid.x) - 1200.0f;
    z = (7200.0f + 2400.0f * -(f32)grid.z) - 1200.0f;
    if (lbl_80347450 != 0) {
        fldClassifyRelativeCell(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80347560, -1200.0f);
    switch (task->unk19[0]) {
    case 0: case 254:
        if (*work->cellUnloadFlag != 1) {
            if (work->textureList != 0) {
                work->textureListLoaded = 1;
                texLoadTexList(work->textureList);
            } else {
                work->textureListLoaded = 0;
            }
            work->unkC = -1100.0f;
            work->unk10 = -1200.0f;
            work->unk8 = 0;
            work->unk8 = 1;
            work->unk2C = 0;
            work->unk2C = 1;
            work->position.x -= x;
            work->position.z -= z;
            work->referencePosition.x = work->position.x;
            work->referencePosition.y = work->position.y;
            work->referencePosition.z = work->position.z;
            depth = work->modelData->parameters->count > 3 ? work->modelData->parameters->values[3] : 0;
            if (depth > 0) {
                task->unk20 = -depth;
            }
            if (work->modelData->parameters->values[4] & 0x10) {
                work->drawMode &= ~0x1000;
            } else {
                work->drawMode |= 0x1000;
            }
            work->drawMode |= 0x2000;
            task->unk19[0] = 1;
        } else {
            task->unk19[0] = 255;
            task->unk20 = 0.0f;
        }
        break;
    case 1:
        if (*work->cellUnloadFlag != 1) {
            follow_grid(work, &grid);
            work->secondaryMotion = work->modelData->motions->count > 0 ? (void *)work->modelData->motions->values[0] : 0;
            drawSetAlphaReference(192);
            if (work->motion == 0) {
                actorDrawStaticModel(work);
            } else {
                work->secondaryMotion = work->modelData->motions->count > 1 ? (void *)work->modelData->motions->values[1] : 0;
                actorDrawMotion(work);
            }
            drawResetAlphaReference();
            break;
        }
        task->unk19[0] = 255;
        task->unk20 = 0.0f;
        /* fall through */
    case 255:
        active = 1;
        if (work->textureList != 0 && work->textureListLoaded == active) {
            texListRelease(work->textureList, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

s32 fldHasEntryPreloads(void)
{
    if (fldCellPreloadMode == 1 || fldEntryFileRequestCount > 0) {
        return 1;
    }
    return 0;
}

extern s32 fioIsLoadDone(void *file);
extern void *mldTakeLoadedGroup(void *file);
extern fldMldFile *fioTakeLoadedData(void *file);
s32 fldPollEntryPreloads(void)
{
    s32 ready = 1;
    s32 column, row, requestIndex;
    if (fldEntryFileRequestCount != 0) {
        for (requestIndex = 0; requestIndex < fldEntryFileRequestCount; requestIndex++) {
            if (fioIsLoadDone(fldEntryFileRequests[requestIndex]) == 0) {
                ready = 0;
            }
        }
        if (ready == 1) {
            for (requestIndex = 0; requestIndex < fldEntryFileRequestCount; requestIndex++) {
                fldEntryFileRequests[requestIndex] = mldTakeLoadedGroup(fldEntryFileRequests[requestIndex]);
            }
            fldEntryFileRequestCount = 0;
        }
    }
    if (fldCellPreloadMode == 1 && fldCellPreloadsReady != 1) {
        for (row = 0; row < 6; row++) {
            for (column = 0; column < 7; column++) {
                if (fldCellPreloads[row][column] != 0) {
                    if (fldCellPreloads[row][column] != 0 && fioIsLoadDone(fldCellPreloads[row][column]) == 0) {
                        ready = 0;
                    }
                }
            }
        }
        if (ready == 1) {
            for (row = 0; row < 6; row++) {
                for (column = 0; column < 7; column++) {
                    if (fldCellPreloads[row][column] != 0) {
                        fldCellPreloads[row][column] = fioTakeLoadedData(fldCellPreloads[row][column]);
                    }
                }
            }
            fldCellPreloadsReady = 1;
        }
    }
    return ready;
}

extern s32 lbl_80347464, lbl_803475B0, lbl_803473B8, lbl_803473A8;
extern char *lbl_8034746C;
typedef struct fldSceneIdView { s32 unk0, number; } fldSceneIdView;
extern fldSceneIdView lbl_80311AC0, lbl_803474B0;
extern fldVec3 lbl_8030A2E8;
typedef struct fldEntryPositionView { u8 unk0[0xC]; fldVec3 position; } fldEntryPositionView;
extern fldEntryPositionView lbl_8030A77C;
extern u8 lbl_80310A1C[];
extern s32 sprintf(char *dst, const char *format, ...);
extern s32 strncmp(const char *a, const char *b, u32 length);
extern void *mldRequestGroupLoad(char *path, s32 group);
extern fldMldFile *fioRequestLoadWithCallback(char *path,
    void (*callback)(s32, fldCellLoadRequest *), void *arg);
extern void *mldLoadTexturesAndRelocate(void *data);
extern fldMldFile *mldLoadFile(char *path);
extern s32 mldGetLoadGate(void);
extern void *mldTaskLoadMldDataAll(UnkTask *task, char *path);
extern s32 mldTaskIsLoadComplete(void *request);
extern fldMldFile *mldTaskTakeLoadedData(void *request);
extern void mldRegisterBorrowedGroup(s32 group, fldMldFile *file, char *name);
extern void mldUnregisterGroup(fldMldFile *file);
extern void texReleaseMldTextures(fldMldFile *file, s32 mode);
extern void mldTaskRequestRelease(void *request);
extern void mldUnregisterGroupAlt(fldMldFile *file);
extern void taskInsertSortedByOrder(UnkTask *task);
extern void fldInitObjectWork(fldSceneryWork *work);
extern void mapInitOrCreateFileRecordTask(UnkTask *task, u32 index, fldMldFile *file);
extern void mapDefaultObjectTask(UnkTask *task);
extern UnkTaskCallback lbl_80347498;
extern UnkTask *taskCreateAfterParent(UnkTask *parent, UnkTaskCallback callback);
extern void debugPrintf(const char *format, ...);
extern void fogSetColor(s32 value);
extern void fogSetRange(f32 a, f32 b);
extern void mapSetFogEnabled(s32 value);
extern void mapSetEnvironmentEnabled(s32 value);
extern void taskRequestDestroy(UnkTask *task);
typedef struct fldStageFlagsView { u8 unk0[0x88]; u32 unk88; } fldStageFlagsView;
extern fldStageFlagsView lbl_80310B3C;

const char fldStage99BaseMldName[] = "a099aa.mld";
const char fldCellMldNameFormat[] = "fiel%d%da.mld";
const char fldCellTaskCreateError[] = "Make FCONTROLL Task Error";
const char fldCellPathFormat[8] = "%s%s";

/* NON_MATCHING: fldLoadFieldTileFiles - Grid-buffer addressing and loop registers differ after indexed/pointer table scans and local-order probes; preload selection and all 42 requests are retained. */
void fldLoadFieldTileFiles(void)
{
    char special[0x40], path[0x40];
    fldCellCoordinates grid;
    fldCellVariantKeyEntry *key;
    fldVec3 *position;
    s32 row, column, keyIndex;
    fldEntryFileRequestCount = 0;
    if (lbl_80347464 == 1 && lbl_80311AC0.number == 99) {
        sprintf(special, fldCellPathFormat, lbl_8034746C, fldStage99BaseMldName);
        fldEntryFileRequests[0] = mldRequestGroupLoad(special, 0x7FFF);
        fldEntryFileRequestCount++;
    }
    if (lbl_80347464 == 1 && lbl_80311AC0.number == 99 &&
        ((lbl_803475B0 == 1 && lbl_803474B0.number == 1) || lbl_803473B8 == 1)) {
        fldCellPreloadMode = 1;
        fldCellPreloadsReady = 0;
        if (lbl_803475B0 == 1 && lbl_803474B0.number == 1) {
            position = &lbl_8030A77C.position;
        } else {
            position = &lbl_8030A2E8;
        }
        for (row = 0; row < 6; row++) {
            for (column = 0; column < 7; column++) {
                char *name = fldCellFileState.names[row][column];
                sprintf(name, fldCellMldNameFormat, 5 - row, column);
                key = fldCellVariantKeys;
                for (keyIndex = 0; key->key != 0; keyIndex++, key++) {
                    if (strncmp(name + 4, key->key, 2) == 0) {
                        name[6] = lbl_80310A1C[fldCellVariantKeys[keyIndex].index] + 'a';
                        break;
                    }
                }
                grid.x = column;
                grid.y = 0;
                grid.z = row;
                if (fldClassifyRelativeCell(position, &grid) != 'N') {
                    sprintf(path, fldCellPathFormat, lbl_8034746C, name);
                    fldCellPreloads[row][column] = fioRequestLoadWithCallback(path, fldPrepareCellMldLoad, 0);
                } else {
                    fldCellPreloads[row][column] = 0;
                }
            }
        }
    } else {
        fldCellPreloadMode = 0;
    }
}

void fldPrepareCellMldLoad(s32 result, fldCellLoadRequest *request)
{
    request->data = mldLoadTexturesAndRelocate(request->data);
}

/* NON_MATCHING: fldCellStreamTask - Named grid-buffer addressing and dispatch registers differ after scalar grid copies, status-width and cached-table probes; all loading, waiting and teardown states were reviewed. */
void fldCellStreamTask(UnkTask *task)
{
    char path[0x40];
    fldCellCoordinates grid;
    fldMldFile *(*files)[7] = fldCellPreloads;
    fldCellStreamWork *work;
    s8 relative;
    s32 status;
    if (lbl_80347450 == 0) {
        return;
    }
    work = task->unk24;
    if (lbl_803473A8 == 0) {
        fldCellFileState.status[work->coordinates.z][work->coordinates.x] = 1;
        return;
    }
    grid.x = work->coordinates.x;
    grid.y = work->coordinates.y;
    grid.z = work->coordinates.z;
    relative = fldClassifyRelativeCell(&lbl_80347450->position, &grid);
    status = '1';
    switch (task->unk19[0]) {
    case 0: case 254:
        if (fldCellPreloadMode == 1) {
            if (files[work->coordinates.z][work->coordinates.x] != 0) {
                work->file = files[work->coordinates.z][work->coordinates.x];
                work->nextObjectIndex = 0;
                work->objects = fn_801E1A74(work->file->count, 0x2C0);
                work->unloadRequested = 0;
                task->unk19[0] = 1;
            } else {
                work->unloadRequested = 1;
                work->previousState = task->unk19[0];
                task->unk19[0] = 2;
                break;
            }
        } else {
            if (relative != 'N') {
                sprintf(path, fldCellPathFormat, lbl_8034746C, fldCellFileState.names[work->coordinates.z][work->coordinates.x]);
                work->file = mldLoadFile(path);
                work->nextObjectIndex = 0;
                work->objects = fn_801E1A74(work->file->count, 0x2C0);
                work->unloadRequested = 0;
                task->unk19[0] = 1;
            } else {
                work->unloadRequested = 1;
                work->previousState = task->unk19[0];
                task->unk19[0] = 2;
                break;
            }
        }
        /* fall through */
    case 1:
        if (fldInitCellObjectTasksBatch(task, 0x1000) == 1) {
            mldRegisterBorrowedGroup(0x7FFF, work->file, fldCellFileState.names[work->coordinates.z][work->coordinates.x]);
            work->previousState = task->unk19[0];
            task->unk19[0] = 6;
        }
        break;
    case 2:
        status = '0';
        if (relative == 'N') {
            break;
        }
        work->previousState = task->unk19[0];
        task->unk19[0] = 3;
        /* fall through */
    case 3:
        status = '1';
        if (mldGetLoadGate() != 0) {
            break;
        }
        sprintf(path, fldCellPathFormat, lbl_8034746C, fldCellFileState.names[work->coordinates.z][work->coordinates.x]);
        work->loadRequest = mldTaskLoadMldDataAll(task, path);
        work->file = 0;
        work->previousState = task->unk19[0];
        task->unk19[0] = 4;
        /* fall through */
    case 4:
        if (mldTaskIsLoadComplete(work->loadRequest) != 1) {
            break;
        }
        work->file = mldTaskTakeLoadedData(work->loadRequest);
        work->loadRequest = 0;
        work->unloadRequested = 0;
        work->nextObjectIndex = 0;
        work->objects = fn_801E1A74(work->file->count, 0x2C0);
        work->previousState = task->unk19[0];
        task->unk19[0] = 5;
        break;
    case 5:
        if (mldGetLoadGate() != 0) {
            break;
        }
        if (fldInitCellObjectTasksBatch(task, 1) == 1) {
            mldRegisterBorrowedGroup(0x7FFF, work->file, fldCellFileState.names[work->coordinates.z][work->coordinates.x]);
            work->previousState = task->unk19[0];
            task->unk19[0] = 6;
        }
        break;
    case 6:
        status = '0';
        if (relative == 'N') {
            work->unloadRequested = 1;
            work->previousState = task->unk19[0];
            task->unk19[0] = 7;
            while (fldUpdateCellObjectTasks(work, 0) != 0) {
            }
        } else {
            fldUpdateCellObjectTasks(work, 1);
        }
        break;
    case 7:
        if (work->file != 0) {
            mldUnregisterGroup(work->file);
        }
        fldCellObjectCount -= work->file->count;
        memFree(work->objects);
        work->objects = 0;
        texReleaseMldTextures(work->file, 0);
        memFree(work->file);
        work->file = 0;
        work->previousState = task->unk19[0];
        task->unk19[0] = 2;
        break;
    case 255:
        if (work->loadRequest != 0) {
            mldTaskRequestRelease(work->loadRequest);
        }
        if (work->file != 0) {
            mldUnregisterGroupAlt(work->file);
        }
        if (work->objects != 0) {
            work->unloadRequested = 1;
            fldUpdateCellObjectTasks(work, 0);
            memFree(work->objects);
        }
        if (work->file != 0) {
            texReleaseMldTextures(work->file, 0);
            memFree(work->file);
        }
        task->unk18 |= 0x40;
        break;
    }
    work = task->unk24;
    fldCellFileState.status[work->coordinates.z][work->coordinates.x] = status;
}

s32 fldUpdateCellObjectTasks(fldCellStreamWork *work, s32 ordered)
{
    fldCellObjectTask *record = work->objects;
    u32 objectIndex;
    s32 alive = 0;
    for (objectIndex = 0; objectIndex < work->file->count; record++, objectIndex++) {
        if (record->task.unk0 != 0 && !(record->task.unk18 & 0x40)) {
            if (ordered != 0 && record->task.unk20 < 0.0f) {
                taskInsertSortedByOrder(&record->task);
            } else {
                record->task.unk0(&record->task);
            }
            if (!(record->task.unk18 & 0x40)) {
                alive = 1;
            }
        }
    }
    return alive;
}

/* NON_MATCHING: fldInitCellObjectTasksBatch - Setup load scheduling differs after local-order, explicit-return and typed-record iteration probes; count limits and inherited work fields are retained. */
s32 fldInitCellObjectTasksBatch(UnkTask *task, u32 count)
{
    u32 objectIndex;
    fldCellStreamWork *work = task->unk24;
    fldCellObjectTask *record;
    s32 *unloadFlag;
    objectIndex = work->nextObjectIndex;
    record = &work->objects[objectIndex];
    unloadFlag = &work->unloadRequested;
    work->nextObjectIndex = objectIndex + count;
    while (objectIndex < work->file->count && objectIndex < work->nextObjectIndex) {
        s32 x, z;
        record->task.unk24 = &record->work;
        fldInitObjectWork(record->task.unk24);
        z = work->coordinates.z;
        x = work->coordinates.x;
        lbl_80347498 = fldIsland;
        mapInitOrCreateFileRecordTask(&record->task, objectIndex, work->file);
        lbl_80347498 = mapDefaultObjectTask;
        ((fldSceneryWork *)record->task.unk24)->referencePosition.x = x;
        ((fldSceneryWork *)record->task.unk24)->referencePosition.z = z;
        ((fldSceneryWork *)record->task.unk24)->cellX = work->coordinates.x;
        ((fldSceneryWork *)record->task.unk24)->cellZ = work->coordinates.z;
        ((fldSceneryWork *)record->task.unk24)->cellFile = work->file;
        ((fldSceneryWork *)record->task.unk24)->cellUnloadFlag = unloadFlag;
        fldCellObjectCount++;
        record++;
        objectIndex++;
    }
    if (objectIndex >= work->file->count) {
        return 1;
    }
    return 0;
}

void fldClearCellTaskTable(void)
{
    s32 row, column;
    for (row = 0; row < 6; row++) {
        for (column = 0; column < 7; column++) {
            fldCellTaskTable.tasks[row][column] = 0;
        }
    }
}

/* NON_MATCHING: stage0099 - Grid-buffer bases and loop registers differ after indexed/pointer lookup and local-order probes; task creation, readiness scan and destruction cover the complete grid. */
void stage0099(UnkTask *task)
{
    fldCellVariantKeyEntry *key;
    UnkTask *child;
    s32 row, column, keyIndex, ready;
    switch (task->unk19[0]) {
    case 0:
        for (row = 0; row < 6; row++) {
            for (column = 0; column < 7; column++) {
                char *name = fldCellFileState.names[row][column];
                sprintf(name, fldCellMldNameFormat, 5 - row, column);
                key = fldCellVariantKeys;
                for (keyIndex = 0; key->key != 0; keyIndex++, key++) {
                    if (strncmp(name + 4, key->key, 2) == 0) {
                        name[6] = lbl_80310A1C[fldCellVariantKeys[keyIndex].index] + 'a';
                        break;
                    }
                }
                child = taskCreateAfterParent(task, fldCellStreamTask);
                fldCellTaskTable.tasks[row][column] = child;
                if (child == 0) {
                    debugPrintf(fldCellTaskCreateError);
                }
                child->unk24 = fn_801E1A74(1, 0x24);
                ((fldCellStreamWork *)child->unk24)->coordinates.x = column;
                ((fldCellStreamWork *)child->unk24)->coordinates.y = 0;
                ((fldCellStreamWork *)child->unk24)->coordinates.z = row;
            }
        }
        fldCellObjectCount = 0;
        fldGridFogRange.x = 0.0f;
        fldGridFogRange.y = -2000.0f;
        fogSetColor(-1);
        fogSetRange(fldGridFogRange.x, fldGridFogRange.y);
        mapSetFogEnabled(1);
        mapSetEnvironmentEnabled(1);
        task->unk19[0] = 2;
        break;
    case 2:
        ready = 1;
        for (row = 0; row < 6; row++) {
            for (column = 0; column < 7; column++) {
                if (fldCellFileState.status[row][column] == '1') {
                    ready = 0;
                }
            }
        }
        if (ready == 1) {
            lbl_80310B3C.unk88 |= 0x10000;
        }
        break;
    case 255:
        for (row = 0; row < 6; row++) {
            for (column = 0; column < 7; column++) {
                taskRequestDestroy(fldCellTaskTable.tasks[row][column]);
            }
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

s8 fldClassifyRelativeCell(fldVec3 *position, fldCellCoordinates *grid)
{
    s32 x = (s32)((8400.0f - position->x) / 2400.0f);
    s32 z = (s32)((7200.0f - position->z) / 2400.0f);
    grid->x -= x;
    if (grid->x <= -6) {
        grid->x = 1;
    } else if (grid->x >= 6) {
        grid->x = -1;
    }
    grid->z -= z;
    if (grid->z <= -5) {
        grid->z = 1;
    } else if (grid->z >= 5) {
        grid->z = -1;
    }
    if (grid->x == 0 && grid->z == 0) {
        return 'C';
    }
    if ((f32)__fabs((f32)grid->x) <= 1.0f && (f32)__fabs((f32)grid->z) <= 1.0f) {
        return 'A';
    }
    return 'N';
}
