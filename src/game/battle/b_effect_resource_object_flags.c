#include "game/battle/b_effect_resource_object_flags.h"

/* [V] Eight-byte zero-filled contribution; only the first word is accessed. */
u32 bEffectSavedResourceObjectFlags[2];
extern u32 lbl_80346748;
/* [V] Detached table remains external after the documented link-order test. */
extern bEffectDrawFlagsEntry lbl_802DC1F8[];

static inline s32 bEffectLookupObjectFlagsOverride(s32 mldFileId)
{
    bEffectDrawFlagsEntry *entry = lbl_802DC1F8;
    s32 index = 0;
    s32 objectFlags = -1;
    do {
        if (mldFileId == entry->mldFileId) {
            objectFlags = lbl_802DC1F8[index].objectFlags;
            break;
        }
        entry++;
        index++;
    } while (entry->mldFileId != -1);
    return objectFlags;
}

static inline s32 bEffectIsZeroFlagsException(s32 mldFileId)
{
    s32 isException = 0;
    switch (mldFileId) {
    case 103608: case 103609: case 103612:
    case 105401: case 105402: case 105403: case 105404:
    case 105419: case 1503200: case 1530511:
    case 7730500: case 7730501: case 7730502: case 7730503: case 7730504:
        isException = 1;
        break;
    }
    return isException;
}

void bEffectOverrideResourceObjectFlags(s32 enableOverride, UnkTask *task)
{
    if (enableOverride != 0) {
        bEffectSavedResourceObjectFlags[0] = lbl_80346748;
        if (103900 <= ((bEffectDrawFlagsWork *)task->unk24)->mldFileId &&
            ((bEffectDrawFlagsWork *)task->unk24)->mldFileId <= 103999) lbl_80346748 = 0;
        else if (104700 <= ((bEffectDrawFlagsWork *)task->unk24)->mldFileId &&
            ((bEffectDrawFlagsWork *)task->unk24)->mldFileId <= 104799) lbl_80346748 = 0;
        else {
            if (bEffectIsZeroFlagsException(((bEffectDrawFlagsWork *)task->unk24)->mldFileId)) lbl_80346748 = 0;
            else if (5200000 <= ((bEffectDrawFlagsWork *)task->unk24)->mldFileId &&
                ((bEffectDrawFlagsWork *)task->unk24)->mldFileId <= 5200999) lbl_80346748 = 0x20000000;
            else lbl_80346748 = 0x85000;
        }
        {
            bEffectDrawFlagsWork *drawFlagsWork = task->unk24;
            if (drawFlagsWork->objectFlagsOverride == -1) drawFlagsWork->objectFlagsOverride = bEffectLookupObjectFlagsOverride(drawFlagsWork->mldFileId);
        }
        {
            bEffectDrawFlagsWork *drawFlagsWork = task->unk24;
            if (drawFlagsWork->objectFlagsOverride != -1) lbl_80346748 = drawFlagsWork->objectFlagsOverride;
        }
    } else lbl_80346748 = bEffectSavedResourceObjectFlags[0];
}
