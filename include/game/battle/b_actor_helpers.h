#ifndef GAME_BATTLE_B_ACTOR_HELPERS_H
#define GAME_BATTLE_B_ACTOR_HELPERS_H

#include "game/task.h"

/* [V] Partial GEAE8P layouts checked against this unit's loads/stores.
 * [I] Offset names and C types describe accesses, not original declarations. */
typedef struct bActorHelperVector { f32 x, y, z; } bActorHelperVector;
typedef struct bActorDimensionDescriptor {
    u8 unk0[0xE]; s16 dimensionParameter; u8 unk10[8];
} bActorDimensionDescriptor;
typedef struct bActorHelperResource {
    u8 unk0[0xC]; char fileName[0x34]; f32 cachedHeight;
} bActorHelperResource;
typedef struct bActorHelperTextureEntry {
    const char *name; u32 attributes, textureHandle;
} bActorHelperTextureEntry;
typedef struct bActorHelperTextureList {
    bActorHelperTextureEntry *entries; u32 count;
} bActorHelperTextureList;
typedef struct bActorHelperState {
    s8 slotId; u8 unk1; s16 modelId; s8 targetId; u8 unk5[0x3F];
    u32 statusSnapshot; u8 unk48[8]; u32 flags; u8 unk54[0x88];
    bActorDimensionDescriptor *descriptors; u8 unkE0[0xC]; u32 actionFlags, motionFlags;
    u8 unkF4[0x60]; u8 *modelNodes; u8 unk158[0x84]; UnkTask *actionTask;
} bActorHelperState;
typedef struct bActorHelperWork {
    u8 unk0[0x10]; bActorHelperResource *resource;
    s16 nodeCount; u8 unk16[6]; bActorHelperVector position;
    u8 unk28[0xC]; bActorHelperVector scale; u8 unk40[8];
    bActorHelperTextureList *textureVariants; bActorHelperState *actor;
} bActorHelperWork;
typedef struct bActorStatusSequenceState {
    s16 delayFrames; u8 unk2[2]; u32 flags;
} bActorStatusSequenceState;
typedef struct bActorStatusDisplayState {
    s16 delayFrames; u8 unk2[2]; bActorStatusSequenceState *parentState; u8 side; u8 unk9[3];
} bActorStatusDisplayState;

void sampleClosedSplineByAngle(bActorHelperVector *, s16, bActorHelperVector *, f32);
bActorHelperTextureList *bActorFindTsTextureList(s8, s16 *);
s16 bTextureFindIndexByPrefix(bActorHelperTextureList *, const char *);
s16 bTextureFindTkTxIndex(bActorHelperTextureList *);
s32 bActorAreaContainsId(UnkTask *, s16, s16, s16, s16, s16, f32);
s32 bActorCollectIdsInWedge(UnkTask *, s8 *, s8, f32);
void bActorCollectIdsInForwardStrip(UnkTask *, s8 *, s16, s8);
s32 bActorGridAreaContainsId(UnkTask *, s8, s16, s16, s16);
s32 bActorGridAreaOrSideContainsId(UnkTask *, s8, s8, s16, s16, s16);
void bActorStatusEffectsTask(UnkTask *);
s32 bActorStartStatusEffectTask(u32, bActorStatusSequenceState *, u8);
s32 bActorHasRemovedStatuses(s32);
s32 bActorHasPeriodicStatuses(s32);
void bActorShowStatusDamageTask(UnkTask *);
void bActorShowStatusRecoveryTask(UnkTask *);
s32 bActorApplyDescriptorScale(s8);
s32 bActorGetDescriptorHeight(s8, f32 *);
void bActorCalcPairLineEndpoints(s8, s8, bActorHelperVector *, bActorHelperVector *);
void fn_80017320(void);
s8 bActorPickRandomPartyMember(u16);
void bActorStartPartyResultActions(s32);
s8 bActorFindSlotByPartyIndex(s32);
void fn_80017778(void);
f32 bActorGetModelHeight(s32, bActorHelperVector *);
s32 bActorTaskExistsById(s8);
s32 bActorIsTaskRegistered(s8);
s32 fn_80017A14(bActorHelperState *);

#endif
