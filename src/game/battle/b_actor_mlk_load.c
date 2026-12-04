#include "game/battle/b_actor_mlk_load.h"

/* [V] Text matches, but a native link fails the original SHA-1.
 * The owned string section is aligned to8 instead of the reference4.
 * Keep the generated fallback; see the retained native-check evidence. */
#include "game/system/game_util.h"

extern UnkTask *lbl_803475A8;
extern s32 strcmp(const char *, const char *);
extern char *strcpy(char *, const char *);
extern bMlkPackage *aramLoadEntry(s32);
extern void bActorQueueOpponentMlkFiles(void);
extern void bActorQueuePartySpecialMlkFiles(void);

const char bSharedMlkFileName[] = "JOUCHU.MLK";

static void find_or_add(bResourceFileRequest *requests, const char *fileName)
{
    s16 requestIndex = 0;

    while (requests[requestIndex].fileId > 0) {
        if (strcmp(fileName, requests[requestIndex].fileName) == 0) {
            return;
        }
        requestIndex++;
        if (requestIndex >= 128) {
            return;
        }
    }
    strcpy(requests[requestIndex].fileName, fileName);
    requests[requestIndex].fileId = 9999999;
    requests[requestIndex].fileData = 0;
    requests[requestIndex].resourceId = 0;
    requests[requestIndex + 1].fileId = -1;
}

static s32 acquire_loader(void)
{
    if (lbl_8030A10C.flags & 0x80000000) {
        return 0;
    }
    lbl_8030A10C.flags |= 0x80000000;
    return 1;
}

void bTryStartActorMlkLoad(s8 skipSharedMlk, s32 processAllEntries)
{
    UnkTask *loaderTask;

    lbl_80347398->fileId = -1;
    if (skipSharedMlk == 0) {
        find_or_add(lbl_80347398, bSharedMlkFileName);
        lbl_80347398->fileData = aramLoadEntry(7);
    }
    bActorQueueOpponentMlkFiles();
    bActorQueuePartySpecialMlkFiles();
    if (acquire_loader()) {
        loaderTask = taskCreateAfterCurrent(lbl_803475A8, bLoadQueuedMlkTask);
        memAllocFilled(&loaderTask->unk24, sizeof(bMlkLoaderWork), 0);
        ((bMlkLoaderWork *)loaderTask->unk24)->requests = lbl_80347398;
        ((bMlkLoaderWork *)loaderTask->unk24)->processAllEntries = processAllEntries;
    }
}
