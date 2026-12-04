#include "game/battle/b_party_mlk.h"
#include "game/system/game_util.h"

extern UnkTask *lbl_803475A8;
extern s32 bActionGetPartyMlkIndex(void);
extern s32 sprintf(char *, const char *, ...);
extern s32 strcmp(const char *, const char *);
extern char *strcpy(char *, const char *);

const char bPartyMlkFileNameFormat[] = "PCP%02d.MLK";

static void find_or_add(bResourceFileRequest *requests, char *fileName)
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

/* [V] Matches with the 64-bit local found by tools/permute.py (2026-11-03); only its low byte is
 * used. [I] The original declaration is unknown. */
void bRequestPartyMlkLoad(void)
{
    char fileName[0x10];
    UnkTask *loadTask;
    unsigned long long partyMlkIndex;

    lbl_80347398->fileId = -1;
    partyMlkIndex = bActionGetPartyMlkIndex();
    sprintf(fileName, bPartyMlkFileNameFormat, (s8)partyMlkIndex);
    find_or_add(lbl_80347398, fileName);
    if (acquire_loader()) {
        loadTask = taskCreateAfterCurrent(lbl_803475A8, bLoadQueuedMlkTask);
        memAllocFilled(&loadTask->unk24, sizeof(bMlkLoaderWork), 0);
        ((bMlkLoaderWork *)loadTask->unk24)->requests = lbl_80347398;
        ((bMlkLoaderWork *)loadTask->unk24)->processAllEntries = 0;
    }
}
