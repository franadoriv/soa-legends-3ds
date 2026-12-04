#include "game/battle/b_mlk_entry_validation.h"



/* NON_MATCHING: bMlkHasUniqueResourceIds - pass 1: Two typed duplicate-scan forms retain different register allocation; both loop bounds and comparisons were reviewed against all 33 target instructions. */
s32 bMlkHasUniqueResourceIds(bMlkPackage *package)
{
    s16 entryCount;
    s16 comparisonIndex;
    s16 entryIndex;
    bMlkEntry *entries;
    bMlkEntry *comparisonEntry;
    bMlkEntry *entry;
    u32 resourceId;

    entryCount = package->entryCount;
    entries = package->entries;
    if (entryCount <= 1) {
        return 1;
    }
    entry = entries;
    for (entryIndex = 0; entryIndex < entryCount - 1; entry++, entryIndex++) {
        comparisonIndex = entryIndex + 1;
        resourceId = entry->resourceId;
        comparisonEntry = &entries[comparisonIndex];

        for (; comparisonIndex < entryCount; comparisonEntry++, comparisonIndex++) {
            if (resourceId == comparisonEntry->resourceId) {
                return 0;
            }
        }
    }
    return 1;
}
