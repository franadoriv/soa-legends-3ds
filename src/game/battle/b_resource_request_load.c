#include "game/battle/b_resource_request_load.h"

/* UNIT_STATUS: Matching */

extern s32 mldBuildFileNameFromId(s32, char *);
extern char *strcpy(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern u8 bParseResourceFileName(char *, s32 *);
extern void *fioRequestLoad(char *);
extern s32 fioIsLoadDone(void *);
extern void *fioTakeLoadedData(void *);
extern u32 aramFindCachedFileIndex(char *);
extern void *aramLoadEntry(s32);

extern const char lbl_802B069C[];
__declspec(section ".sdata2") extern const char lbl_803489E8[];
__declspec(section ".sdata2") extern const char lbl_803489F0[];

typedef char bResourceRequestFileSizeCheck[(sizeof(bResourceLoadRequestView) == 0x1C) ? 1 : -1];
typedef char bResourceRequestLoaderWorkSizeCheck[(sizeof(bResourceLoadWorkView) == 0xAC) ? 1 : -1];
typedef char bResourceRequestLoaderGlobalSizeCheck[(sizeof(bStdCacheLoaderContextView) == 0x1D0) ? 1 : -1];

void bLoadResourceRequestsTask(UnkTask *task)
{
    char fullPath[0x40];
    char directory[0x20];
    s32 resourceId;
    bResourceLoadWorkView *loaderWork = task->unk24;

    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        if (loaderWork->requests[loaderWork->requestIndex].fileId > 0) {
            if (mldBuildFileNameFromId(loaderWork->requests[loaderWork->requestIndex].fileId, loaderWork->fileName) == 0) {
                strcpy(loaderWork->fileName, loaderWork->requests[loaderWork->requestIndex].fileName);
            }
            {
                u32 aramIndex = aramFindCachedFileIndex(loaderWork->fileName);

                if (aramIndex != (u32)-1) {
                    void *cachedData = aramLoadEntry(aramIndex);

                    if (cachedData != 0) {
                        loaderWork->requests[loaderWork->requestIndex].fileData = cachedData;
                        loaderWork->requestIndex++;
                        break;
                    }
                }
            }
            switch (bParseResourceFileName(loaderWork->fileName, &resourceId)) {
            default:
            case 0:
                sprintf(directory, lbl_802B069C);
                break;
            case 1:
                switch (resourceId / 100000) {
                case 99:
                    sprintf(directory, lbl_802B069C);
                    break;
                default:
                    sprintf(directory, lbl_803489E8);
                    break;
                }
                break;
            case 2:
            case 3:
                sprintf(directory, lbl_803489E8);
                break;
            }
            sprintf(fullPath, lbl_803489F0, directory, loaderWork->fileName);
            loaderWork->loadRequest = fioRequestLoad(fullPath);
            loaderWork->requestIndex++;
            task->unk19[0] = 2;
        } else {
            task->unk19[0] = 4;
        }
        break;
    case 2:
        if (fioIsLoadDone(loaderWork->loadRequest) == 1) {
            loaderWork->requests[loaderWork->requestIndex - 1].fileData = fioTakeLoadedData(loaderWork->loadRequest);
            task->unk19[0] = 1;
        }
        break;
    case 4:
        lbl_8030A10C.flags &= 0x7FFFFFFF;
        task->unk18 |= 0x40;
        break;
    }
}
