#include "game/battle/b_command_query.h"
#include "game/battle/b_std.h"
#include "game/battle/b_action_match.h"

/* ORIGINAL_BUG: bCommandHasMatchingEntry - mode 1 with a nonnull range passes the never-assigned entryCommandCategory local (r28) to bStdFindActionOrCommandEntry as its mode. */
/* NON_MATCHING: bCommandHasMatchingEntry - two forms retain different saved-register allocation and a mode-argument extension; every range mode and the signed-halfword scan reviewed. */
s32 bCommandHasMatchingEntry(bCommandEntry *entries, s16 actionKind, s16 actionSubtype,
                s16 commandId, s16 commandCategory, s16 searchMode, bCommandRange *ranges)
{
    bCommandEntry *matchingEntry;
    s16 entryCommandCategory;
    s16 entryIndex;
    s32 hasMatch = 0;
    bCommandRange *range = ranges;
    bCommandEntry *entry;
    u32 commandKey;
    s8 signedSearchMode;

    if (ranges == 0) {
        return bStdFindActionOrCommandEntry(entries, actionKind, actionSubtype, commandId, commandCategory, searchMode, &matchingEntry);
    }
    commandKey = ((u32)(s32)commandCategory << 16) | (u32)(s32)commandId;
    signedSearchMode = (s8)searchMode;
    for (; range != 0; range = range->next) {
        switch (signedSearchMode) {
        case 0:
            if (bActionMatches(range->actionKind, range->actionSubtype, actionKind, actionSubtype) != 0) {
                return 1;
            }
            break;
        case 1:
            return bStdFindActionOrCommandEntry(entries, actionKind, actionSubtype, commandId, commandCategory,
                               (s8)entryCommandCategory, &matchingEntry);
        case 2:
            hasMatch = 0;
            if (bActionMatches(range->actionKind, range->actionSubtype, actionKind, actionSubtype) != 0) {
                entryIndex = range->startIndex;
                entry = entries + entryIndex;
                for (; entryIndex < range->endIndex; entry++, entryIndex++) {
                    entryCommandCategory = entry->category;
                    if ((((u32)(s32)entryCommandCategory << 16) |
                         (u32)(s32)entry->commandId) == commandKey) {
                        return 1;
                    }
                }
            }
            break;
        }
    }
    return hasMatch;
}
