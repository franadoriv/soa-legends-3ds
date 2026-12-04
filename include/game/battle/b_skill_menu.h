#ifndef GAME_BATTLE_B_SKILL_MENU_H
#define GAME_BATTLE_B_SKILL_MENU_H

#include "game/battle/battle_setup.h"

/* [V] Field widths and 0x30/0x10/0x88 strides checked against all five
 * GEAE8P bodies. [I] Names describe storage views, not original declarations. */
typedef struct bSkillMenuAbilityView {
    u8 unk0[0x12];
    s16 sortKey;
    u8 unk14[4];
    s8 effectMode, spiritCost;
    u8 unk1A[0x16];
} bSkillMenuAbilityView;

typedef struct bSkillMenuEntry {
    s8 enabled, spiritCost;
    s16 sortKey, actionId;
    u8 unk6[2];
    bSkillMenuAbilityView *definition;
    void *description;
} bSkillMenuEntry;

typedef struct bSkillMenuState {
    s8 count;
    u8 category, categoryMask;
    s8 selectedIndex;
    u8 pageIndex, pageCount, movement, flags;
    bSkillMenuEntry entries[8];
} bSkillMenuState;

typedef struct bSkillMenuActionView {
    s32 actionKind;
    s8 targetSlot;
    u8 unk5;
    s16 actionId;
    u8 unk8[0x18];
} bSkillMenuActionView;

typedef struct bSkillMenuInputView {
    u32 heldButtons, previousButtons, pressedButtons, repeatButtons;
    u8 unk10[0x14];
} bSkillMenuInputView;

typedef char bSkillMenuAbilitySizeCheck[sizeof(bSkillMenuAbilityView) == 0x30 ? 1 : -1];
typedef char bSkillMenuEntrySizeCheck[sizeof(bSkillMenuEntry) == 0x10 ? 1 : -1];
typedef char bSkillMenuStateSizeCheck[sizeof(bSkillMenuState) == 0x88 ? 1 : -1];
typedef char bSkillMenuActionSizeCheck[sizeof(bSkillMenuActionView) == 0x20 ? 1 : -1];
typedef char bSkillMenuInputSizeCheck[sizeof(bSkillMenuInputView) == 0x24 ? 1 : -1];

void bSelectMenuAction(UnkTask *, s32, s16, s32);
void bBuildLearnedSkillMenu(s32, CharacterRecord *, bSkillMenuState *);
void bLearnedSkillMenuTask(UnkTask *);
void bBuildPartySpecialMenu(bSkillMenuState *);
void bPartySpecialMenuTask(UnkTask *);

#endif
