#ifndef GAME_STATUS_MENU_STATUS_MENU_CHARACTER_ACTIONS_H
#define GAME_STATUS_MENU_STATUS_MENU_CHARACTER_ACTIONS_H
#include "game/status_menu/status_menu_spell_list_and_journal_viewer.h"
#include "game/status_menu/status_menu_journal_panel.h"
/* [V] Views checked against all thirty bodies and the called animation,
 * allocation, navigation and task interfaces. [I] Original types are unknown. */
typedef struct statusMenuBasicSpriteLayout {
    f32 priority,angle; s32 blendMode,drawFlags; f32 unk10,unk14,scale,scaleOffset;
    menuPanelSpriteImage **group0Images; statusMenuSpriteOffset *group0Positions;
    s8 group0Count; u8 unk29[3]; menuPanelSpriteImage **group1Images;
    statusMenuSpriteOffset *group1Positions; s8 group1Count; u8 unk35[3];
    menuPanelSpriteImage **group2Images; statusMenuSpriteOffset *group2Positions;
    s8 group2Count; u8 unk41[3]; menuPanelSpriteImage *anchorImage;
} statusMenuBasicSpriteLayout;
typedef struct statusMenuBasicPositionView { u8 unk0[0x24]; f32 x,y,anchorX,anchorY,opacity; u8 unk38[0x34]; } statusMenuBasicPositionView;
typedef struct statusMenuBasicWidgetWork {
    s32 visible,widgetIndex;
    union {
        statusMenuAnimationStorage animation;
        statusMenuBasicPositionView position;
    } motion;
    statusMenuBasicSpriteLayout sprites;
    void *config;
} statusMenuBasicWidgetWork;
typedef struct statusMenuDetailLabelConfig {
    const u8 *primaryText; s32 primaryValue; const u8 *secondaryText; s32 secondaryValue,crewIndex; s8 labelSelector; u8 unk15[3]; s32 labelKind;
} statusMenuDetailLabelConfig;
typedef struct statusMenuPartyCharacterView {
    char name[0xB]; s8 level; u8 unkC; s8 currentMp,maxMp,element; u8 unk10[8];
    s16 currentHp,maxHp; u8 unk1C[0x40];
} statusMenuPartyCharacterView;
typedef struct statusMenuPartyMemberConfig {
    f32 unk0; u8 unk4; s8 characterId; u8 unk6[2]; statusMenuPartyCharacterView *character;
    s8 level; u8 unkD[3]; s32 currentHp,maxHp,currentMp,maxMp;
} statusMenuPartyMemberConfig;
typedef struct statusMenuActionLabelConfig { s8 unk0,labelIndex; u8 unk2[2]; f32 unk4; } statusMenuActionLabelConfig;
#ifdef __MWERKS__
typedef char statusMenuBasicWidgetWorkSize[sizeof(statusMenuBasicWidgetWork)==0xC0?1:-1];
typedef char statusMenuBasicSpriteLayoutSize[sizeof(statusMenuBasicSpriteLayout)==0x48?1:-1];
typedef char statusMenuDetailLabelConfigSize[sizeof(statusMenuDetailLabelConfig)==0x1C?1:-1];
typedef char statusMenuPartyCharacterViewSize[sizeof(statusMenuPartyCharacterView)==0x5C?1:-1];
typedef char statusMenuPartyMemberConfigSize[sizeof(statusMenuPartyMemberConfig)==0x20?1:-1];
typedef char statusMenuActionLabelConfigSize[sizeof(statusMenuActionLabelConfig)==8?1:-1];
#endif
void statusMenuDetailLabelTask(UnkTask *);
void statusMenuDrawCompanionLabel(statusMenuBasicWidgetWork *),statusMenuDrawCrewLabel(statusMenuBasicWidgetWork *),statusMenuDrawTextCountLabel(statusMenuBasicWidgetWork *);
void statusMenuInitDetailLabelSprites(statusMenuBasicSpriteLayout *,s32);
void statusMenuInitRankLabelSprites(statusMenuBasicSpriteLayout *),statusMenuInitCompanionLabelSprites(statusMenuBasicSpriteLayout *),statusMenuInitCrewLabelSprites(statusMenuBasicSpriteLayout *),statusMenuInitTextCountLabelSprites(statusMenuBasicSpriteLayout *);
/* [V] Checked statusMenuInitPartyMemberSprites relocations and original .sdata2 bytes. */
extern const f32 lbl_8034ACE0,lbl_8034ACE4,lbl_8034ACE8,lbl_8034ACEC;
extern const f32 lbl_8034ACF0,lbl_8034ACF4,lbl_8034ACF8;
/* [V] statusMenuResetCharacterActionPositions float operands checked against original .sdata2 bytes. */
extern const f32 lbl_8034ADA8,lbl_8034ADAC,lbl_8034ADB0;
extern const f32 lbl_8034ADC0,lbl_8034ADC4,lbl_8034ADC8;
/* [V] statusMenuAnimateCharacterActionEntry's 328.0f operand checked against original .sdata2 bytes. */
extern const f32 lbl_8034ADA4;
void statusMenuInitPartyMemberSprites(statusMenuBasicSpriteLayout *,s32,s32,f32);
void statusMenuPartyMemberTask(UnkTask *),statusMenuDrawPartyMemberStatus(statusMenuBasicWidgetWork *);
void statusMenuInitPartyMemberConfig(statusMenuPartyMemberConfig *,s32,f32),statusMenuInitActionLabelConfig(statusMenuActionLabelConfig *,s32,s32,f32);
void statusMenuActionLabelTask(UnkTask *),statusMenuInitActionLabelSprites(statusMenuBasicSpriteLayout *,s32,f32),statusMenuDrawActionLabel(statusMenuBasicWidgetWork *);
s32 statusMenuUpdateCharacterActions(void); void statusMenuDrawCharacterActionArrows(void); s32 statusMenuHandleCharacterActionInput(void);
void statusMenuUpdateCharacterActionSwitch(void),statusMenuRefreshCharacterActionPanels(void),statusMenuSlideCharacterActionSwitch(s32,s32);
void statusMenuInitCharacterActionSelection(void),statusMenuAnimateCharacterActionConfirm(void),statusMenuAnimateCharacterActionCancel(void),statusMenuAnimateCharacterActionEntry(void),statusMenuResetCharacterActionPositions(void),statusMenuShowCharacterActionWidgets(void),statusMenuSetCharacterActionTintedImage(s32,s32);
#endif
