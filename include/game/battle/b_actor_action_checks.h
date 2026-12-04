#ifndef GAME_BATTLE_B_ACTOR_ACTION_CHECKS_H
#define GAME_BATTLE_B_ACTOR_ACTION_CHECKS_H

#include "game/task.h"

/* [V] Signed halfword fields, descriptor stride and flag words checked in
 * 8001BAC0-8001BCC8. [I] Partial access layouts, not historical declarations. */
typedef struct bActorActionCheckDescriptor {
    u8 unk0[8]; u32 flags; u8 unkC[0xC];
} bActorActionCheckDescriptor;
typedef struct bActorActionCheckState {
    u8 unk0[2]; s16 modelId; u8 unk4[2]; s16 actionKind, actionSubtype;
    u8 unkA[6]; s16 unk10; u8 unk12[0xE]; s16 actionCode;
    u8 unk22[4]; s16 startedActionCode; u8 unk28[0xB4];
    bActorActionCheckDescriptor *descriptors; u8 unkE0[0xC]; u32 actionFlags;
} bActorActionCheckState;
typedef struct bActorActionCheckWork {
    u8 unk0[0x4C]; bActorActionCheckState *actor;
} bActorActionCheckWork;

s32 bActorShouldRestartAction(bActorActionCheckState *, s16, s16, s16);
s32 bActorAllowsSharedMotionStatusReaction(UnkTask *);
s32 bActorRetainsTaskAfterRemoval(UnkTask *);

#endif
