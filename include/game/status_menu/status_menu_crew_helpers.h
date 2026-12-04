#ifndef GAME_STATUS_MENU_STATUS_MENU_CREW_HELPERS_H
#define GAME_STATUS_MENU_STATUS_MENU_CREW_HELPERS_H

#include "game/status_menu/status_menu_widgets.h"

/* [V] Record strides and signed fields checked in 801949AC-80194F88.
 * [I] Original type and field names are unknown. */
typedef struct statusMenuCrewRoleLabel { char bytes[9]; } statusMenuCrewRoleLabel;
typedef struct statusMenuCrewDefinitionView {
    u8 name[0x11]; s8 roleIndex; u8 unk12[0x12];
} statusMenuCrewDefinitionView;
typedef struct statusMenuCrewGridRow { s32 cells[2]; } statusMenuCrewGridRow;

/* r3 is unused; r4/r5 survive only the out-of-domain mode branch. */
s32 statusMenuGetSelectedJournalIndex(void);
s32 statusMenuGetCrewModifierValue(s32,s32),statusMenuGetReserveCrewInPair(s32),statusMenuGetPrimaryCrewInPair(s32);
s32 statusMenuIsCrewActive(s32); void statusMenuFillCrewSelectionStates(s8 *);
statusMenuCrewRoleLabel *statusMenuGetCrewRoleLabel(s32);
s32 statusMenuGetCrewRole(s32),statusMenuGetCrewHelpText(s32);
statusMenuCrewDefinitionView *statusMenuGetCrewDefinition(s32);
void statusMenuSetCrewGridEntry(statusMenuCrewGridRow *,u32,u32,s32);
u32 statusMenuCrewGridHasEntry(statusMenuCrewGridRow *,u32,u32);
s32 statusMenuIsDiscoveryListEnabled(void),statusMenuIsJournalListEnabled(void),statusMenuIsExtrasBackEnabled(void),statusMenuIsExtrasMenuEnabled(void),statusMenuIsOptionsMenuEnabled(void);
s32 statusMenuCountViewedWantedPosters(void),statusMenuIsCrewMenuEnabled(void),statusMenuIsJournalMenuEnabled(void);
s32 statusMenuGetShipEquipmentPageCount(void),statusMenuGetSelectedShipEquipmentItem(void);
void statusMenuRecalcShipStats(void); u32 statusMenuGetStatComparisonColor(s32,s32);

#endif
