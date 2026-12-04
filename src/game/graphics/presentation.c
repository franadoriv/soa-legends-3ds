#include "game/graphics/presentation.h"
#include "game/memory.h"

typedef struct EndingTables {
    GfxSpriteRect sprites[18];
    s32 unlockedOrder[22];
    EndingTileMap tiles[34];
    GfxVec2 tileSize;
    u8 reserved508[8];
    GfxVec2 bannerSize;
    char backgroundPath[0x10];
    char extraPath[0x14];
    char spritePath[0x14];
    char soundPath[1];
} EndingTables;
typedef struct EndingDrawContext {
    GfxDrawState state;
    u8 camera[0x20];
} EndingDrawContext;

extern EndingTables lbl_802C3C20;
extern s32 lbl_802C3EA8[22];
extern EndingDrawContext lbl_803084E8;
extern EndingTexturePair lbl_80308530[36];
extern GfxVec2 lbl_80308650[32];
extern GfxDrawState lbl_80308750, lbl_80308778[32];
extern GfxColorVertex lbl_80308C78[4];
extern u32 lbl_8030B454[32];
extern GfxFadeOverlay lbl_8030E7C0[4];
extern u8 lbl_80310A1C[0x120];
extern u32 lbl_80310B3C[0x356], lbl_80311AD4[];
extern f32 lbl_80346788, lbl_8034678C;
extern u32 lbl_803474C8, lbl_803474CC[2], lbl_803474D4;
extern s32 lbl_803474F4, lbl_803474F8, lbl_803474FC, lbl_80347500;
extern s32 lbl_80347504, lbl_80347508, lbl_80347518;
extern u32 lbl_8034750C;
extern f32 lbl_80347510, lbl_80347514, lbl_8034755C, lbl_80347560;
extern s32 lbl_80347564, lbl_8034757C, lbl_803475CC, lbl_803475D8;
extern s32 titleRestartSplashRequested;
extern UnkTask *lbl_803475A0, *lbl_803475A8;
extern u32 _nj_constant_attr_or_, _nj_constant_attr_and_, _nj_control_3d_flag_;

/* [V] Controller +18/+1A are signed halfwords in 801CB744; the shared
 * controller header leaves this pair uninterpreted. */
typedef struct FadeControllerInput {
    u32 buttons, reserved4, pressed, reservedC, reserved10;
    s16 x, y, cx, cy;
} FadeControllerInput;
extern FadeControllerInput *lbl_80311A60[6];

extern void cameraResetTaskState(void), fogDisableForDraw(void), fogApplyCurrentSettings(void);
extern void lightInitDefaults(void), idmemFreeAll(void), memFreeAllField(void);
extern void textResetDrawStateAndQueue(void);
extern u32 playerCalcRank(void);
extern GfxTextureArchive *mldLoadTexturesAndRelocate(void *), *menuLoadMldTextureResource(const char *);
extern void njSetBackColor(u32, u32, u32), mainSetMode(s32);
extern f32 priorityToDepth(f32);
extern BOOL memEqual(const void *, const void *, u32);
extern void *memCopy(void *, const void *, u32);
extern u32 mllGetEntrySize(void *, s32);
extern void *mllGetEntryData(void *, s32), *mllLoadFile(const char *);
extern BOOL shipCrewIsRecruited(s8);
extern u32 sndPrepareDspStream(u32, u32, u32, u32, u32, u32, const char *);
extern s32 fn_80215F8C(void);
extern void sndStartPreparedStream(u32), sndFadeOutHandleDefault(u32);
extern BOOL sndIsHandleActive(u32);
extern UnkTask *taskCreateAfterParent(UnkTask *, UnkTaskCallback);
extern void texListRelease(void *, s32), texLoadTexList(void *);
extern void texResetTextureStorage(s32), cameraApplyView(void *), cameraInitDefaults(void);
extern void njSetConstantMaterial(const f32 *), njSetConstantAttr(u32, u32), njControl3D(u32);
extern void fn_8028BB90(void *);
extern void fn_80290ED4(GfxColorVertex *, s32, s32);
extern void fn_80291064(GfxTexturedVertex *, s32, s32);
extern void fn_802911CC(const f32 *, f32);
extern void fn_802913E8(u32, u32), fn_80291424(void), fn_80291428(s32);
extern void njColorBlendingMode(s32, s32);
extern s32 fn_80297DC8(u32), fn_80299040(GfxTextureList *);
extern void njClipZ(f32, f32), fn_802A75B0(f32, f32), fn_802A75C8(f32, f32, f32);
extern void *njMemCopy(void *, const void *, s32);

u32 endingMusicHandle;
void *endingRankArchive, *endingBackgroundArchive;
UnkTask *endingStaffRollTask;
s32 gfxClipZStackDepth, gfxDrawStateStackIndex;
f32 fadeIdleDuration, fadeIdleAlpha;
s32 fadeTaskStopFlags[2];

typedef char CheckDrawC8[(sizeof(GfxDrawState) == 0x28) ? 1 : -1];
typedef char CheckWorkC8[(sizeof(EndingWork) == 0x158) ? 1 : -1];
typedef char CheckSpriteC8[(sizeof(GfxSpriteRect) == 0x24) ? 1 : -1];
typedef char CheckTileC8[(sizeof(EndingTileMap) == 0x10) ? 1 : -1];
typedef char CheckPairC8[(sizeof(EndingTexturePair) == 8) ? 1 : -1];
typedef char CheckWordC8[(sizeof(MldChunkWord) == 4) ? 1 : -1];
typedef char CheckVecC8[(sizeof(MldPosition) == 12) ? 1 : -1];
typedef char CheckVertexC8[(sizeof(GfxColorVertex) == 16) ? 1 : -1];
typedef char CheckTexturedC8[(sizeof(GfxTexturedVertex) == 24) ? 1 : -1];
typedef char CheckBankC8[(sizeof(GfxTextureBank) == 0x24) ? 1 : -1];
typedef char CheckLayerC8[(sizeof(EndingLayer) == 24) ? 1 : -1];
typedef char CheckTablesC8[(sizeof(EndingTables) == 0x554) ? 1 : -1];
typedef char CheckControllerC8[(sizeof(FadeControllerInput) == 0x1C) ? 1 : -1];

#pragma dont_inline on

void fn_801C8B18(void)
{
    s32 i;
    for (i = 0; i < 32; i++) lbl_8030B454[i] = 0;
    lbl_803474C8 = 0;
    lbl_803474D4 = 1;
    lbl_803474CC[0] = 0;
    lbl_803474CC[1] = 0;
}

/* NON_MATCHING: drawSpriteYCulled - pass 1: rectangle-array staging changes stack offsets and FPR allocation; clipped unordered-Y path and depth argument reviewed. */
void drawSpriteYCulled(GfxTextureList *texture, const GfxSpriteRect *sprite, u32 color,
                  f32 x, f32 y, f32 depth)
{
    f32 rectangle[8];
    if (!(y < -512.0f) && !(y > 512.0f)) {
        fn_80299040(texture);
        rectangle[0] = sprite->left + x;
        rectangle[1] = sprite->top + y;
        rectangle[2] = sprite->right + x;
        rectangle[3] = sprite->bottom + y;
        rectangle[4] = sprite->u0;
        rectangle[5] = sprite->v0;
        rectangle[6] = sprite->u1;
        rectangle[7] = sprite->v1;
        fn_80291428(1);
        fn_802913E8(sprite->textureIndex, color);
        fn_802911CC(rectangle, depth);
        fn_80291424();
    }
}

/* NON_MATCHING: drawTexlistQuad - pass 1: typed four-vertex temporary changes registers and store scheduling; texture chain, UVs and all coordinates reviewed. */
void drawTexlistQuad(GfxTextureList *texture, const GfxVec2 *size, u32 color,
                  u16 index, s32 mode, f32 x, f32 y, f32 depth)
{
    GfxTexturedVertex vertices[4];
    f32 right, bottom;
    GfxTextureImage *image = texture->slots[index].image;
    fn_80299040(texture);
    fn_80297DC8(*image->textureId);
    vertices[0].x = x;
    vertices[0].y = y;
    vertices[0].z = depth;
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;
    vertices[0].color = color;
    vertices[1].x = x;
    bottom = size->y + y;
    vertices[1].z = depth;
    vertices[1].u = 0.0f;
    vertices[1].y = bottom;
    vertices[1].v = 1.0f;
    vertices[1].color = color;
    right = size->x + x;
    vertices[2].y = y;
    vertices[2].z = depth;
    vertices[2].x = right;
    vertices[2].u = 1.0f;
    vertices[2].v = 0.0f;
    vertices[2].color = color;
    vertices[3].x = right;
    vertices[3].y = bottom;
    vertices[3].z = depth;
    vertices[3].u = 1.0f;
    vertices[3].v = 1.0f;
    vertices[3].color = color;
    fn_80291064(vertices, 4, mode);
}

/* NON_MATCHING: endingStaffRollUpdate - pass 1: typed texture-pair iteration changes base-symbol relocations and registers; all resource and forced-cleanup paths reviewed. */
void endingStaffRollUpdate(void)
{
    s32 i, index;
    u32 size;
    void *archive, *data;
    EndingTexturePair *pair;
    if (lbl_803475D8 == 1) lbl_80311AD4[9] = 3;
    switch (lbl_80311AD4[9]) {
    case 0:
        cameraResetTaskState();
        memFreeAllField();
        idmemFreeAll();
        taskInitCompactRootList();
        texResetTextureStorage(0x400);
        cameraInitDefaults();
        lightInitDefaults();
        lbl_80346788 = -1.0f;
        lbl_8034678C = -10000.0f;
        njClipZ(-1.0f, -10000.0f);
        njSetBackColor(0xFF000000, 0xFF000000, 0xFF000000);
        fn_8028BB90(lbl_803084E8.camera);
        cameraApplyView(lbl_803084E8.camera);
        fn_802A75C8(0.0f, 0.0f, 1.0f);
        fn_802A75B0(1.0f, 0.5f);
        drawStateInit(1, &lbl_803084E8.state);
        lbl_803084E8.state.attributeOrMask |= 0x100;
        endingBackgroundArchive = mllLoadFile(lbl_802C3C20.backgroundPath);
        endingRankArchive = mllLoadFile(lbl_802C3C20.extraPath);
        for (i = 0; i < 34; i++) {
            archive = endingBackgroundArchive;
            size = mllGetEntrySize(archive, i);
            data = fn_801E1C7C(size);
            memCopy(data, mllGetEntryData(archive, i), size);
            pair = &lbl_80308530[i];
            pair->archive = mldLoadTexturesAndRelocate(data);
            texLoadTexList(pair->archive->list->handle);
            pair->list = pair->archive->list->handle;
        }
        index = playerCalcRank() & 31;
        archive = endingRankArchive;
        size = mllGetEntrySize(archive, index);
        data = fn_801E1C7C(size);
        memCopy(data, mllGetEntryData(archive, index), size);
        lbl_80308530[34].archive = mldLoadTexturesAndRelocate(data);
        texLoadTexList(lbl_80308530[34].archive->list->handle);
        lbl_80308530[34].list = lbl_80308530[34].archive->list->handle;
        lbl_80308530[35].archive = menuLoadMldTextureResource(lbl_802C3C20.spritePath);
        texLoadTexList(lbl_80308530[35].archive->list->handle);
        lbl_80308530[35].list = lbl_80308530[35].archive->list->handle;
        textResetDrawStateAndQueue();
        lbl_80311AD4[9] = 1;
        endingStaffRollTask = taskCreateAfterCurrent(lbl_803475A8, endingStaffRollTaskUpdate);
        endingStaffRollTask->unk24 = fn_801E1C7C(0x158);
        return;
    case 1:
        if (endingStaffRollTask->unk19[0] == 0xFF) lbl_80311AD4[9] = 2;
        taskUpdateAll();
        return;
    case 2:
        mainSetMode(3);
        lbl_80311AD4[9] = 2;
        titleRestartSplashRequested = 1;
        /* fall through */
    case 3:
        taskUpdateAll();
        taskUpdateAll();
        taskUpdateAll();
        for (i = 0; i < 34; i++) {
            pair = &lbl_80308530[i];
            if (pair->list != 0) texListRelease(pair->list, 1);
            pair->list = 0;
            if (pair->archive != 0) memFree(pair->archive);
            pair->archive = 0;
        }
        if (lbl_80308530[35].list != 0) texListRelease(lbl_80308530[35].list, 1);
        lbl_80308530[35].list = 0;
        if (lbl_80308530[35].archive != 0) memFree(lbl_80308530[35].archive);
        lbl_80308530[35].archive = 0;
        if (lbl_80308530[34].list != 0) texListRelease(lbl_80308530[34].list, 1);
        lbl_80308530[34].list = 0;
        if (lbl_80308530[34].archive != 0) memFree(lbl_80308530[34].archive);
        lbl_80308530[34].archive = 0;
        memFree(endingBackgroundArchive);
        endingBackgroundArchive = 0;
        memFree(endingRankArchive);
        endingRankArchive = 0;
        memFreeAllField();
        return;
    }
}

#define INTRO_C8(task) ((EndingWork *)(task)->unk24)

/* NON_MATCHING: endingStaffRollTaskUpdate - State-field staging and registers differ after restoring signed word casts, draw calls and panel switches. */
void endingStaffRollTaskUpdate(UnkTask *task)
{
    EndingWork *work;
    f32 alpha, depth, x, y, top;
    const EndingTileMap *map;
    u32 color, oldTimer;
    s32 i, image;
    work = INTRO_C8(task);
    if (work->scrollEnabled != 0) work->frames++;
    if (work->scrollStep != 0.0f) work->scrollFrames++;
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        sndFadeOutHandleDefault(1);
        endingMusicHandle = sndPrepareDspStream(1, 0xAC44, 2, 0, 0, 0, lbl_802C3C20.soundPath);
        task->unk19[0] = 1;
        INTRO_C8(task)->frames = 0;
        break;
    case 1:
        if (fn_80215F8C() == 1) {
            task->unk19[0] = 2;
            endingInitBackgroundOrder(task);
            work = INTRO_C8(task);
            work->reserved8 = 0;
            work->reserved0 = 0;
            work->scrollText.depth = 0.1f;
            work->scrollText.image = 0;
            work->scrollText.alpha = 0.0f;
            work->scrollText.x = 352.0f;
            work->scrollText.y = 32.0f;
            work->scrollHeading.depth = 0.15f;
            work->scrollHeading.image = 16;
            work->scrollHeading.alpha = 0.0f;
            work->scrollHeading.x = 352.0f;
            work->scrollHeading.y = -7512.0f;
            work->firstPanel.depth = 0.03f;
            work->firstPanel.image = 0;
            work->firstPanel.alpha = 0.0f;
            work->firstPanel.x = 0.0f;
            work->firstPanel.y = 0.0f;
            work->secondPanel.depth = 0.04f;
            work->secondPanel.image = 0;
            work->secondPanel.alpha = 0.0f;
            work->secondPanel.x = 0.0f;
            work->secondPanel.y = 0.0f;
            work->banner.depth = 0.05f;
            work->banner.image = 0;
            work->banner.alpha = 0.0f;
            work->banner.x = 0.0f;
            work->banner.y = 0.0f;
            work->background.depth = 0.06f;
            work->background.orderIndex = 0;
            work->background.image = work->order[work->background.orderIndex];
            work->background.alpha = 0.0f;
            work->background.x = 0.0f;
            work->background.y = 0.0f;
            work->overlay.depth = 0.07f;
            work->overlay.orderIndex = 1;
            work->overlay.image = work->order[work->overlay.orderIndex];
            work->overlay.alpha = 0.0f;
            work->overlay.x = 0.0f;
            work->overlay.y = 0.0f;
            work->frames = 0;
            work->scrollEnabled = 1;
            work->scrollFrames = 0;
            work->scrollStep = 1.0f;
        }
        break;
    case 2:
        work->background.alpha += 0.016666668f;
        alpha = work->background.alpha;
        work->scrollHeading.alpha = alpha;
        work->scrollText.alpha = alpha;
        if (work->background.alpha >= 1.0f) {
            work->background.alpha = 1.0f;
            work->scrollHeading.alpha = 1.0f;
            work->scrollText.alpha = 1.0f;
            task->unk19[0] = 3;
            work->timer = 197;
            sndStartPreparedStream(endingMusicHandle);
        }
        break;
    case 3:
        if (--work->timer == 0) {
            if (work->overlay.orderIndex == 33) task->unk19[0] = 6;
            else if (work->overlay.alpha == 0.0f) task->unk19[0] = 4;
            else task->unk19[0] = 5;
        }
        break;
    case 4:
        alpha = work->overlay.alpha + 0.023f;
        work->overlay.alpha = alpha;
        if (alpha >= 1.0f) {
            work->overlay.alpha = 1.0f;
            task->unk19[0] = 3;
            work->timer = 197;
            work->background.orderIndex = (s32)((u32)work->background.orderIndex + 2);
            work->background.image = work->order[work->background.orderIndex];
            if (work->background.orderIndex == 34) work->background.image = 0;
        }
        break;
    case 5:
        alpha = work->overlay.alpha - 0.023f;
        work->overlay.alpha = alpha;
        if (alpha <= 0.0f) {
            work->overlay.alpha = 0.0f;
            task->unk19[0] = 3;
            work->timer = 197;
            work->overlay.orderIndex = (s32)((u32)work->overlay.orderIndex + 2);
            work->overlay.image = work->order[work->overlay.orderIndex];
            if (work->overlay.orderIndex == 35) work->overlay.image = 0;
        }
        break;
    case 6:
        work->background.alpha -= 0.01f;
        alpha = work->background.alpha;
        work->scrollHeading.alpha = alpha;
        work->scrollText.alpha = alpha;
        if (work->background.alpha <= 0.0f) {
            task->unk19[0] = 7;
            work->background.depth = 0.001f;
            work->background.image = 33;
            work->background.alpha = 0.0f;
            work->background.x = 0.0f;
            work->background.y = 0.0f;
            work->firstPanel.depth = 0.003f;
            work->firstPanel.image = 0;
            work->firstPanel.alpha = 0.0f;
            work->firstPanel.x = 48.0f;
            work->firstPanel.y = 235.0f;
            work->secondPanel.depth = 0.003f;
            work->secondPanel.image = 1;
            work->secondPanel.alpha = 0.0f;
            work->secondPanel.x = 48.0f;
            work->secondPanel.y = 235.0f;
            work->banner.depth = 0.004f;
            work->banner.image = 1;
            work->banner.alpha = 0.0f;
            work->banner.x = 48.0f;
            work->banner.y = 235.0f;
            work->overlay.depth = 0.002f;
            work->overlay.image = 17;
            work->overlay.alpha = 0.0f;
            work->overlay.x = 256.0f;
            work->overlay.y = 176.0f;
        }
        break;
    case 7:
        alpha = work->background.alpha + 0.01f;
        work->background.alpha = alpha;
        if (alpha >= 1.0f) {
            task->unk19[0] = 8;
            work->background.alpha = 1.0f;
            work->timer = 270;
        }
        alpha = work->background.alpha;
        work->banner.alpha = alpha;
        work->firstPanel.alpha = alpha;
        break;
    case 8:
        if (work->timer != 0) work->timer--;
        else {
            work->firstPanel.alpha -= 0.01f;
            work->secondPanel.alpha += 0.01f;
            if (work->firstPanel.alpha <= 0.0f) {
                task->unk19[0] = 9;
                work->firstPanel.image = 2;
                work->firstPanel.alpha = 0.0f;
                work->secondPanel.alpha = 1.0f;
                work->timer = 270;
            }
        }
        break;
    case 9:
        if (work->timer != 0) work->timer--;
        else {
            work->secondPanel.alpha -= 0.01f;
            work->firstPanel.alpha += 0.01f;
            if (work->secondPanel.alpha <= 0.0f) {
                task->unk19[0] = 10;
                work->firstPanel.alpha = 1.0f;
                work->secondPanel.alpha = 0.0f;
                work->timer = 360;
            }
        }
        break;
    case 10:
        if (work->timer != 0) work->timer--;
        else {
            work->background.alpha -= 0.006666667f;
            alpha = work->background.alpha;
            work->banner.alpha = alpha;
            work->firstPanel.alpha = alpha;
            if (work->background.alpha <= 0.0f) {
                work->background.alpha = 0.0f;
                task->unk19[0] = 11;
                alpha = work->background.alpha;
                work->banner.alpha = alpha;
                work->firstPanel.alpha = alpha;
            }
        }
        break;
    case 11:
        alpha = work->overlay.alpha + 0.01f;
        work->overlay.alpha = alpha;
        if (alpha >= 1.0f) {
            work->overlay.alpha = 1.0f;
            task->unk19[0] = 12;
            work->timer = 150;
        }
        break;
    case 12:
        if (sndIsHandleActive(endingMusicHandle) == 0) {
            work = INTRO_C8(task);
            oldTimer = work->timer;
            work->timer = oldTimer - 1;
            if (oldTimer == 0) {
                task->unk19[0] = 13;
                work->scrollEnabled = 0;
            }
        }
        break;
    case 13:
        alpha = work->overlay.alpha - 0.005f;
        work->overlay.alpha = alpha;
        if (alpha <= 0.0f) task->unk19[0] = 14;
        break;
    case 14:
        task->unk19[0] = 0xFF;
        /* fall through */
    case 0xFF:
        task->unk18 |= 0x40;
        return;
    case 15:
        if (lbl_80311A60[0]->pressed & 0x100) task->unk19[0] = 0;
        break;
    }

    if (task->unk19[0] >= 2 && task->unk19[0] <= 6) {
        if (task->unk19[0] < 6) {
            work = INTRO_C8(task);
            if (work->scrollStep != 0.0f) {
                if (work->scrollText.y <= 8100.0f)
                    work->scrollText.y += work->scrollStep;
                else work->scrollStep = 0.0f;
                work = INTRO_C8(task);
                if (work->scrollHeading.y <= 336.0f)
                    work->scrollHeading.y += work->scrollStep;
            }
        }
        work = INTRO_C8(task);
        depth = work->background.depth;
        color = (((u32)(s32)(255.0f * work->background.alpha) << 24) | 0xFFFFFF);
        map = &lbl_802C3C20.tiles[(u16)work->background.image];
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[0], 1, 0.0f, 0.0f, depth);
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[1], 1, 256.0f, 0.0f, 0.0001f + depth);
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[2], 1, 0.0f, 256.0f, 0.0002f + depth);
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[3], 1, 256.0f, 256.0f, 0.0003f + depth);
        drawTexlistQuad(lbl_80308530[map->rightTextureList].list, &lbl_802C3C20.tileSize,
            color, map->rightTiles[0], 1, 512.0f, 0.0f, 0.0004f + depth);
        drawTexlistQuad(lbl_80308530[map->rightTextureList].list, &lbl_802C3C20.tileSize,
            color, map->rightTiles[1], 1, 512.0f, 256.0f, 0.0005f + depth);
        work = INTRO_C8(task);
        depth = work->overlay.depth;
        color = (((u32)(s32)(255.0f * work->overlay.alpha) << 24) | 0xFFFFFF);
        map = &lbl_802C3C20.tiles[(u16)work->overlay.image];
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[0], 1, 0.0f, 0.0f, depth);
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[1], 1, 256.0f, 0.0f, 0.0001f + depth);
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[2], 1, 0.0f, 256.0f, 0.0002f + depth);
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[3], 1, 256.0f, 256.0f, 0.0003f + depth);
        drawTexlistQuad(lbl_80308530[map->rightTextureList].list, &lbl_802C3C20.tileSize,
            color, map->rightTiles[0], 1, 512.0f, 0.0f, 0.0004f + depth);
        drawTexlistQuad(lbl_80308530[map->rightTextureList].list, &lbl_802C3C20.tileSize,
            color, map->rightTiles[1], 1, 512.0f, 256.0f, 0.0005f + depth);
        work = INTRO_C8(task);
        if (work->overlay.image == 1) {
            depth = work->background.depth;
            color = (((u32)(s32)(255.0f * work->background.alpha) << 24) | 0xFFFFFF);
            map = &lbl_802C3C20.tiles[(u16)work->background.image];
            drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
                color, map->leftTiles[0], 1, 0.0f, 0.0f, depth);
            drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
                color, map->leftTiles[1], 1, 256.0f, 0.0f, 0.0001f + depth);
            drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
                color, map->leftTiles[2], 1, 0.0f, 256.0f, 0.0002f + depth);
            drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
                color, map->leftTiles[3], 1, 256.0f, 256.0f, 0.0003f + depth);
            drawTexlistQuad(lbl_80308530[map->rightTextureList].list, &lbl_802C3C20.tileSize,
                color, map->rightTiles[0], 1, 512.0f, 0.0f, 0.0004f + depth);
            drawTexlistQuad(lbl_80308530[map->rightTextureList].list, &lbl_802C3C20.tileSize,
                color, map->rightTiles[1], 1, 512.0f, 256.0f, 0.0005f + depth);
        }
        work = INTRO_C8(task);
        depth = work->scrollText.depth;
        y = 512.0f - work->scrollText.y;
        x = work->scrollText.x;
        color = (((u32)(s32)(255.0f * work->scrollText.alpha) << 24) | 0xFFFFFF);
        for (i = 0; i < 15; i++) {
            drawSpriteYCulled(lbl_80308530[35].list, &lbl_802C3C20.sprites[i], color, x, y, depth);
            y += 512.0f;
        }
        work = INTRO_C8(task);
        image = work->scrollHeading.image;
        if (image >= 0)
            drawSpriteYCulled(lbl_80308530[35].list, &lbl_802C3C20.sprites[(u16)image],
                (((u32)(s32)(255.0f * work->scrollHeading.alpha) << 24) | 0xFFFFFF), work->scrollHeading.x,
                512.0f - work->scrollHeading.y, work->scrollHeading.depth);
    } else if (task->unk19[0] >= 7 && task->unk19[0] <= 10) {
        work = INTRO_C8(task);
        depth = work->background.depth;
        color = (((u32)(s32)(255.0f * work->background.alpha) << 24) | 0xFFFFFF);
        map = &lbl_802C3C20.tiles[(u16)work->background.image];
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[0], 1, 0.0f, 0.0f, depth);
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[1], 1, 256.0f, 0.0f, 0.0001f + depth);
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[2], 1, 0.0f, 256.0f, 0.0002f + depth);
        drawTexlistQuad(lbl_80308530[map->leftTextureList].list, &lbl_802C3C20.tileSize,
            color, map->leftTiles[3], 1, 256.0f, 256.0f, 0.0003f + depth);
        drawTexlistQuad(lbl_80308530[map->rightTextureList].list, &lbl_802C3C20.tileSize,
            color, map->rightTiles[0], 1, 512.0f, 0.0f, 0.0004f + depth);
        drawTexlistQuad(lbl_80308530[map->rightTextureList].list, &lbl_802C3C20.tileSize,
            color, map->rightTiles[1], 1, 512.0f, 256.0f, 0.0005f + depth);
        work = INTRO_C8(task);
        depth = work->banner.depth;
        color = (((u32)(s32)(255.0f * work->banner.alpha) << 24) | 0xFFFFFF);
        drawTexlistQuad(lbl_80308530[34].list, &lbl_802C3C20.bannerSize, color, 0, 1, 32.0f, 32.0f, depth);
        drawTexlistQuad(lbl_80308530[34].list, &lbl_802C3C20.bannerSize, color, 1, 1, 96.0f, 32.0f, 0.001f + depth);
        drawTexlistQuad(lbl_80308530[34].list, &lbl_802C3C20.bannerSize, color, 2, 1, 160.0f, 32.0f, 0.002f + depth);
        drawTexlistQuad(lbl_80308530[34].list, &lbl_802C3C20.bannerSize, color, 3, 1, 224.0f, 32.0f, 0.003f + depth);
        work = INTRO_C8(task);
        image = work->secondPanel.image;
        depth = work->secondPanel.depth;
        color = (((u32)(s32)(255.0f * work->secondPanel.alpha) << 24) | 0xFFFFFF);
        x = work->secondPanel.x;
        y = work->secondPanel.y;
        switch ((u16)image) {
        case 0:
            top = 20.0f + y;
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 6, 1, x, top, depth);
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 7, 1, 256.0f + x, top, 0.001f + depth);
            break;
        case 1:
            top = 20.0f + y;
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 8, 1, x, top, depth);
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 9, 1, 256.0f + x, top, 0.001f + depth);
            break;
        case 2:
            top = 20.0f + y;
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 10, 1, x, top, depth);
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 11, 1, 256.0f + x, top, 0.001f + depth);
            break;
        }
        work = INTRO_C8(task);
        image = work->firstPanel.image;
        depth = work->firstPanel.depth;
        color = (((u32)(s32)(255.0f * work->firstPanel.alpha) << 24) | 0xFFFFFF);
        x = work->firstPanel.x;
        y = work->firstPanel.y;
        switch ((u16)image) {
        case 0:
            top = 20.0f + y;
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 6, 1, x, top, depth);
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 7, 1, 256.0f + x, top, 0.001f + depth);
            break;
        case 1:
            top = 20.0f + y;
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 8, 1, x, top, depth);
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 9, 1, 256.0f + x, top, 0.001f + depth);
            break;
        case 2:
            top = 20.0f + y;
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 10, 1, x, top, depth);
            drawTexlistQuad(lbl_80308530[33].list, &lbl_802C3C20.tileSize,
                color, 11, 1, 256.0f + x, top, 0.001f + depth);
            break;
        }
    } else if (task->unk19[0] >= 11 && task->unk19[0] <= 13) {
        work = INTRO_C8(task);
        drawSpriteYCulled(lbl_80308530[35].list, &lbl_802C3C20.sprites[(u16)work->overlay.image],
            (((u32)(s32)(255.0f * work->overlay.alpha) << 24) | 0xFFFFFF), work->overlay.x, work->overlay.y, work->overlay.depth);
    }
}

/* NON_MATCHING: endingInitBackgroundOrder - pass 1: typed order-array loops change unrolling and indexed-store scheduling; 33 IDs, three zeros and 22 unlock replacements reviewed. */
void endingInitBackgroundOrder(UnkTask *task)
{
    s32 i;
    for (i = 0; i < 33; i++) INTRO_C8(task)->order[i] = i;
    for (; i < 36; i++) INTRO_C8(task)->order[i] = 0;
    for (i = 0; i < 22; i++) {
        if (shipCrewIsRecruited((s8)i) != 0)
            INTRO_C8(task)->order[i + 8] = lbl_802C3EA8[i];
        else INTRO_C8(task)->order[i + 8] = 0;
    }
}

void gfxPopClipZ(void)
{
    f32 nearValue, farValue;
    gfxClipZStackDepth = (s32)((u32)gfxClipZStackDepth - 1);
    nearValue = lbl_80308650[gfxClipZStackDepth].x;
    farValue = lbl_80308650[gfxClipZStackDepth].y;
    lbl_80347560 = nearValue;
    lbl_8034755C = farValue;
    lbl_80346788 = nearValue;
    lbl_8034678C = farValue;
    njClipZ(nearValue, farValue);
}

void gfxPushClipZ(void)
{
    s32 index = gfxClipZStackDepth;
    gfxClipZStackDepth = (s32)((u32)index + 1);
    lbl_80308650[index].x = lbl_80347560;
    lbl_80308650[index].y = lbl_8034755C;
}

void gfxSetClipZ(f32 nearValue, f32 farValue)
{
    lbl_8034678C = farValue;
    lbl_80346788 = nearValue;
    njClipZ(nearValue, farValue);
    lbl_80347560 = nearValue;
    lbl_8034755C = farValue;
}

void drawStateApplyFog(void)
{
    if (lbl_80308778[gfxDrawStateStackIndex].fogEnabled == 1 && lbl_80347564 == 1)
        fogApplyCurrentSettings();
    else fogDisableForDraw();
}

void drawStateApplyCurrent(void)
{
    drawStateApply(&lbl_80308778[gfxDrawStateStackIndex]);
}

void gfxApplyDrawState(void)
{
    njControl3D(lbl_80308750.flags);
    njSetConstantAttr(lbl_80308750.attributeAndMask, lbl_80308750.attributeOrMask);
    njColorBlendingMode(0, lbl_80308750.sourceBlend);
    njColorBlendingMode(1, lbl_80308750.destinationBlend);
    njSetConstantMaterial(lbl_80308750.constantMaterial.values);
    if (lbl_80308750.fogEnabled == 1 && lbl_80347564 == 1)
        fogApplyCurrentSettings();
    else fogDisableForDraw();
}

/* NON_MATCHING: drawStateApply - pass 1: rectangle-cache pointer lifetime and conditional backend-call scheduling differ; word copies and depth enable tests reviewed. */
void drawStateApply(const GfxDrawState *state)
{
    if (state->flags != _nj_control_3d_flag_) njControl3D(state->flags);
    if (state->attributeAndMask != _nj_constant_attr_and_ || state->attributeOrMask != _nj_constant_attr_or_)
        njSetConstantAttr(state->attributeAndMask, state->attributeOrMask);
    njColorBlendingMode(0, state->sourceBlend);
    njColorBlendingMode(1, state->destinationBlend);
    if (memEqual(&state->constantMaterial, &lbl_80308750.constantMaterial, 16) != 1) {
        lbl_80308750.constantMaterial.words[0] = state->constantMaterial.words[0];
        lbl_80308750.constantMaterial.words[1] = state->constantMaterial.words[1];
        lbl_80308750.constantMaterial.words[2] = state->constantMaterial.words[2];
        lbl_80308750.constantMaterial.words[3] = state->constantMaterial.words[3];
        njSetConstantMaterial(state->constantMaterial.values);
    }
    if (state->fogEnabled != 0 && lbl_80347564 != 0) {
        fogApplyCurrentSettings();
        lbl_80308750.fogEnabled = 1;
    } else {
        fogDisableForDraw();
        lbl_80308750.fogEnabled = 0;
    }
}

GfxDrawState *drawStateCopyCurrent(GfxDrawState *state)
{
    return njMemCopy(state, &lbl_80308778[gfxDrawStateStackIndex], 10);
}

s32 drawStatePop(GfxDrawState *state)
{
    if (gfxDrawStateStackIndex > 0) {
        if (state != 0) njMemCopy(state, &lbl_80308778[gfxDrawStateStackIndex], 10);
        gfxDrawStateStackIndex--;
        return 1;
    }
    return 0;
}

s32 drawStatePush(const GfxDrawState *state)
{
    if (gfxDrawStateStackIndex < 31) {
        gfxDrawStateStackIndex++;
        njMemCopy(&lbl_80308778[gfxDrawStateStackIndex], state, 10);
        drawStateApply(&lbl_80308778[gfxDrawStateStackIndex]);
        return 1;
    }
    return 0;
}

s32 drawStateInitConstantAttributes(GfxDrawState *state) { return drawStateInit(1, state); }
s32 drawStateInitDefault(GfxDrawState *state) { return drawStateInit(0, state); }

/* NON_MATCHING: drawStateInit - pass 1: explicit return changes GPR allocation and adds a return-register load; zero literal relocation differs; flags, all ten fields and explicit R3 return of eight reviewed. */
s32 drawStateInit(s32 mode, GfxDrawState *state)
{
    state->flags = 0x328;
    if (mode == 0) state->flags |= 4;
    else if (mode == 1) state->flags |= 0x800;
    state->attributeAndMask = 0xFFFFFFFF;
    state->attributeOrMask = 0;
    state->constantMaterial.values[0] = 0.0f;
    state->constantMaterial.values[1] = 0.0f;
    state->constantMaterial.values[2] = 0.0f;
    state->constantMaterial.values[3] = 0.0f;
    state->sourceBlend = 8;
    state->destinationBlend = 6;
    state->fogEnabled = 0;
    return 8; /* [V] R3 is explicitly set to 8 before the original blr. */
}

void gfxResetDrawState(void)
{
    gfxClipZStackDepth = 0;
    gfxDrawStateStackIndex = 0;
    drawStateInit(0, &lbl_80308778[0]);
    njControl3D(lbl_80308778[0].flags);
    njSetConstantAttr(lbl_80308778[0].attributeAndMask, lbl_80308778[0].attributeOrMask);
    njColorBlendingMode(0, lbl_80308778[0].sourceBlend);
    njColorBlendingMode(1, lbl_80308778[0].destinationBlend);
    njSetConstantMaterial(lbl_80308778[0].constantMaterial.values);
    if (lbl_80308778[0].fogEnabled == 1 && lbl_80347564 == 1)
        fogApplyCurrentSettings();
    else fogDisableForDraw();
    memCopy(&lbl_80308750, &lbl_80308778[0], 0x28);
}

s32 fn_801CAE84(void) { return 1; }
/* [V] These three original functions contain only blr; callers discard R3. */
void fn_801CAE8C(void) {}
void fn_801CAE90(void) {}
void fn_801CAE94(void) {}

void scptClearTransientVariables(void)
{
    s32 i;
    for (i = 0; i < 6; i++) lbl_80310B3C[0x3A + i] = 0;
    for (i = 0x80; i < 0x11F; i++) lbl_80310A1C[i] = 0;
}

void scptClearSavedVariables(void)
{
    u32 i;
    for (i = 0; i < 0x356; i++) lbl_80310B3C[i] = 0;
    for (i = 0; i < 0x120; i++) lbl_80310A1C[i] = 0;
}

s32 mldGetVertexChunkStride(s32 opcode)
{
    switch (opcode) {
    case 0x22: return 3;
    case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: case 0x28: return 4;
    case 0x29: return 6;
    case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x2F: return 7;
    case 0x30: return 4;
    case 0x31: case 0x32: return 5;
    case 0: case 0xFF: return (-2147483647 - 1);
    default: return 0;
    }
}

/* NON_MATCHING: mldSkipNullVertexChunks - pass 1: typed payload traversal changes cursor registers and return-tail layout; immediate and terminal descriptors reviewed. */
MldVertexChunk *mldSkipNullVertexChunks(MldVertexChunk *record)
{
    s32 stride;
    u32 opcode;
    if (record == 0) return 0;
    do {
        opcode = (u8)record->opcode;
        stride = mldGetVertexChunkStride(opcode);
        if (stride >= 0) return record;
        record = (MldVertexChunk *)(record->payload + (u16)stride);
    } while (opcode != 0xFF);
    return 0;
}

/* NON_MATCHING: mldCountChunkVertices - pass 1: structured signed-descriptor test replaces carry-based sign handling; count loads are scoped and total uses unsigned word wrap. */
s32 mldCountChunkVertices(const MldVertexChunk *record)
{
    u32 total = 0;
    u32 opcode;
    u16 skip;
    s32 stride;
    if (record == 0) return 0;
    do {
        opcode = (u8)record->opcode;
        skip = record->payloadWords;
        stride = mldGetVertexChunkStride(opcode);
        if (stride < 0) skip = (u16)stride;
        if (stride > 0) total += record->payload[0].halves.vertexCount;
        record = (const MldVertexChunk *)(record->payload + skip);
    } while (opcode != 0xFF);
    return (s32)total;
}

/* NON_MATCHING: mldCollectUniqueChunkPositions - pass 1: typed bitwise duplicate scan and payload cursor change registers and loops; mandatory zero-count iteration and capacity exits reviewed. */
s32 mldCollectUniqueChunkPositions(MldPosition *output, const MldVertexChunk *record, s32 limit)
{
    s32 stride, count, used = 0, i;
    u32 opcode;
    u16 skip;
    const MldChunkWord *vertices;
    const MldPosition *point;
    if (record == 0 || limit == 0) return 0;
    do {
        opcode = (u8)record->opcode;
        skip = record->payloadWords;
        stride = mldGetVertexChunkStride(opcode);
        if (stride < 0) skip = (u16)stride;
        if (stride > 0) {
            count = record->payload[0].halves.vertexCount;
            vertices = record->payload + 1;
            do {
                point = (const MldPosition *)vertices;
                for (i = 0; i < used; i++) {
                    if (output[i].words[0] == point->words[0] &&
                        output[i].words[1] == point->words[1] &&
                        output[i].words[2] == point->words[2]) break;
                }
                if (i == used) {
                    output[used].position.x = point->position.x;
                    output[used].position.y = point->position.y;
                    output[used].position.z = point->position.z;
                    used++;
                }
                vertices += stride;
            } while (--count > 0 && used < limit);
        }
        record = (const MldVertexChunk *)(record->payload + skip);
    } while (opcode != 0xFF && used < limit);
    return used;
}

/* NON_MATCHING: mldCopyChunkPositions - pass 1: structured payload loop changes branch layout; original final-copy-without-counter-increment behavior retained. */
s32 mldCopyChunkPositions(MldPosition *output, const MldVertexChunk *record, s32 limit)
{
    s32 stride, count, total = 0;
    u32 opcode;
    u16 skip;
    const MldChunkWord *vertices;
    const MldPosition *point;
    if (record == 0 || limit == 0) return 0;
    do {
        opcode = (u8)record->opcode;
        skip = record->payloadWords;
        stride = mldGetVertexChunkStride(opcode);
        if (stride < 0) skip = (u16)stride;
        if (stride > 0) {
            count = record->payload[0].halves.vertexCount;
            vertices = record->payload + 1;
            do {
                point = (const MldPosition *)vertices;
                output->position.x = point->position.x;
                output->position.y = point->position.y;
                output->position.z = point->position.z;
                vertices += stride;
                output++;
                /* [V] The final copy in each group does not increment R25. */
                if (--count <= 0) break;
                total++;
            } while (total < limit);
        }
        record = (const MldVertexChunk *)(record->payload + skip);
    } while (opcode != 0xFF && total < limit);
    return total;
}

s32 mldGetPolygonChunkStride(s32 opcode)
{
    switch (opcode) {
    case 0x40: case 0x49: return 1;
    case 0x41: case 0x42: return 3;
    case 0x43: return 4;
    case 0x44: case 0x45: return 6;
    case 0x46: return 3;
    case 0x47: case 0x48: case 0x4A: case 0x4B: return 5;
    case 0: case 1: case 2: case 3: case 4: case 5: case 0xFF:
        return (-2147483647 - 1);
    case 8: return -2147483647;
    default: return 0;
    }
}

/* [V] Explicit stream lengths are lha, while descriptor lengths are narrowed
 * with clrlwi 16. Keep that distinction instead of narrowing both to s16. */
/* NON_MATCHING: mldFindNextPolygonChunk - pass 1: typed signed-halfword cursor changes pointer registers; first-record skip, signed lengths and terminal match reviewed. */
s16 *mldFindNextPolygonChunk(s16 *cursor, s16 wanted)
{
    s32 stride, skip;
    u32 opcode;
    if (cursor == 0) return 0;
    opcode = (u8)*cursor++;
    stride = mldGetPolygonChunkStride(opcode);
    if (stride >= 0) skip = *cursor++;
    else skip = (u16)stride;
    cursor += skip;
    if (opcode == 0xFF) return 0;
    do {
        opcode = (u8)*cursor;
        if (wanted == (s32)opcode) return cursor;
        cursor++;
        stride = mldGetPolygonChunkStride(opcode);
        if (stride >= 0) skip = *cursor++;
        else skip = (u16)stride;
        cursor += skip;
    } while (opcode != 0xFF);
    return 0;
}

s16 *mldFindPolygonChunkInRange(s16 *cursor, s16 low, s16 high)
{
    s32 stride, skip;
    long opcode;
    if (cursor == 0) return 0;
    do {
        opcode = (u8)*cursor;
        if (low <= (s32)opcode && high >= (s32)opcode) return cursor;
        cursor++;
        stride = mldGetPolygonChunkStride(opcode);
        if (stride >= 0) skip = *cursor++;
        else skip = (u16)stride;
        cursor += skip;
    } while (opcode != 0xFF);
    return 0;
}

/* NON_MATCHING: mldFindPolygonChunk - pass 2: bounded permuter and three manual trials leave r30/r31 swapped; byte-range opcode comparison and signed lengths reviewed. */
s16 *mldFindPolygonChunk(s16 *cursor, s16 wanted)
{
    s32 opcode, stride, skip;
    if (cursor == 0) return 0;
    do {
        opcode = (u8)*cursor;
        if (wanted == opcode) return cursor;
        cursor++;
        stride = mldGetPolygonChunkStride(opcode);
        if (stride >= 0) skip = *cursor++;
        else skip = (u16)stride;
        cursor += skip;
    } while (opcode != 0xFF);
    return 0;
}

void fadeResetIdleTimer(void) { lbl_803474F4 = 0; }

/* NON_MATCHING: idleInputFadeTask - pass 1: queue-field scheduling and pooled literals differ; both fnmsubs, ordered comparisons and signed timer wrap verified. */
void idleInputFadeTask(UnkTask *task)
{
    FadeControllerInput *controller;
    GfxFadeOverlay *fade;
    f32 alpha;
    if (lbl_80347500 == 0) {
        controller = lbl_80311A60[lbl_8034757C];
        if ((controller->buttons != 0 || controller->x != 0 || controller->y != 0 ||
             controller->cx != 0 || controller->cy != 0) && lbl_80347518 == 0) {
            lbl_803474F4 = 0;
            if (fadeIdleAlpha > 0.0f) {
                alpha = -((2.0f * (1.0f / fadeIdleDuration)) - fadeIdleAlpha);
                fadeIdleAlpha = alpha;
                if (alpha < 0.0f) fadeIdleAlpha = 0.0f;
            }
            lbl_803474FC = 0;
        } else {
            lbl_803474F4 = (s32)((u32)lbl_803474F4 + 1);
            if (lbl_803474F4 >= 9000) {
                if (fadeIdleAlpha < 0.7f) {
                    alpha = fadeIdleAlpha + (1.0f / fadeIdleDuration);
                    fadeIdleAlpha = alpha;
                    if (alpha > 0.7f) fadeIdleAlpha = 0.7f;
                }
                lbl_803474FC = 1;
                lbl_803474F4 = 9000;
            } else {
                if (fadeIdleAlpha > 0.0f) {
                    alpha = -((2.0f * (1.0f / fadeIdleDuration)) - fadeIdleAlpha);
                    fadeIdleAlpha = alpha;
                    if (alpha < 0.0f) fadeIdleAlpha = 0.0f;
                }
                lbl_803474FC = 0;
            }
        }
        if (fadeIdleAlpha > 0.0f && lbl_803474F8 < 4) {
            fade = &lbl_8030E7C0[lbl_803474F8];
            fade->alpha = fadeIdleAlpha;
            fade->color = lbl_8034750C;
            fade->depth = -1.0f;
            lbl_803474F8++;
        }
    } else lbl_803474FC = 0;
}

/* NON_MATCHING: fadeDrawQueued - Fade-state staging and register allocation differ after restoring the original GQR2 byte quantization. */
void fadeDrawQueued(void)
{
    GfxDrawState state;
    u8 alpha;
    register u8 *quantized = &alpha;
    GfxFadeOverlay *fade;
    s32 count = lbl_803474F8, mode;
    u32 rgb, alphaWord;
    f32 depth;
    register f32 scaled;
    if (count > 0) {
        drawStateCopyCurrent(&state);
        state.sourceBlend = 8;
        state.destinationBlend = 6;
        state.flags &= ~0x1400U;
        state.fogEnabled = 0;
        drawStatePush(&state);
        fade = lbl_8030E7C0;
        do {
            if (fade->alpha != 0.0f) {
                rgb = fade->color & 0xFFFFFF;
                depth = priorityToDepth(fade->depth);
                lbl_80308C78[0].z = depth;
                lbl_80308C78[0].color = rgb;
                lbl_80308C78[1].z = depth;
                lbl_80308C78[1].color = rgb;
                lbl_80308C78[2].z = depth;
                lbl_80308C78[2].color = rgb;
                lbl_80308C78[3].z = depth;
                lbl_80308C78[3].color = rgb;
                if (fade->alpha == 1.0f) {
                    alphaWord = 0xFF000000;
                    mode = 0;
                } else {
                    scaled = 255.0f * fade->alpha;
                    asm { psq_st scaled, 0(quantized), 1, 2 }
                    alphaWord = (u32)alpha << 24;
                    mode = 1;
                }
                lbl_80308C78[0].color |= alphaWord;
                lbl_80308C78[1].color |= alphaWord;
                lbl_80308C78[2].color |= alphaWord;
                lbl_80308C78[3].color |= alphaWord;
                fn_80290ED4(lbl_80308C78, 4, mode);
            }
            fade++;
        } while (--count > 0);
        drawStatePop(0);
    }
    lbl_803474F8 = 0;
}

/* NON_MATCHING: fadeQueueOverlay - pass 1: typed queue indexing changes base/index registers; increment-before-write and four-entry bound reviewed. */
void fadeQueueOverlay(f32 alpha, f32 depth)
{
    GfxFadeOverlay *fade;
    s32 index;
    if (lbl_803474F8 < 4) {
        index = lbl_803474F8;
        lbl_803474F8++;
        fade = &lbl_8030E7C0[index];
        fade->alpha = alpha;
        fade->color = lbl_8034750C;
        fade->depth = depth;
    }
}

/* NON_MATCHING: fadeTaskUpdate - pass 1: typed queue insertion changes registers and pooled literals; ordered fade clamps and deferred task deletion reviewed. */
void fadeTaskUpdate(UnkTask *task)
{
    f32 duration = lbl_80347514 - 1.0f;
    f32 alpha;
    GfxFadeOverlay *fade;
    if (duration <= 0.0f) duration = 1.0f;
    lbl_80347508 = 1;
    lbl_80347504 = 1;
    if (lbl_80347518 == 1) {
        alpha = lbl_80347510 + (1.0f / duration);
        lbl_80347510 = alpha;
        if (alpha >= 1.0f) {
            lbl_80347508 = 0;
            lbl_80347510 = 1.0f;
            lbl_80347514 = 30.0f;
        }
    } else {
        alpha = lbl_80347510 - (1.0f / duration);
        lbl_80347510 = alpha;
        if (alpha <= 0.0f) {
            lbl_80347504 = 0;
            lbl_80347508 = 0;
            lbl_80347510 = 0.0f;
            lbl_80347514 = 30.0f;
        }
    }
    if (lbl_803474F8 < 4) {
        fade = &lbl_8030E7C0[lbl_803474F8];
        fade->alpha = lbl_80347510;
        fade->color = lbl_8034750C;
        fade->depth = -1.0f;
        lbl_803474F8++;
    }
    if (fadeTaskStopFlags[0] == 1) task->unk18 |= 0x40;
}

void fadeStartIn(f32 duration) { lbl_80347514 = duration; lbl_80347518 = 0; }
void fadeStartOut(f32 duration) { lbl_80347514 = duration; lbl_80347518 = 1; }
void fadeSetTransparent(void)
{
    lbl_80347518 = 0;
    lbl_80347510 = lbl_8034BCE0;
    lbl_80347508 = 0;
    lbl_80347504 = 0;
}
void fadeSetOpaque(void)
{
    lbl_80347518 = 1;
    lbl_80347510 = lbl_8034BCEC;
    lbl_80347508 = 0;
    lbl_80347504 = 1;
}
void fadeRequestTaskStop(void) { fadeTaskStopFlags[0] = 1; }
void fadeClearQueue(void) { lbl_803474F8 = 0; }
void fadeCreateTask(void) { fadeInitOverlayAndTask(); }
void fadeInitTasks(void)
{
    if (lbl_803475CC == 6 || lbl_803475CC == 7) {
        lbl_80347500 = 0;
        lbl_803474F4 = 0;
        fadeIdleAlpha = lbl_8034BCE0;
        fadeIdleDuration = lbl_8034BCE4;
        taskCreateAfterParent(lbl_803475A0, idleInputFadeTask);
    }
    fadeInitOverlayAndTask();
}
/* NON_MATCHING: fadeInitOverlayAndTask - pass 2: remaining float-pool relocations differ; original vertices, fade state and callback reviewed against all instructions. */
void fadeInitOverlayAndTask(void)
{
    f32 depth = priorityToDepth(lbl_8034BCF4);
    lbl_80347514 = 30.0f;
    lbl_80347518 = 1;
    lbl_80347510 = 1.0f;
    lbl_80347508 = 0;
    fadeTaskStopFlags[0] = 0;
    lbl_8034750C = 0xFF000000;
    lbl_80308C78[0].x = 0.0f;
    lbl_80308C78[0].y = 0.0f;
    lbl_80308C78[0].z = depth;
    lbl_80308C78[0].color = 0xFF000000;
    lbl_80308C78[1].x = 0.0f;
    lbl_80308C78[1].y = 480.0f;
    lbl_80308C78[1].z = depth;
    lbl_80308C78[1].color = 0xFF000000;
    lbl_80308C78[2].x = 640.0f;
    lbl_80308C78[2].y = 0.0f;
    lbl_80308C78[2].z = depth;
    lbl_80308C78[2].color = 0xFF000000;
    lbl_80308C78[3].x = 640.0f;
    lbl_80308C78[3].y = 480.0f;
    lbl_80308C78[3].z = depth;
    lbl_80308C78[3].color = 0xFF000000;
    lbl_803474F8 = 0;
    taskCreateAfterParent(lbl_803475A0, fadeTaskUpdate);
}
