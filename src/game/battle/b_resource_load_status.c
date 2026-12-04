#include "game/battle/b_resource_load_status.h"

/* UNIT_STATUS: Matching */

s32 bAreResourceRequestsLoaded(void)
{
    bResourceFileRequest *request = lbl_80347398;

    while (request->fileId > 0) {
        if (request->fileData == 0) {
            return 0;
        }
        request++;
    }
    return !(lbl_8030A10C.flags & 0x80000000);
}
