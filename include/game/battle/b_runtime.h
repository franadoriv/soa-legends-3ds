#ifndef GAME_BATTLE_B_RUNTIME_H
#define GAME_BATTLE_B_RUNTIME_H

#include "game/task.h"

typedef void (*bQueuedCallback)(void *);
typedef struct bCallbackNode bCallbackNode;
struct bCallbackNode {
    bQueuedCallback callback; void *userData;
    bCallbackNode *previous, *next; u32 flags;
};

/* [V] Access widths, strides and reset/allocation extents checked throughout
 * 8002F598-800309C0. [I] Partial views, not historical engine declarations. */
typedef struct bRuntimeContextView {
    u8 unk0[8]; UnkTask *resourceActorTask; u8 unkC[8]; s8 unk14[9][9]; u8 unk65[3];
    UnkTask *loaderTask; u32 flags; s16 unk70; s8 unk72; u8 unk73, unk74[0x50];
    bCallbackNode *drawCallbacks; u8 unkC8[0x24]; f32 unkEC; u8 unkF0[0xA4];
    u32 inputHistory[10], inputIdleFrames, inputHistoryIndex; u8 unk1C4[0xC];
} bRuntimeContextView;
typedef struct bMotionResourceActorView {
    u8 unk0[0x228]; void *motionResource;
} bMotionResourceActorView;
typedef struct bActorLoadRequestView {
    s16 slotId, modelId; u8 unk4[0x48]; bMotionResourceActorView *actor;
} bActorLoadRequestView;
typedef struct bResourceLoaderWork {
    s32 completionCountdown, resourceIds[128];
} bResourceLoaderWork;
typedef struct bResourceRequestView {
    s32 resourceId; void *data; char fileName[0x10]; s32 cacheId;
} bResourceRequestView;
typedef struct bPersistentFlagsView {
    u8 unk0[0x88]; u32 flags;
} bPersistentFlagsView;
typedef struct bInputPatterns { u32 masks[3][10]; } bInputPatterns;
typedef struct bRuntimeConstantPool {
    bInputPatterns inputPatterns;
    char partyModelNameFormat[12], invalidModelIdMessage[28], opponentModelNameFormat[12], extendedModelNameFormat[12], sharedEffectModelName[16];
} bRuntimeConstantPool;
typedef struct bLoaderDelayCounter { s32 frames; u8 unk4[4]; } bLoaderDelayCounter;

typedef char bRuntimeContextSizeCheck[sizeof(bRuntimeContextView) == 0x1D0 ? 1 : -1];
typedef char bCallbackNodeSizeCheck[sizeof(bCallbackNode) == 0x14 ? 1 : -1];
typedef char bResourceLoaderWorkSizeCheck[sizeof(bResourceLoaderWork) == 0x204 ? 1 : -1];
typedef char bResourceRequestSizeCheck[sizeof(bResourceRequestView) == 0x1C ? 1 : -1];
typedef char bRuntimeConstantPoolSizeCheck[sizeof(bRuntimeConstantPool) == 0xC8 ? 1 : -1];

s32 bInputHistoryMatchesPattern(s8);
void bClearInputHistory(void);
void fn_8002F670(void);
s32 bIsResourceLoadGateOpen(void);
void bUpdateRuntimeAndInputHistory(void);
s32 bActorQueueUntrackedStdLoads(s8, UnkTask *);
s32 bActorQueueModelAndStdLoads(s8, s32, UnkTask *);
void bActorQueuePartySpecialMlkFiles(void);
void bActorQueueOpponentMlkFiles(void);
void bEnqueueDrawCallback(bQueuedCallback, void *, u32);
void bFlushDrawCallbacks(void);
UnkTaskCallback bGetActorTaskCallback(s16);
void bInitTextureStorage(void);
void bInitRuntimeState(void);
void bActorBindLoadedResourceById(s32);
s32 bActorPollResourceLoads(s32 *, s32);
void bResourceLoaderTask(UnkTask *);
void bCreateResourceLoaderTask(void);
/* [V] The id word is narrowed at comparisons/formatting, but forwarded whole
 * to the normalizer on the final branch. */
s32 bActorBuildModelFileName(char *, s32, s16);

#endif
