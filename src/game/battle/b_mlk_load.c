#include "game/battle/b_mlk_load.h"

extern void bLoadMldEntryIfAbsent(void *, s32);

typedef char bMlkEntrySizeCheck[(sizeof(bMlkEntry) == 16) ? 1 : -1];
typedef char bMlkPackageSizeCheck[(sizeof(bMlkPackage) == 24) ? 1 : -1];

/* NON_MATCHING: bLoadMlkForwardBatch - Commutative address-add operands are reversed; all register and memory effects agree. */
s32 bLoadMlkForwardBatch(bMlkPackage *package, bMlkEntry **entryCursor,
                s16 *processedEntryCount, s32 entryBudget)
{
    bMlkEntry *entry;

    if (*processedEntryCount == 0) {
        entry = package->entries;
    } else {
        entry = *entryCursor;
    }
    for (; (s16)entryBudget != 0; entryBudget--) {
        if (package->entryCount <= *processedEntryCount) {
            return 0;
        }
        entry->data = (u8 *)package + (u32)entry->data;
        bLoadMldEntryIfAbsent(entry, 0);
        entry++;
        (*processedEntryCount)++;
    }
    *entryCursor = entry;
    return 1;
}

s32 bLoadMlkAllEntries(bMlkPackage *package)
{
    bMlkEntry *entry = package->entries;
    s32 entryIndex = 0;

    for (; (s16)entryIndex < package->entryCount; entry++, entryIndex++) {
        entry->data = (u8 *)entry->data + (u32)package;
        bLoadMldEntryIfAbsent(entry, 0);
    }
    return 0;
}
