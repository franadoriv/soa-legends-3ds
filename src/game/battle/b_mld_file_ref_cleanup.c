#include "game/battle/b_mld_file_ref_cleanup.h"

/* UNIT_STATUS: Matching */

extern void memFree(void *);

void bPruneReleasedMldFileRefs(void)
{
    bMldFileReference *fileRef = lbl_8034739C;
    bMldFileReference *releasedFileRef;

    if (fileRef == 0) {
        return;
    }
    for (;;) {
        if ((s32)fileRef->referenceCount == 0 && fileRef->modelFileId > 0) {
            bMldFileReference *next = fileRef->next;
            bMldFileReference *previous = fileRef->previous;

            if (next != 0) {
                next->previous = previous;
            }
            if (previous != 0) {
                previous->next = next;
            }
            releasedFileRef = fileRef;
            fileRef = previous;
            if (fileRef == 0) {
                if (releasedFileRef != 0) {
                    memFree(releasedFileRef);
                }
                break;
            }
        } else {
            releasedFileRef = 0;
        }
        if (fileRef->next != 0) {
            fileRef = fileRef->next;
            if (releasedFileRef != 0) {
                memFree(releasedFileRef);
            }
        } else {
            if (releasedFileRef != 0) {
                memFree(releasedFileRef);
            }
            break;
        }
    }
}
