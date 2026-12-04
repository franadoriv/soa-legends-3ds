#ifndef GAME_STATUS_MENU_STATUS_MENU_JOURNAL_PANEL_H
#define GAME_STATUS_MENU_STATUS_MENU_JOURNAL_PANEL_H

#include "game/task.h"
#include "game/menu/menu_panel_frames.h"

/* [V] Allocation extents and member widths checked in the complete reference
 * and the 801978A0/801985xx callers. [I] Original declarations are unknown. */
typedef struct statusMenuPanelConfigView {
    s32 panelKind;
    union { s32 word; s8 bytes[4]; } equipmentSlot;
    s32 crewId;
} statusMenuPanelConfigView;
typedef struct statusMenuSpriteOffset { f32 x,y; } statusMenuSpriteOffset;
typedef struct statusMenuJournalSpriteLayout {
    f32 depth,angle; s32 blendMode,drawFlags; f32 unk10,unk14,alpha,alphaOffset;
    void *group0Images,*group0Offsets; s8 group0Count; u8 unk29[3]; void *group1Images,*group1Offsets;
    s8 group1Count; u8 unk35[3]; menuPanelSpriteImage **group2Images;
    statusMenuSpriteOffset *group2Offsets; s8 group2Count; u8 unk41[3]; s32 lowerEdgeImage;
} statusMenuJournalSpriteLayout;
typedef struct statusMenuJournalPanelTransform {
    f32 depth,x,y,targetX,targetY,stepX,stepY,extentX,extentY;
    f32 topX,topY,bottomX,bottomY; u8 unk34[0x38];
} statusMenuJournalPanelTransform;
typedef struct statusMenuJournalPanelWork {
    s32 visible,widgetIndex; statusMenuJournalPanelTransform transform; statusMenuJournalSpriteLayout sprites;
    statusMenuPanelConfigView *config;
} statusMenuJournalPanelWork;
typedef struct statusMenuJournalPageView { u8 unk0[0x44]; s32 column; } statusMenuJournalPageView;
typedef struct statusMenuJournalParentWorkView { statusMenuJournalPageView *menu; } statusMenuJournalParentWorkView;
typedef struct statusMenuJournalTextEntry { u32 unk0,unlockFlag; const char *text; } statusMenuJournalTextEntry;
typedef struct statusMenuDiscoveryDefinitionView { const char *title,*unk4; u8 unk8[0x1C]; s32 journalOrder; } statusMenuDiscoveryDefinitionView;
typedef struct statusMenuJournalImageView { u8 unk0[0x20]; void *texture; } statusMenuJournalImageView;
typedef struct statusMenuJournalImageContainerView { u32 unk0; statusMenuJournalImageView *image; } statusMenuJournalImageContainerView;
typedef struct statusMenuJournalResourceWorkView { u8 unk0[0x1CC]; statusMenuJournalImageContainerView *imageContainer; } statusMenuJournalResourceWorkView;

#ifdef __MWERKS__
typedef char statusMenuJournalPageViewSize[sizeof(statusMenuJournalPageView)==0x48 ? 1 : -1];
typedef char statusMenuPanelConfigViewSize[sizeof(statusMenuPanelConfigView)==0xC ? 1 : -1];
typedef char statusMenuJournalSpriteLayoutSize[sizeof(statusMenuJournalSpriteLayout)==0x48 ? 1 : -1];
typedef char statusMenuJournalPanelTransformSize[sizeof(statusMenuJournalPanelTransform)==0x6C ? 1 : -1];
typedef char statusMenuJournalPanelWorkSize[sizeof(statusMenuJournalPanelWork)==0xC0 ? 1 : -1];
typedef char statusMenuJournalTextEntrySize[sizeof(statusMenuJournalTextEntry)==0xC ? 1 : -1];
typedef char statusMenuDiscoveryDefinitionViewSize[sizeof(statusMenuDiscoveryDefinitionView)==0x28 ? 1 : -1];
typedef char statusMenuJournalPanelDrawParamsSize[sizeof(menuPanelDrawParams)==0x10 ? 1 : -1];
#endif

void statusMenuInitSelectionCursorSprites(statusMenuJournalSpriteLayout *);
void statusMenuSetPanelCrewId(statusMenuPanelConfigView *,s32),statusMenuSetJournalPanelKind(statusMenuPanelConfigView *,s32),statusMenuSetPanelEquipmentSlotWord(statusMenuPanelConfigView *,s32);
void statusMenuJournalPanelTask(UnkTask *);
void statusMenuDrawJournalPanelContents(statusMenuJournalPanelWork *,f32);
void statusMenuDrawDiscoveryListPage(s32,s32,f32),statusMenuDrawJournalListPage(s32,s32,f32);
f32 statusMenuDrawJournalPanelFrame(statusMenuJournalPanelWork *);
void statusMenuInitJournalPanelSpriteGroups(statusMenuJournalSpriteLayout *),statusMenuInitShipPanelConfig(statusMenuPanelConfigView *,s32,s32);

#endif
