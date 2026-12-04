#ifndef GAME_STATUS_MENU_STATUS_MENU_CREW_OVERVIEW_AND_JOURNAL_LIST_H
#define GAME_STATUS_MENU_STATUS_MENU_CREW_OVERVIEW_AND_JOURNAL_LIST_H

#include "game/status_menu/status_menu_crew_assignment.h"

/* [V] Complete unit accesses the first word of this eight-byte BSS object
 * as the signed page direction. [I] The second word's meaning is unknown. */
typedef struct statusMenuJournalPagingState { s32 pageDirection,unk4; } statusMenuJournalPagingState;

#ifdef __MWERKS__
typedef char statusMenuJournalPagingStateSizeCheck[sizeof(statusMenuJournalPagingState)==8?1:-1];
#endif

s32 statusMenuUpdateCrewOverview(void),statusMenuPollCrewOverviewInput(void),statusMenuUpdateJournalList(void),statusMenuPollJournalListInput(void);
void statusMenuInitCrewOverviewSelection(void),statusMenuInitJournalListSelection(void),statusMenuResetJournalListWidgetPositions(void);

#endif
