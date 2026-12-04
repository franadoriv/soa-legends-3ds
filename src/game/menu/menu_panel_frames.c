#include "game/menu/menu_panel_frames.h"
#include "game/memory.h"
#include "game/system/mem_string.h"
#include "game/system/mem_tracked.h"

extern void *lbl_803470E8;
extern void *lbl_803470F0;
extern void *lbl_803470F4;
extern mldContainer *lbl_80347614;

extern menuPanelSpriteImage *spriteImageArchiveGetImage(void *, s32);
extern void spriteDrawImageQuadsWithStateDefaultTexture(menuPanelSpriteImage *, f32, f32, f32, f32, s32, s32, s32);
extern void spriteDrawFieldImageTilesWithState(menuPanelSpriteImage *, f32, f32, f32, f32, s32, s32);
extern void mapEnqueueDrawRequest(menuPanelSpriteImage *, f32, f32, f32, s32);
extern void spriteDrawImageQuadsFineDepthDefaultTexture(menuPanelSpriteImage *, f32, f32, f32, f32, s32, s32, s32);
extern void spriteDrawFieldImageTilesFineDepthWithState(menuPanelSpriteImage *, f32, f32, f32, f32, s32, s32);
extern void spriteDrawImageTilesWithState(menuPanelSpriteImage *, f32, f32, f32, f32, f32, f32, s32, s32, void *);
extern void spriteImageArchiveReleaseCache(void *);
extern void spriteImageArchiveInitFromBuffer(void *, void *);
extern void texListRelease(void *, s32);
extern void texLoadTexList(void *);

/* [V] Owned resource paths, implicit inter-string padding and the final zero byte. */
const char scptDiscoveryPanelArchivePath[0x19] = "/field/HrsBin_Hakken.mll";
const char scptTitleListArchivePath[0x13] = "/field/ln_test.mll";
__declspec(section ".rodata") const u8 gap_04_802B13CF_rodata = 0;

/* [V] MWCC emits tentative small-data definitions in reverse source order. */
mldContainer *scptTitleListTextureContainer;
mllArchive *scptTitleListArchive;
void *scptTitleListImages;
mllArchive *scptDiscoveryPanelArchive;
void *scptDiscoveryPanelQuadImages;
void *scptDiscoveryPanelTileImages;

/* [V] Numeric expressions below generate the complete owned .sdata2 pool. */
#define DRAW_RECORD(handle, index, offsetX, offsetY, mode) \
    image = spriteImageArchiveGetImage(handle, index); \
    image->x = params->x + (offsetX); \
    image->y = params->y + (offsetY); \
    spriteDrawImageQuadsWithStateDefaultTexture(image, depth, 0.0f, params->brightness, params->alpha, 0, 0, mode)
#define DRAW_FOUR() \
    DRAW_RECORD(lbl_803470F0, 0x51, 0, 0, 1); \
    depth += 10.0f; \
    DRAW_RECORD(lbl_803470E8, 7, 0, 0, 0); \
    depth += 100.0f; \
    DRAW_RECORD(lbl_803470F0, 0x54, 0, 0, 1); \
    depth += 20.0f; \
    image = spriteImageArchiveGetImage(lbl_803470F4, 0x47); \
    image->x = params->x; \
    image->y = params->y; \
    spriteDrawFieldImageTilesWithState(image, depth, 0.0f, params->brightness, params->alpha, 0, 0); \
    depth += 20.0f

f32 statusMenuDrawDiscoveryDetailFrame(menuPanelDrawParams *params)
{
    f32 depth = params->depth;
    menuPanelSpriteImage *image;
    DRAW_FOUR();
    return depth;
}

f32 statusMenuDrawDiscoveryListFrame(menuPanelDrawParams *params)
{
    return statusMenuDrawJournalListFrame(params);
}

f32 statusMenuDrawJournalDetailFrame(menuPanelDrawParams *params)
{
    f32 depth = params->depth;
    menuPanelSpriteImage *image;
    DRAW_FOUR();
    return depth;
}

f32 statusMenuDrawJournalListFrame(menuPanelDrawParams *params)
{
    f32 depth = params->depth;
    menuPanelSpriteImage *image;
    DRAW_RECORD(lbl_803470F0, 0x50, 0, 0, 1);
    depth += 10.0f;
    DRAW_RECORD(lbl_803470E8, 6, 0, 0, 0);
    depth += 100.0f;
    DRAW_RECORD(lbl_803470F0, 0x53, 0, 0, 1);
    depth += 20.0f;
    image = spriteImageArchiveGetImage(lbl_803470F4, 0x46);
    image->x = params->x + 0x20;
    image->y = params->y + 0x1F;
    spriteDrawFieldImageTilesWithState(image, depth, 0.0f, params->brightness, params->alpha, 0, 0);
    depth += 20.0f;
    DRAW_RECORD(lbl_803470F0, 0x70, 0x1D0, -0x1B, 1);
    depth += 20.0f;
    return depth;
}

f32 scptDrawDiscoveryPanelFrame(menuPanelDrawParams *params)
{
    f32 depth = params->depth;
    menuPanelSpriteImage *image;
    image = spriteImageArchiveGetImage(scptDiscoveryPanelQuadImages, 1);
    image->x = params->x;
    image->y = params->y;
    mapEnqueueDrawRequest(image, depth, params->brightness, params->alpha, 1);
    depth += 0.010000001f;
    image = spriteImageArchiveGetImage(scptDiscoveryPanelQuadImages, 3);
    image->x = params->x;
    image->y = params->y;
    spriteDrawImageQuadsFineDepthDefaultTexture(image, depth, 0.0f, params->brightness, params->alpha, 0, 0, 1);
    depth += 0.010000001f;
    depth += 0.002f;
    image = spriteImageArchiveGetImage(scptDiscoveryPanelTileImages, 1);
    image->x = params->x;
    image->y = params->y;
    spriteDrawFieldImageTilesFineDepthWithState(image, depth, 0.0f, params->brightness, params->alpha, 0, 0);
    depth += 0.002f;
    return depth;
}

void scptReleaseDiscoveryPanelResources(void)
{
    if (scptDiscoveryPanelQuadImages != 0) spriteImageArchiveReleaseCache(scptDiscoveryPanelQuadImages);
    if (scptDiscoveryPanelTileImages != 0) spriteImageArchiveReleaseCache(scptDiscoveryPanelTileImages);
    if (lbl_80347614 != 0) {
        texListRelease(lbl_80347614->records->textures, 1);
        memFree(lbl_80347614);
        lbl_80347614 = 0;
    }
    if (scptDiscoveryPanelArchive != 0) {
        memFree(scptDiscoveryPanelArchive);
        scptDiscoveryPanelArchive = 0;
    }
}

mllArchive *scptLoadDiscoveryPanelResources(void)
{
    return scptLoadDiscoveryPanelArchive();
}

mllArchive *scptLoadDiscoveryPanelArchive(void)
{
    void *entrySource;
    u32 archiveSize;
    void *textureBuffer;
    u32 textureSize;
    void *entryData;
    scptDiscoveryPanelArchive = mllLoadFile(scptDiscoveryPanelArchivePath);
    textureSize = mllGetEntrySize(scptDiscoveryPanelArchive, 2);
    archiveSize = mllCalcTotalSize(scptDiscoveryPanelArchive);
    textureBuffer = fn_801E1C7C(textureSize);
    entrySource = mllGetEntryData(scptDiscoveryPanelArchive, 2);
    entryData = entrySource;
    memCopy(textureBuffer, entryData, textureSize);
    scptDiscoveryPanelArchive = fn_801E1584(scptDiscoveryPanelArchive, archiveSize - textureSize);
    lbl_80347614 = mldLoadTexturesAndRelocate(textureBuffer);
    texLoadTexList(lbl_80347614->records->textures);
    scptDiscoveryPanelQuadImages = fn_801E1C7C(0x14);
    entryData = mllGetEntryData(scptDiscoveryPanelArchive, 0);
    spriteImageArchiveInitFromBuffer(scptDiscoveryPanelQuadImages, entryData);
    scptDiscoveryPanelTileImages = fn_801E1C7C(0x14);
    entryData = mllGetEntryData(scptDiscoveryPanelArchive, 1);
    spriteImageArchiveInitFromBuffer(scptDiscoveryPanelTileImages, entryData);
    return scptDiscoveryPanelArchive;
}

f32 scptDrawTitleListFrame(f32 xOffset, f32 alpha)
{
    f32 depth = -2.0f;
    menuPanelSpriteImage *image;
    s32 pixelOffset;
    s32 imageIndex;
    image = spriteImageArchiveGetImage(scptTitleListImages, 0);
    image->x = (s32)image->x + (pixelOffset = (s32)xOffset);
    spriteDrawImageQuadsFineDepthDefaultTexture(image, -2.0f, 0.0f, 1.0f, alpha, 0, 0, 1);
    image->x = (s32)image->x - pixelOffset;
    depth += 0.010000001f;
    image = spriteImageArchiveGetImage(scptTitleListImages, 1);
    image->x = (s32)image->x + pixelOffset;
    spriteDrawImageQuadsFineDepthDefaultTexture(image, depth, 0.0f, 1.0f, alpha, 0, 0, 1);
    image->x = (s32)image->x - pixelOffset;
    depth += 0.010000001f;
    for (imageIndex = 2; imageIndex < 10; imageIndex++) {
        image = spriteImageArchiveGetImage(scptTitleListImages, imageIndex);
        image->x = (s32)image->x + pixelOffset;
        spriteDrawImageTilesWithState(image, 1.0f, 1.0f, depth, 0.0f, 1.0f, alpha, 0, 0,
                    scptTitleListTextureContainer->records->textures);
        image->x = (s32)image->x - pixelOffset;
        depth += 0.010000001f;
    }
    return depth;
}

void scptReleaseTitleListResources(void)
{
    if (scptTitleListImages != 0) {
        spriteImageArchiveReleaseCache(scptTitleListImages);
        memFree(scptTitleListImages);
        scptTitleListImages = 0;
    }
    texListRelease(scptTitleListTextureContainer->records->textures, 0);
    memFree(scptTitleListTextureContainer);
    scptTitleListTextureContainer = 0;
    memFree(scptTitleListArchive);
    scptTitleListArchive = 0;
}

void scptLoadTitleListResources(void)
{
    u32 archiveSize;
    void *entrySource;
    void *textureBuffer;
    u32 textureSize;
    void *entryData;
    scptTitleListArchive = mllLoadFile(scptTitleListArchivePath);
    textureSize = mllGetEntrySize(scptTitleListArchive, 1);
    archiveSize = mllCalcTotalSize(scptTitleListArchive);
    textureBuffer = fn_801E1C7C(textureSize);
    entryData = mllGetEntryData(scptTitleListArchive, 1);
    memCopy(textureBuffer, entryData, textureSize);
    scptTitleListArchive = fn_801E1584(scptTitleListArchive, archiveSize - textureSize);
    scptTitleListTextureContainer = mldLoadTexturesAndRelocate(textureBuffer);
    texLoadTexList(scptTitleListTextureContainer->records->textures);
    scptTitleListImages = fn_801E1C7C(0x14);
    entrySource = mllGetEntryData(scptTitleListArchive, 0);
    entryData = entrySource;
    spriteImageArchiveInitFromBuffer(scptTitleListImages, entryData);
}
