#include "game/battle/b_mlk_tail_loader.h"
#include "game/battle/b_mld_entry.h"
#include "game/system/mem_tracked.h"

/* NON_MATCHING: bLoadMlkTailBatch - Two typed reverse-loop forms retain different saved registers, entry-address induction and loop scheduling. */
s32 bLoadMlkTailBatch(bMlkPackage *package, s16 *processedEntryCount, s32 entryIndexSpan,
                bMlkPackage **resizedPackage)
{
    bMlkEntry *entries = package->entries;
    s32 lastEntryIndex = (s16)(package->entryCount - *processedEntryCount) - 1;
    s16 firstEntryIndex;
    s32 entryIndex;
    s32 entryRow;

    if ((s16)lastEntryIndex < 0) lastEntryIndex = 0;
    firstEntryIndex = (u32)lastEntryIndex - (u32)entryIndexSpan;
    if (firstEntryIndex < 0) firstEntryIndex = 0;
    entryRow = (s16)lastEntryIndex;
    for (entryIndex = lastEntryIndex; (s16)entryIndex >= firstEntryIndex; entryRow--, entryIndex--) {
        bMlkEntry *entry = &entries[entryRow];

        entry->data = (void *)((u32)package + (u32)entry->data);
        bLoadMldEntryIfAbsent(entry, 0);
        (*processedEntryCount)++;
    }
    *resizedPackage = fn_801E150C(package, (u32)entries[firstEntryIndex].data - (u32)package);
    return firstEntryIndex != 0;
}
