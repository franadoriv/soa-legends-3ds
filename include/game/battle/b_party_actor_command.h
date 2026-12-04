#ifndef GAME_BATTLE_B_PARTY_ACTOR_COMMAND_H
#define GAME_BATTLE_B_PARTY_ACTOR_COMMAND_H

#include "game/task.h"

/* [V] Field widths and offsets checked against 80086C68-80087054.
 * [I] Names describe the observed roles; padding is uninterpreted. */
typedef struct bPartyActorStatusView {
    u8 pad0[0x1C];
    u32 statusFlags;
} bPartyActorStatusView;

typedef struct bPartyActorCommandWorkView {
    s16 actorSlot;
    u8 pad2[2];
    u32 commandFlags;
    bPartyActorStatusView *actorStatus;
} bPartyActorCommandWorkView;

typedef struct bPartyActorCommandSelection {
    s32 commandKind;
    s8 targetSlot;
    u8 unk5;
    s16 actionId;
    u8 unk8[0x18];
} bPartyActorCommandSelection;

typedef char bPartyActorCommandSelectionSizeCheck[
    sizeof(bPartyActorCommandSelection) == 0x20 ? 1 : -1];

extern bPartyActorCommandSelection lbl_80309174[];
extern UnkTask *lbl_80309700[];

void bActorAcquireResumeTarget(UnkTask *);
s32 bPollActorActionReady(s32, u32);
void bSetActorIdleState(s32, s32);
s32 bIsActorAdjacentToTarget(s32, s32);
void bPartyActorUseItem(UnkTask *);
void bPartyActorRunCrewSpecial(UnkTask *);
void bPartyActorRunPartySpecial(UnkTask *);
void bPartyActorUseAbility(UnkTask *);
s32 bPartyActorRefreshAttackTarget(s32);
s32 bPartyActorRefreshActionTarget(s32);
void bPartyActorRunEscape(UnkTask *);
void bPartyActorFocus(UnkTask *);
void bPartyActorGuard(UnkTask *);
void bPartyActorAttackInPlace(UnkTask *);
void bPartyActorApproachAndAttack(UnkTask *);

void bPartyActorAcquireResumeTarget(UnkTask *);
void bPartyActorDispatchSelectedCommand(UnkTask *);

#endif
