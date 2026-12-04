#include "game/battle/b_mld_resource_init.h"

/* UNIT_STATUS: Matching */

extern void *fn_801E1C7C(u32);
extern void *memset(void *, s32, u32);
extern s32 memAllocFilled(void **, u32, s32);

typedef char bMldInitFileRequestSizeCheck[(sizeof(bResourceFileRequestView) == 28) ? 1 : -1];
typedef char bMldInitFileReferenceSizeCheck[(sizeof(bMldFileReference) == 20) ? 1 : -1];
typedef char bMldInitResourceEntrySizeCheck[(sizeof(bMldResourceEntry) == 68) ? 1 : -1];
typedef char bMldInitLoadContextSizeCheck[(sizeof(bMldLoadContextView) == 464) ? 1 : -1];

void bInitMldResourceStorage(void)
{
    lbl_803473A0 = fn_801E1C7C(sizeof(bMldResourceEntry));
    memset(lbl_803473A0, 0, sizeof(bMldResourceEntry));
    lbl_8030A10C.unk0 = 0x100;
    lbl_8034739C = fn_801E1C7C(sizeof(bMldFileReference));
    memset(lbl_8034739C, 0, sizeof(bMldFileReference));
    lbl_8034739C->modelFileId = -1;
    memAllocFilled((void **)&lbl_80347398, 0xE00, 0);
    lbl_80347398->fileId = -1;
}
