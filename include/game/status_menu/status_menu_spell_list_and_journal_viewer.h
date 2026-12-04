#ifndef GAME_STATUS_MENU_STATUS_MENU_SPELL_LIST_AND_JOURNAL_VIEWER_H
#define GAME_STATUS_MENU_STATUS_MENU_SPELL_LIST_AND_JOURNAL_VIEWER_H

#include "game/task.h"
#include "game/field/world_map.h"

/* [V] Widths and strides checked against 801780C8-8017A040 and the result
 * writer 801F224C. [I] Original declarations and field meanings are unknown. */
typedef struct statusMenuSelectionStateView {
    s32 controlFlags,selectionIndex,previousSelectionIndex,enabledSelectionMask,unk10,categoryIndex,previousCategoryIndex,enabledCategoryMask,unk20;
    s32 secondaryIndex,previousSecondaryIndex,enabledSecondaryMask,unk30,unk34,unk38,unk3C,unk40,pageIndex;
    s32 previousPageIndex,unk4C,unk50,unk54,unk58,unk5C,unk60,unk64,unk68;
    s32 inputState,transitionState,unk74;
} statusMenuSelectionStateView;
typedef struct statusMenuListRowView {
    u8 enabled; s8 count; u16 unk2;
    s16 magnitude,entryId,effect,sortKey;
    void *entryData; s32 helpText;
} statusMenuListRowView;
typedef struct statusMenuListQueryView {
    s32 characterIndex,categoryIndex; s8 pageIndex,pageCount,listMode; u8 unkB[5];
    statusMenuListRowView rows[6];
} statusMenuListQueryView;
typedef struct statusMenuJournalCommandView {
    s32 column,row,direction,journalKind,recordIndex,found;
} statusMenuJournalCommandView;
typedef struct statusMenuAnimationStorage { u8 unk0[0x6C]; } statusMenuAnimationStorage;
typedef struct statusMenuWidgetStorageView {
    s32 visible,unk4;
    union {
        statusMenuAnimationStorage animation;
        struct { u8 unk0[0x24]; f32 x,y; } position;
    } transform;
    f32 depth;
    u8 unk78[0x44]; void *config;
} statusMenuWidgetStorageView;
typedef struct statusMenuContextView {
    u8 unk0[0xC]; s8 partyCount; u8 unkD[3];
    UnkTask *widgetTasks[185];
    s32 menuPhases[22];
    f32 partyArrowAlpha,detailArrowAlpha,listArrowAlpha;
} statusMenuContextView;

#ifdef __MWERKS__
typedef char statusMenuSelectionStateViewSize[sizeof(statusMenuSelectionStateView)==0x78?1:-1];
typedef char statusMenuListRowViewSize[sizeof(statusMenuListRowView)==0x14?1:-1];
typedef char statusMenuListQueryViewSize[sizeof(statusMenuListQueryView)==0x88?1:-1];
typedef char statusMenuWidgetStorageViewSize[sizeof(statusMenuWidgetStorageView)==0xC0?1:-1];
typedef char statusMenuContextViewSize[sizeof(statusMenuContextView)==0x358?1:-1];
#endif

s32 statusMenuUpdateSpellList(void);
void statusMenuDrawSpellListArrows(void);
s32 statusMenuHandleSpellListInput(void);
void statusMenuUpdateSpellCasterTransition(void),statusMenuRefreshSpellCaster(void),statusMenuAnimateSpellCasterTransition(s8,s8);
void statusMenuSlideOutSpellList(void),statusMenuSlideInSpellList(void),statusMenuResetSpellListLeftPanels(void);
void statusMenuResetSpellListPanels(void),statusMenuShowSpellListWidgets(void),statusMenuInitSpellListSelection(void);
s32 statusMenuUpdateJournalViewer(void),statusMenuHandleJournalViewerInput(void);

#endif
