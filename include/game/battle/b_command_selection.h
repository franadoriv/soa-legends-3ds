#ifndef GAME_BATTLE_B_COMMAND_SELECTION_H
#define GAME_BATTLE_B_COMMAND_SELECTION_H

#include "types.h"
#include "game/system/game_state.h"

/* [V] Complete800715F0 accesses establish widths and32/16-byte strides.
 * [I] Historical declarations and uninterpreted padding remain unknown. */
typedef struct bCommandSelectionPlanView {
    s32 actionKind;
    s8 targetSlot;
    u8 unk5;
    s16 actionId;
    u8 unk8[5];
    u8 reservedCost;
    u8 unkE;
    u8 unkF[0x11];
} bCommandSelectionPlanView;

typedef struct bCommandSelectionActionStateView {
    u8 unk0[4];
    u8 targetSlot;
    u8 unk5[3];
    s8 hitResult;
    u8 unk9[7];
} bCommandSelectionActionStateView;

typedef struct bCommandSelectionActorStatsView {
    u8 unk0[0x1C];
    u32 statusFlags;
} bCommandSelectionActorStatsView;

typedef struct bCommandSelectionPartyView {
    u8 unk0[0x328];
    s8 partyMembers[4];
} bCommandSelectionPartyView;

extern bCommandSelectionPlanView lbl_80309174[12];
extern bCommandSelectionActionStateView lbl_80309730[12];
extern bCommandSelectionActorStatsView *lbl_80309DE4[12];
extern s32 lbl_80347330;
extern s32 lbl_8034732C;
extern s32 lbl_80347338;
extern s32 lbl_8034733C;

void bUpdateCommandSelectionPhase(void);

#endif
