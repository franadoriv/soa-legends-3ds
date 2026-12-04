#include "game/battle/b_resource_cleanup.h"
#include "game/memory.h"

/* UNIT_STATUS: Matching */

/* [V] Signed count, pointer-array starts, strides and complete 0x504-byte
 * external bank extent checked against the reference and its symbol size.
 * [I] Ownership labels describe the observed free versus clear operations. */
extern struct {
    s16 fileCount;
    u8 unk2[0x402];
    void *loadedData[32];
    void *loadRequests[32];
} lbl_803098C8;

void bReleasePreloadedResources(void)
{
    s32 fileIndex;

    for (fileIndex = 0; fileIndex < lbl_803098C8.fileCount; fileIndex++) {
        if (lbl_803098C8.loadedData[fileIndex]) {
            memFreeStatic(lbl_803098C8.loadedData[fileIndex]);
            lbl_803098C8.loadedData[fileIndex] = 0;
        }
    }
    for (fileIndex = 0; fileIndex < 32; fileIndex++) {
        if (lbl_803098C8.loadRequests[fileIndex]) lbl_803098C8.loadRequests[fileIndex] = 0;
    }
}
