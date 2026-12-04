#ifndef GAME_STATUS_MENU_STATUS_MENU_JOURNAL_NAVIGATION_H
#define GAME_STATUS_MENU_STATUS_MENU_JOURNAL_NAVIGATION_H

#include "game/status_menu/status_menu_journal_panel.h"

/* [V] Six word navigation packet read/written by 80192EDC/80193138.
 * [I] Names describe the observed selection operation. */
typedef struct statusMenuJournalNavigation {
    s32 column,row,direction,journalKind,recordIndex,found;
} statusMenuJournalNavigation;
s32 statusMenuFindDiscoveryIndexByJournalOrder(s32),statusMenuHasMultipleUnlockedJournalEntries(void);
void statusMenuStepUnlockedJournalEntry(statusMenuJournalNavigation *),statusMenuStepUnlockedDiscoveryEntry(statusMenuJournalNavigation *);

#endif
