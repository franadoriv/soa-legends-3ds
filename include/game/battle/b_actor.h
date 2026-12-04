#ifndef GAME_BATTLE_B_ACTOR_H
#define GAME_BATTLE_B_ACTOR_H

#include "game/task.h"
#include "game/system/game_util.h"

typedef gameVec3 bActorVector;
typedef gameAngles3 bActorAngles;
typedef struct bActorCommandEntry bActorCommandEntry;
typedef struct bActorCommandNode bActorCommandNode;
typedef struct bActorModelNode {
    u8 unk0[8]; bActorVector position; u8 unk14[0x20];
} bActorModelNode;

typedef struct bActionDescriptor {
    s16 actionKind, category, handlerKind, motionId; u32 flags; s16 actionSubtype, unkE; f32 transitionDuration, turnRate;
} bActionDescriptor;

/* [V] Access widths and offsets checked against the complete 8001C6CC-80022A9C
 * reference, including the 0x18 descriptor, 0x34 model and 0x10 state strides.
 * [I] Partial views and offset names do not recover historical declarations. */
typedef struct bActorState {
    s8 slotId; u8 unk1; s16 modelId; s8 targetId; u8 unk5;
    s16 actionKind, actionSubtype, unkA, requestedActionKind, requestedActionSubtype; s16 unk10, actionPhase, originalActionKind, originalActionSubtype;
    s16 forcedActionKind, forcedActionSubtype, previousActionKind; u8 unk1E[2]; s16 actionCode, unk22, pendingActionCode, unk26; s8 actionHistory[10];
    u8 unk32[0x16]; s8 reactionSourceId; u8 unk49; s16 reactionSourceKind, reactionSourceSubtype; u8 unk4E[2]; u32 flags; u8 unk54[6]; s8 alternateTargetId; u8 unk5B; void *unk5C; u8 unk60[4];
    s16 unk64; u8 unk66[0xA]; s32 unk70; u8 unk74[0x68];
    bActionDescriptor *descriptors; UnkTaskCallback actionCallback; s16 descriptorIndex, unkE6, previousDescriptorIndex, unkEA;
    u32 actionFlags, motionFlags, targetStatusFlags;
    bActorVector homePosition; bActorVector movementStep, goalPosition, turnInterpolation; f32 turnRate, moveSpeed, returnSpeed;
    s32 actionComplete; s16 actionDelay; u8 unk13A[2]; bActorVector gridPosition; u8 unk148[0xC];
    bActorModelNode *modelNodes; void *modelNodesCopy; f32 groundHeight;
    u8 unk160[0x7C]; UnkTask *actionTask;
    u8 unk1E0[0x18]; s16 sharedMotionTimer; u8 unk1FA[0xA]; s16 idleDescriptorOverride;
    u8 unk206[6]; s16 effectActionKind, effectActionSubtype, effectOriginalKind, effectOriginalSubtype; u8 unk214[0x84];
    bActorCommandNode *commandNodes;
} bActorState;
typedef struct bActorCommandCondition {
    u8 unk0[0x10]; s16 unk10, unk12;
} bActorCommandCondition;

struct bActorCommandEntry {
    s16 commandId, category; u8 unk4[8]; bActorCommandCondition *condition;
};

typedef struct bActorModelResource {
    u8 unk0[8]; void *modelData; char fileName[0x20]; void *modelNodes; bActorCommandEntry *commands;
} bActorModelResource;
typedef struct bActorWork {
    void *model; u8 unk4[4]; void *textures; u8 unkC[4]; bActorModelResource *resource;
    s16 nodeCount, unk16, unk18, unk1A; bActorVector position;
    bActorAngles angles; bActorVector scale; void *unk40;
    u8 drawFlags, unk45[3]; void *unk48;
    bActorState *actor;
} bActorWork;
typedef struct bActionOverrideView {
    u8 unk0[0x3C]; u32 unk3C; u8 unk40[0x10]; UnkTask *unk50; u8 unk54[0x1A]; s16 unk6E;
} bActionOverrideView;
typedef struct bActorRootView {
    u8 unk0[8]; UnkTask *unk8; bActorCommandEntry *unkC, *unk10;
    u8 unk14[0x54]; void *unk68; u32 unk6C; u8 unk70[0x8C]; void *unkFC; u8 unk100[0x80]; bActorCommandNode *unk180, *unk184;
} bActorRootView;
typedef struct bActionSlotState {
    u32 actionCode; s8 targetId; u8 unk5; s16 actionSubtype; s8 unk8; u8 actionRecorded, unkA[3]; s8 unkD; u8 unkE[2];
} bActionSlotState;

typedef struct bActorModelTemplate {
    void *model; u8 unk4[4]; void *textures; u8 unkC[4]; bActorModelResource *resource;
    s16 nodeCount, unk16, unk18, unk1A; bActorVector position;
    bActorAngles angles; bActorVector scale; void *unk40;
    u8 drawFlags, unk45[3]; void *unk48;
} bActorModelTemplate;
typedef struct bActorModelDefinition {
    u8 unk0[4]; bActorModelTemplate *modelTemplate;
} bActorModelDefinition;
typedef struct bActorCreationRecord {
    u8 unk0[4]; bActorModelDefinition *definition; u8 unk8[4];
    bActionDescriptor *descriptors;
} bActorCreationRecord;
typedef struct bActorActionOwnerView {
    s16 slotId, modelId;
} bActorActionOwnerView;

typedef struct bActionStdFileHeader {
    s16 unk0, unk2; u32 unk4, descriptorCount, unkC;
} bActionStdFileHeader;

typedef struct bActionStdTable {
    s16 unk0, unk2; void *unk4; u32 descriptorCount; bActionDescriptor *descriptors;
    s16 unk10, unk12; void *unk14, *unk18, *unk1C;
} bActionStdTable;
typedef struct bActorLoadContext {
    bActorModelResource *resource; bActorModelTemplate *modelTemplate;
} bActorLoadContext;
typedef struct bEffectMotionState {
    s16 motionId; u8 unk2[2]; f32 frame;
} bEffectMotionState;
typedef struct bEffectMotionWork {
    void *model; u8 unk4[4]; void *textures; u8 unkC[4]; bActorModelResource *resource;
    s16 unk14, unk16, unk18, unk1A; bActorVector position;
    bActorAngles angles; bActorVector scale; void *unk40;
    u8 drawFlags, unk45[3]; void *unk48; bEffectMotionState *effect;
} bEffectMotionWork;
typedef struct bEffectMotionHeader {
    u32 unk0, frameCount;
} bEffectMotionHeader;

void mlkBuildFileName(UnkTask *, s16, s16, char *);
void *bActionFindMlkFile(UnkTask *, s16, s16);
s32 bActionCanUseSharedEffectEntries(UnkTask *);
void bActorDispatchActionEffects(UnkTask *);
void bActorDispatchSharedMotionEffects(UnkTask *);
void bActorFlushPendingActionCompletion(bActorState *);
void bActorGetTaskPosition(UnkTask *, bActorVector *);
void bActorGetModelNodeWorldPosition(UnkTask *, bActorVector *);
void bActorCalcRadialWorldPosition(bActorVector *, s8, f32, f32);
s32 bActionGetActiveActorPair(s16 *, s16 *);
void bActionGetRequestedActorPair(s16 *, s16 *);
s8 bActorCollectOpponentsInGridArea(UnkTask *, s16 *, s8, s8, bActorVector *, s8);
s32 isOnOpposingSide(s8, UnkTask *);
s32 fn_8001DB44(UnkTask *, s8);
s32 bActorIsTargetId(s8, UnkTask *);
void bActorRecordCompletedAction(bActorState *);
s16 bActorFindActionStartDelay(UnkTask *, bActorCommandEntry *);
void bActorSetConditionalActionDelay(UnkTask *, s8, bActorCommandEntry *);
s32 bActorGetTargetWorldPosition(UnkTask *, bActorVector *);
UnkTask *bActorGetTargetTask(UnkTask *);
void fn_8001E138(bActorVector *, bActorVector *, bActorAngles *);
void bActorCalcTargetLineOffsetPosition(bActorVector *, bActorVector *, UnkTask *, bActorVector *);
void bActorCalcSceneLineNodeOffsetPosition(bActorVector *, bActorVector *, UnkTask *);
void bActorLocalToNodeWorldPointXZ(bActorVector *, bActorVector *, UnkTask *);
void bActorLocalToNodeWorldPoint(bActorVector *, bActorVector *, UnkTask *);
void taskLocalToWorldPoint(bActorVector *, bActorVector *, UnkTask *);
void taskRotatePointAroundPivot(bActorVector *, bActorVector *, UnkTask *);
void bActorGetAnglesById(bActorAngles *, s8);
void bActorGetGridPositionById(bActorVector *, s8);
void bActorGetWorldPositionById(bActorVector *, s8);
s32 bActorPollActionCompletion(UnkTask *);
s32 fn_8001EB6C(bActorState *);
s32 bActorStartDescriptorMotion(UnkTask *, s16);
s32 bActorResolveMotionTransition(UnkTask *, s16, s16 *, s16);
s32 bActorGetActionTargetPosition(UnkTask *, bActorVector *);
s32 bActorGetPreviewTargetPosition(UnkTask *, bActorVector *);
void taskFaceTarget(s8, s8);
s32 bActorCopyMovementAndTurnState(UnkTask *, UnkTask *);
s32 beginTurnTowardTarget(UnkTask *);
void bActorFaceOriginIfRequested(UnkTask *);
s32 bActorFindDescriptorIndex(bActorWork *, s16, s16);
void bActorCreateFromStdDescriptors(bActorCreationRecord *);
s32 bActionFindInitialDescriptorIndex(bActionDescriptor *);
s16 bActorSelectActionDescriptor(bActorWork *, s16, s16, s8);
s32 bActorRequestTargetedAction(UnkTask *, s16, s8);
s32 actorCanSwitchToKind(UnkTask *, s16);
s32 bActorUsesActiveActionEffects(s16);
s32 bActionUsesSharedMotion(s16, s16, UnkTask *);
s32 bActorUsesSharedActionMotion(UnkTask *);
void bActorSubstituteSharedMotionAction(s16 *, s16 *, UnkTask *);
void bActorRestoreOriginalAction(bActorState *);
void bActorGetOriginalActionKey(UnkTask *, s16 *, s16 *);
void bActorApplyActionWithTemporaryKey(UnkTask *, s16, s16, s32);
void bActorUnregisterTask(UnkTask *);
s32 bActionGetPartyMlkIndex(void);
u32 bActionGetPartyModelMask(s32);
s32 bActorRequestHitReaction(s8, s8, s16);
s32 bActorRequestTargetedActionById(s8, s16, s8);
UnkTask *bActorFindTaskById(s8);
UnkTask *bActorGetTaskByIdOrDefault(s8);
s32 bActorTaskExists(s8);
void bActorApplyOriginalAction(UnkTask *);
s32 bActionCodeToKind(u32, u32 *);
s16 bActorGetStatusActionSubtype(bActorState *);
void bActorLoadStdFromCache(char *, char *);
void bActorLoadStdFromDirectory(char *, char *);
void bEffectLoopModelMotionTask(UnkTask *);
s32 bActorSelectPreviewAction(UnkTask *);
void bActorPreviewTask(UnkTask *);
s32 bActorSelectBattleAction(UnkTask *);
void bActorBattleTask(UnkTask *);
void actorPushStateHistory(bActorState *, s8);
s8 bActorModelFileNameToPartyIndex(char *);

#endif
