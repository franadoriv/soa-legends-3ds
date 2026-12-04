#include "game/battle/b_std_cache_loader.h"

/* UNIT_STATUS: Matching */

extern s32 mldBuildFileNameFromId(s32, char *);
extern char *strcpy(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern u8 bParseResourceFileName(char *, s32 *);
extern void *fioRequestLoad(char *);
extern s32 fioIsLoadDone(void *);
extern void *fioTakeLoadedData(void *);
extern void *bStdUnpackFileEntries(void *);

extern const char lbl_802B069C[];
__declspec(section ".sdata2") extern const char lbl_803489E8[];
__declspec(section ".sdata2") extern const char lbl_803489F0[];

typedef char bResourceLoadRequestViewSizeCheck[(sizeof(bResourceLoadRequestView) == 0x1C) ? 1 : -1];
typedef char bResourceLoadWorkViewSizeCheck[(sizeof(bResourceLoadWorkView) == 0xAC) ? 1 : -1];
typedef char bStdCacheLoaderContextViewSizeCheck[(sizeof(bStdCacheLoaderContextView) == 0x1D0) ? 1 : -1];

void bLoadStdCacheTask(UnkTask *task)
{
    char path[0x40];
    char prefix[0x20];
    s32 resourceId;
    bResourceLoadWorkView *work = task->unk24;

    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        if (work->requests[work->requestIndex].fileId > 0) {
            if (mldBuildFileNameFromId(work->requests[work->requestIndex].fileId, work->fileName) == 0) {
                strcpy(work->fileName, work->requests[work->requestIndex].fileName);
            }
            switch (bParseResourceFileName(work->fileName, &resourceId)) {
            default:
            case 0:
                sprintf(prefix, lbl_802B069C);
                break;
            case 1:
                switch (resourceId / 100000) {
                case 99:
                    sprintf(prefix, lbl_802B069C);
                    break;
                default:
                    sprintf(prefix, lbl_803489E8);
                    break;
                }
                break;
            case 2:
            case 3:
                sprintf(prefix, lbl_803489E8);
                break;
            }
            sprintf(path, lbl_803489F0, prefix, work->fileName);
            work->loadRequest = fioRequestLoad(path);
            work->requestIndex++;
            task->unk19[0] = 2;
        } else {
            task->unk19[0] = 4;
        }
        break;
    case 2:
        if (fioIsLoadDone(work->loadRequest) == 1) {
            work->requests[work->requestIndex - 1].fileData = fioTakeLoadedData(work->loadRequest);
            if (work->requestIndex - 1 < 12) {
                void *cachedEntries = bStdUnpackFileEntries(work->requests[work->requestIndex - 1].fileData);

                lbl_8030A10C.cachedEntries[work->requestIndex - 1] = cachedEntries;
                lbl_8030A10C.cachedResourceIds[work->requestIndex - 1] = work->requests[work->requestIndex - 1].resourceId;
            }
            task->unk19[0] = 1;
        }
        break;
    case 4:
        lbl_8030A10C.flags &= 0x7FFFFFFF;
        task->unk18 |= 0x40;
        break;
    }
}
