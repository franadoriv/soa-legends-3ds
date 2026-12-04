#ifndef GAME_BATTLE_B_ACTION_PREPARATION_H
#define GAME_BATTLE_B_ACTION_PREPARATION_H

#include "game/battle/b_party_actor_command.h"
#include "game/battle/battle_setup.h"

/* [V] Reset fields and 0x20/0x10 strides checked against
 * 80070A9C-80070B2C. [I] Historical declarations are unknown. */
typedef struct bActionPreparationCommandView {
    s32 commandKind;
    s8 targetSlot;
    u8 unk5;
    s16 actionId;
    u8 hitResult;
    s8 inflictedEffect;
    u8 counterattackPending;
    s8 responseTargetSlot;
    u8 responseMode;
    u8 unkD[0x13];
} bActionPreparationCommandView;

typedef struct bActionPreparationActorStateView {
    u8 unk0[4];
    s8 targetSlot;
    u8 unk5[5];
    u8 counterattackPending;
    s8 responseTargetSlot;
    u8 responseMode;
    u8 unkD[3];
} bActionPreparationActorStateView;

typedef struct bActionPreparationWorkView {
    u8 unk0[4];
    u32 actionFlags;
    u8 unk8[8];
    UnkTaskCallback savedCallback;
    u8 unk14[0x3C];
    u8 behaviorState;
} bActionPreparationWorkView;

typedef struct bActionBannerStateView {
    s16 state;
} bActionBannerStateView;

void bUpdateActionPreparationPhase(void);

#endif
