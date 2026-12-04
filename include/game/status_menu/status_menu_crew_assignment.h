#ifndef GAME_STATUS_MENU_STATUS_MENU_CREW_ASSIGNMENT_H
#define GAME_STATUS_MENU_STATUS_MENU_CREW_ASSIGNMENT_H

#include "game/status_menu/status_menu_spell_list_and_journal_viewer.h"
#include "game/status_menu/status_menu_ship_panels.h"

/* [V] Complete 80194C68 and 801869B8 establish eleven pairs of signed
 * words followed by the two masks. [I] Original declarations are unknown. */
typedef struct statusMenuCrewPairGrid { s32 values[11][2]; } statusMenuCrewPairGrid;
typedef struct statusMenuCrewPairGridConfig { statusMenuCrewPairGrid assignments; u32 activeRowsMask,pairedRowsMask; } statusMenuCrewPairGridConfig;

/* [V] 80199BAC/80199BB8 write the two coordinate pairs; all work
 * accesses are checked in the complete unit. Other animation fields are opaque. */
typedef struct statusMenuCrewAssignmentWidgetView {
    s32 visible,unk4;
    union {
        statusMenuAnimationStorage animation;
        struct { u32 unk0; f32 x,y; u8 unkC[0x60]; } position;
    } transform;
    f32 spriteDepth; u8 unk78[0x44]; void *config;
} statusMenuCrewAssignmentWidgetView;

#ifdef __MWERKS__
typedef char statusMenuCrewPairGridSize[sizeof(statusMenuCrewPairGrid)==0x58?1:-1];
typedef char statusMenuCrewPairGridConfigSize[sizeof(statusMenuCrewPairGridConfig)==0x60?1:-1];
typedef char statusMenuCrewAssignmentWidgetViewSize[sizeof(statusMenuCrewAssignmentWidgetView)==0xC0?1:-1];
#endif

s32 statusMenuUpdateCrewAssignment(void),statusMenuHandleCrewAssignmentInput(void);
void statusMenuUpdateCrewPairTransition(void),statusMenuAnimateCrewPairPanels(s8,s8),statusMenuInitCrewAssignmentSelection(void),statusMenuRebuildCrewAssignmentGrid(void);
void statusMenuAnimateCrewAssignmentExit(void),statusMenuAnimateCrewAssignmentEnter(void),statusMenuResetCrewAssignmentPositions(void);

#endif
