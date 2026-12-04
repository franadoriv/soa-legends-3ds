#ifndef GAME_BATTLE_B_ACTOR_ACTION_STATE_H
#define GAME_BATTLE_B_ACTOR_ACTION_STATE_H

#include "game/task.h"

/* [V] Offsets, widths and list lengths checked in 8001BCC8-8001C1F0.
 * [I] Partial layouts describe access patterns, not historical declarations. */
typedef struct bActorActionResumeState {
    s8 slotId; u8 unk1[3]; s8 targetId; u8 unk5; s16 actionKind, actionSubtype, savedActionKind;
    u8 unkC[6]; s16 actionPhase; u8 unk14[8]; s16 previousActionKind;
    u8 unk1E[2]; s16 actionCode; u8 unk22[6]; s8 actionHistory[10];
    u8 unk32[0x1E]; u32 flags; u8 unk54[0x90];
    s16 descriptorIndex, secondaryDescriptorIndex, previousDescriptorIndex; u8 unkEA[2]; u32 actionFlags, motionFlags;
    u8 unkF4[0x40]; s32 actionComplete; u8 unk138[0xA4]; UnkTask *actionTask;
} bActorActionResumeState;
typedef struct bActorActionResumeResource {
    u8 unk0[0xC]; char fileName[0x24];
} bActorActionResumeResource;
typedef struct bActorActionResumeWork {
    u8 unk0[0x10]; bActorActionResumeResource *resource; u8 unk14[0x38];
    bActorActionResumeState *actor;
} bActorActionResumeWork;
typedef struct bActorActionRecordView {
    u8 unk0[9], actionRecorded, unkA[6];
} bActorActionRecordView;

s32 bActorIsSelectedForAction(s16);
void bActorResumeSavedAction(UnkTask *);
s32 bActorClassifyRemainingSides(void);

#endif
