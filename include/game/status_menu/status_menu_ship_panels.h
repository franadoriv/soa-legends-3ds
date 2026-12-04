#ifndef GAME_STATUS_MENU_STATUS_MENU_SHIP_PANELS_H
#define GAME_STATUS_MENU_STATUS_MENU_SHIP_PANELS_H

#include "game/status_menu/status_menu_journal_panel.h"

/* [V] Views checked against all accesses in 8018E82C-80191A04.
 * [I] Original declarations and unnamed field meanings are unknown. */
typedef struct statusMenuShipPanelConfig {
    s32 panelKind; union { s32 word; s8 bytes[4]; } equipmentSlot; s32 crewId,unkC,selectedCrewId;
} statusMenuShipPanelConfig;
typedef struct statusMenuShipPanelTransform {
    f32 depth,x,y,targetX,targetY,stepX,stepY,extentX,extentY,topX,topY,bottomX,bottomY,brightness;
    u8 unk38[0x34];
} statusMenuShipPanelTransform;
/* [V] Sprite arrays, position arrays, signed counts and final sprite pointer
 * are read by the complete 80199BC4 renderer and released by 80199F58. */
typedef struct statusMenuShipPanelSprites {
    f32 depth,angle; s32 blendMode,drawFlags; f32 unk10,unk14,alpha,alphaOffset;
    menuPanelSpriteImage **group0Images; statusMenuSpriteOffset *group0Positions; s8 group0Count; u8 unk29[3];
    menuPanelSpriteImage **group1Images; statusMenuSpriteOffset *group1Positions; s8 group1Count; u8 unk35[3];
    menuPanelSpriteImage **group2Images; statusMenuSpriteOffset *group2Positions; s8 group2Count; u8 unk41[3];
    menuPanelSpriteImage *lowerEdgeImage;
} statusMenuShipPanelSprites;
typedef struct statusMenuShipPanelWork {
    s32 visible,widgetIndex; statusMenuShipPanelTransform transform;
    statusMenuShipPanelSprites sprites; statusMenuShipPanelConfig *config;
} statusMenuShipPanelWork;
typedef struct statusMenuShipWeaponDefinitionView {
    char name[0x11]; s8 unk11,iconKind; u8 unk13; s16 baseEffect16,baseEffect19;
    s8 unk18,unk19; u8 unk1A[0xA];
} statusMenuShipWeaponDefinitionView;
typedef struct statusMenuShipAccessoryDefinitionView { char name[0x11]; u8 unk11[0x17]; } statusMenuShipAccessoryDefinitionView;

#ifdef __MWERKS__
typedef char statusMenuShipPanelSpritesSize[sizeof(statusMenuShipPanelSprites)==0x48?1:-1];
typedef char statusMenuShipPanelWorkSize[sizeof(statusMenuShipPanelWork)==0xC0?1:-1];
typedef char statusMenuShipPanelConfigSize[sizeof(statusMenuShipPanelConfig)==0x14?1:-1];
typedef char statusMenuShipPanelTransformSize[sizeof(statusMenuShipPanelTransform)==0x6C?1:-1];
typedef char statusMenuShipWeaponDefinitionViewSize[sizeof(statusMenuShipWeaponDefinitionView)==0x24?1:-1];
typedef char statusMenuShipAccessoryDefinitionViewSize[sizeof(statusMenuShipAccessoryDefinitionView)==0x28?1:-1];
#endif

void statusMenuShipPanelTask(UnkTask *);
void statusMenuDrawShipValuePanel(statusMenuShipPanelWork *),statusMenuDrawCrewStatModifiers(statusMenuShipPanelWork *),statusMenuDrawShipCrewStatPreview(statusMenuShipPanelWork *);
void statusMenuDrawShipAccessoryModifiers(statusMenuShipPanelWork *,s32),statusMenuDrawShipAccessoryHeader(statusMenuShipPanelWork *,s32);
void statusMenuDrawShipWeaponStats(statusMenuShipPanelWork *,s32),statusMenuDrawShipWeaponHeader(statusMenuShipPanelWork *,s32);
void statusMenuDrawShipAccessoryStatPreview(statusMenuShipPanelWork *),statusMenuDrawShipStats(statusMenuShipPanelWork *),statusMenuDrawShipNameAndHp(statusMenuShipPanelWork *);

#endif
