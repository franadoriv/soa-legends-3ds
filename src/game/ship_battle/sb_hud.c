#include "game/ship_battle/sb_hud.h"
#include "game/memory.h"
#include "game/system/mem_string.h"

extern sbHudMldContainerView *lbl_80346EF0;
extern sbHudMldContainerView *lbl_80346EF4;
extern sbHudMldContainerView *lbl_80346EF8;
extern void *lbl_80346EFC;
extern void *lbl_80346F00;
extern void *lbl_80346F04;
extern void *lbl_80346F08;
extern void *lbl_80346F0C;

extern void spriteDrawImageTilesWithAngleUnits(s32, f32, f32, f32, f32, s32, s32, f32, f32, void *);
extern void spriteImageArchiveReleaseCache(void *);
extern void spriteImageArchiveInitFromBuffer(void *, void *);
extern void texListRelease(void *, s32);
extern void texLoadTexList(void *);
extern sbHudMldContainerView *mldLoadTexturesAndRelocate(void *);
extern void *fn_801E1584(void *, u32);
extern void *mllLoadFile(const char *);
extern u32 mllGetEntrySize(void *, s32);
extern void *mllGetEntryData(void *, s32);
extern u32 mllCalcTotalSize(void *);

extern void sbMenuBackdropRequestDestroy(void);
extern void sbMenuStatusRequestDestroy(void);
extern void sbMenuGaugeRequestDestroy(void);
extern void sbCommandGridRequestDestroy(void);
extern void sbHudMenuRequestDestroy(void);
extern void sbHudResultsRequestDestroy(void);
extern void sbHudMessageRequestDestroy(void);
extern void sbCommandListRequestDestroy(void);
extern void sbCommandRingRequestDestroy(void);
extern void sbSpiritGaugeRequestDestroy(void);
extern void sbSpiritGaugeCreateTask(void);
extern void sbCommandRingCreateTask(void);
extern void sbCommandListCreateTask(void);
extern void sbHudMessageCreateTask(void);
extern void sbHudResultsCreateTask(void);
extern void sbHudMenuCreateTask(void);
extern void sbCommandGridCreateTask(void);
extern void sbMenuGaugeCreateTask(void);
extern void sbMenuStatusCreateTask(void);
extern void sbMenuBackdropCreateTask(void);

/* [V] The sole owned path literal; its size includes the original extra NUL. */
const char sbHudArchivePath[0x16] = "/field/HrsBin_sbp.mll";

void sbHudDrawGaugeImage(sbHudDrawParams *params)
{
    spriteDrawImageTilesWithAngleUnits(params->image, 1.0f, 1.0f, params->depth, params->angle,
                params->drawFlags, params->blendMode, params->brightness, params->alpha,
                lbl_80346EF8->records->textureList);
}

void sbHudDrawStatusImage(sbHudDrawParams *params)
{
    spriteDrawImageTilesWithAngleUnits(params->image, 1.0f, 1.0f, params->depth, params->angle,
                params->drawFlags, params->blendMode, params->brightness, params->alpha,
                lbl_80346EF4->records->textureList);
}

void sbHudDrawCommandImage(sbHudDrawParams *params)
{
    spriteDrawImageTilesWithAngleUnits(params->image, 1.0f, 1.0f, params->depth, params->angle,
                params->drawFlags, params->blendMode, params->brightness, params->alpha,
                lbl_80346EF0->records->textureList);
}

void sbHudRelease(void)
{
    sbMenuBackdropRequestDestroy();
    sbMenuStatusRequestDestroy();
    sbMenuGaugeRequestDestroy();
    sbCommandGridRequestDestroy();
    sbHudMenuRequestDestroy();
    sbHudResultsRequestDestroy();
    sbHudMessageRequestDestroy();
    sbCommandListRequestDestroy();
    sbCommandRingRequestDestroy();
    sbSpiritGaugeRequestDestroy();
    sbHudReleaseResources();
}

void sbHudInit(void)
{
    sbHudLoadResources();
    sbSpiritGaugeCreateTask();
    sbCommandRingCreateTask();
    sbCommandListCreateTask();
    sbHudMessageCreateTask();
    sbHudResultsCreateTask();
    sbHudMenuCreateTask();
    sbCommandGridCreateTask();
    sbMenuGaugeCreateTask();
    sbMenuStatusCreateTask();
    sbMenuBackdropCreateTask();
}

void sbHudReleaseResources(void)
{
    if (lbl_80346EFC != 0) {
        spriteImageArchiveReleaseCache(lbl_80346EFC);
    }
    if (lbl_80346F00 != 0) {
        spriteImageArchiveReleaseCache(lbl_80346F00);
    }
    if (lbl_80346F04 != 0) {
        spriteImageArchiveReleaseCache(lbl_80346F04);
    }
    if (lbl_80346F08 != 0) {
        spriteImageArchiveReleaseCache(lbl_80346F08);
    }
    if (lbl_80346EF0 != 0) {
        texListRelease(lbl_80346EF0->records->textureList, 1);
        memFree(lbl_80346EF0);
        lbl_80346EF0 = 0;
    }
    if (lbl_80346EF4 != 0) {
        texListRelease(lbl_80346EF4->records->textureList, 1);
        memFree(lbl_80346EF4);
        lbl_80346EF4 = 0;
    }
    if (lbl_80346EF8 != 0) {
        texListRelease(lbl_80346EF8->records->textureList, 1);
        memFree(lbl_80346EF8);
        lbl_80346EF8 = 0;
    }
    if (lbl_80346F0C != 0) {
        memFree(lbl_80346F0C);
        lbl_80346F0C = 0;
    }
}

/* NON_MATCHING: sbHudLoadResources - Temporary-lifetime and declaration-order probes leave different register allocation and two omitted move instructions; all resource operations and unchecked failure paths follow the reference. */
void sbHudLoadResources(void)
{
    u32 removedBytes, entrySize, archiveSize;
    void *entryCopy;

    lbl_80346F0C = mllLoadFile(sbHudArchivePath);
    removedBytes = mllGetEntrySize(lbl_80346F0C, 6);
    archiveSize = mllCalcTotalSize(lbl_80346F0C);
    entryCopy = fn_801E1C7C(removedBytes);
    memCopy(entryCopy, mllGetEntryData(lbl_80346F0C, 6), removedBytes);
    lbl_80346F0C = fn_801E1584(lbl_80346F0C, archiveSize - removedBytes);
    lbl_80346EF8 = mldLoadTexturesAndRelocate(entryCopy);
    texLoadTexList(lbl_80346EF8->records->textureList);

    entrySize = mllGetEntrySize(lbl_80346F0C, 5);
    archiveSize = mllCalcTotalSize(lbl_80346F0C) - removedBytes;
    entryCopy = fn_801E1C7C(entrySize);
    memCopy(entryCopy, mllGetEntryData(lbl_80346F0C, 5), entrySize);
    lbl_80346F0C = fn_801E1584(lbl_80346F0C, archiveSize - entrySize);
    removedBytes += entrySize;
    lbl_80346EF4 = mldLoadTexturesAndRelocate(entryCopy);
    texLoadTexList(lbl_80346EF4->records->textureList);

    entrySize = mllGetEntrySize(lbl_80346F0C, 4);
    archiveSize = mllCalcTotalSize(lbl_80346F0C) - removedBytes;
    entryCopy = fn_801E1C7C(entrySize);
    memCopy(entryCopy, mllGetEntryData(lbl_80346F0C, 4), entrySize);
    lbl_80346F0C = fn_801E1584(lbl_80346F0C, archiveSize - entrySize);
    lbl_80346EF0 = mldLoadTexturesAndRelocate(entryCopy);
    texLoadTexList(lbl_80346EF0->records->textureList);

    lbl_80346EFC = fn_801E1C7C(0x14);
    spriteImageArchiveInitFromBuffer(lbl_80346EFC, mllGetEntryData(lbl_80346F0C, 0));
    lbl_80346F00 = fn_801E1C7C(0x14);
    spriteImageArchiveInitFromBuffer(lbl_80346F00, mllGetEntryData(lbl_80346F0C, 1));
    lbl_80346F04 = fn_801E1C7C(0x14);
    spriteImageArchiveInitFromBuffer(lbl_80346F04, mllGetEntryData(lbl_80346F0C, 2));
    lbl_80346F08 = fn_801E1C7C(0x14);
    spriteImageArchiveInitFromBuffer(lbl_80346F08, mllGetEntryData(lbl_80346F0C, 3));
}
