#ifndef GAME_BATTLE_B_COMMAND_H
#define GAME_BATTLE_B_COMMAND_H

#include "game/task.h"
#include "game/battle/b_std_entry_loader.h"

typedef bStdEntry bCommandEntry;

/* [V] Access widths/strides checked in 80008308-80009874 and 8003DE8C.
 * [I] Partial runtime views; historical field names are unknown. */
typedef struct bCommandCondition {
    s16 actionKind; u8 unk2[2]; s16 actionSubtype; u8 unk6[2]; s32 resourceId;
} bCommandCondition;

typedef struct bCommandRange {
    s16 actionKind, actionSubtype, startIndex, endIndex;
    struct bCommandRange *next, *previous;
} bCommandRange;

typedef struct bCommandActorView {
    s8 slotId; u8 unk1[5]; s16 actionKind, actionSubtype;
    u8 unkA[0x46]; u32 flags; u8 unk54[0x98];
    u32 actionFlags, motionFlags; u8 unkF4[0x70]; f32 unk164;
} bCommandActorView;

typedef struct bCommandResourceView {
    u8 unk0[0x30]; bCommandEntry *commands;
} bCommandResourceView;

typedef struct bCommandWorkView {
    u8 unk0[0x10]; bCommandResourceView *resource;
    u8 unk14[0x38]; bCommandActorView *actor;
} bCommandWorkView;

typedef struct bCommandRootView {
    u8 unk0[0xC]; bCommandEntry *unkC, *unk10;
    u8 unk14[0xDC]; s16 categoryFilter; u8 unkF2[0x8E];
    bCommandRange *unk180, *unk184;
} bCommandRootView;

extern bCommandRootView lbl_8030A10C;

s32 bCommandDispatchAll(UnkTask *, bCommandEntry *);
s32 bCommandDispatchRange(UnkTask *, bCommandEntry *, bCommandRange *);
s32 bCommandDispatchMatchingRanges(UnkTask *, s16, s16, bCommandEntry *, bCommandRange *);
s32 bCommandDispatchActionRanges(UnkTask *, s16, s16, bCommandEntry *, bCommandRange *);
s32 bCommandDispatchAllForAction(UnkTask *, s16, s16, bCommandEntry *);
s32 bCommandDispatchRangeForAction(UnkTask *, s16, s16, bCommandEntry *, bCommandRange *, u8);
bCommandRange *bCommandBuildRangeList(bCommandEntry *);
bCommandRange *bCommandAllocActionRange(bCommandEntry *, s16, s16);
s32 bCommandFindActionRange(bCommandEntry *, s16, s16, s16 *, s16 *, s32);

#endif
