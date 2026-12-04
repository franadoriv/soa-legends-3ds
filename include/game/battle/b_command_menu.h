#ifndef GAME_BATTLE_B_COMMAND_MENU_H
#define GAME_BATTLE_B_COMMAND_MENU_H

#include "game/task.h"
#include "game/system/character_record.h"

/* [V] Widths and strides checked against all four GEAE8P bodies.
 * [I] These partial views do not recover historical type or field names. */
typedef struct bCommandMenuActionView {
    s32 actionKind;
    s8 targetSlot;
    u8 unk5;
    s16 actionId;
    u8 unk8[5];
    s8 reservedCost;
    u8 unkE[0x12];
} bCommandMenuActionView;

typedef struct bCommandMenuActorView {
    u8 unk0[0xE];
    s16 unkE;
    u8 unk10[4];
    u32 currentHp, maximumHp, statusFlags;
    u8 unk20[0xDE];
    s8 currentMp, maximumMp, weaponElement;
} bCommandMenuActorView;



typedef struct bCommandMenuEncounterView {
    u8 unk0[5];
    u8 unk5;
    s16 maximumSpirit, currentSpirit, availableSpirit;
} bCommandMenuEncounterView;

typedef struct bCommandMenuProgressFlagsView {
    u8 unk0[0x24];
    u32 unk24;
} bCommandMenuProgressFlagsView;

typedef struct bCommandMenuInputView {
    u32 heldButtons, previousButtons, pressedButtons, repeatButtons;
    u8 unk10[8];
    u32 repeatPulseCount;
    u8 unk1C[8];
} bCommandMenuInputView;

typedef struct bCommandMenuItemView {
    u8 unk0[0x14];
    s8 consumedOnUse;
    u8 unk15[0xF];
} bCommandMenuItemView;

/* [V] The 0x3A-byte summary has a two-byte prefix and four 0xE-byte rows.
 * Row members correspond to +2 through +0xE in each assembly iteration. */
typedef struct bCommandMenuStatusRow {
    s16 level, currentHp, maximumHp, currentMp, maximumMp, statusIconFlags;
    s8 weaponElement;
    u8 unkD;
} bCommandMenuStatusRow;

typedef struct bCommandMenuPartyStatus {
    s8 showAllMembers;
    u8 unk1;
    bCommandMenuStatusRow rows[4];
} bCommandMenuPartyStatus;

typedef struct bCommandMenuWheelWork {
    s8 *actionAvailability;
    u8 actionCount;
    s8 selectedAction, turnRequest, heldDirection, partySlot, showArrows;
    u8 unkA[2];
} bCommandMenuWheelWork;

typedef struct bCommandMenuTaskView {
    u8 unk0[0x18];
    u8 flags, state;
    u8 unk1A[0xA];
    bCommandMenuWheelWork *wheel;
    bCommandMenuPartyStatus *partyStatus;
} bCommandMenuTaskView;

typedef char bCommandMenuActionViewSizeCheck[sizeof(bCommandMenuActionView) == 0x20 ? 1 : -1];
typedef char bCommandMenuInputViewSizeCheck[sizeof(bCommandMenuInputView) == 0x24 ? 1 : -1];
typedef char bCommandMenuItemViewSizeCheck[sizeof(bCommandMenuItemView) == 0x24 ? 1 : -1];
typedef char bCommandMenuStatusRowSizeCheck[sizeof(bCommandMenuStatusRow) == 0xE ? 1 : -1];
typedef char bCommandMenuPartyStatusSizeCheck[sizeof(bCommandMenuPartyStatus) == 0x3A ? 1 : -1];
typedef char bCommandMenuWheelWorkSizeCheck[sizeof(bCommandMenuWheelWork) == 0xC ? 1 : -1];

void bSelectCommandWheelAction(u32);
void bCreateCommandPartyStatus(bCommandMenuPartyStatus *);
s32 bGetPartySpecialMenuAvailability(void);
void bCommandMenuTask(UnkTask *);

#endif
