#ifndef GAME_BATTLE_B_ACTOR_ACTION_HELPERS_H
#define GAME_BATTLE_B_ACTOR_ACTION_HELPERS_H

#include "types.h"
#include "game/task.h"

/* [V] Field widths and strides checked against every access in 8008100C-80081FEC.
 * [I] Names describe local uses; historical declarations/padding are unknown. */
typedef struct bActorStateRecordView {
    s32 actionState;
    u8 targetSlot;
    u8 unk5[3];
    u8 hitResult;
    u8 ready;
    u8 counterattackPending;
    u8 responseTarget;
    u8 responseMode;
    u8 unkD[3];
} bActorStateRecordView;

typedef struct bActorActionGridView {
    u8 unk0[4];
    s8 targetSlot;
    u8 unk5[3];
    u8 hitResult;
    s8 inflictedEffect;
    u8 counterattackPending;
    u8 responseTarget;
    u8 x;
    u8 y;
    u8 previousX;
    u8 previousY;
    u8 unk10[0x10];
} bActorActionGridView;

typedef struct bActorPendingResultView {
    u8 unk0[4];
    u32 flags;
    u8 unk8[0x2F];
    s8 resultPending;
    u8 unk38[4];
    s32 damage;
    u8 unk40[4];
    s16 effectCodes[4];
} bActorPendingResultView;

typedef struct bActorCombatStatsView {
    u8 unk0[0x14];
    s32 health;
    u8 unk18[4];
    u32 flags;
    u8 unk20[0x8C];
    s8 footprintWidth;
    u8 footprintHeight;
    s16 attributes;
    u8 unkB0[4];
    s16 counterattackChance;
    u8 unkB6[4];
    s16 baseCounterattackGain;
} bActorCombatStatsView;

typedef struct bBattleGridRow {
    s8 cells[11];
} bBattleGridRow;

typedef struct bActorWorldPositionView {
    f32 unk0;
    f32 x;
    f32 y;
    f32 unkC;
} bActorWorldPositionView;

typedef struct bActorPositionTableView {
    u8 unk0[0x18];
    bActorWorldPositionView entries[12];
} bActorPositionTableView;

extern s16 lbl_80302BF0[12];
extern bActorActionGridView lbl_80309174[12];
extern UnkTask *lbl_80309700[12];
extern bActorStateRecordView lbl_80309730[12];
extern bActorPositionTableView lbl_803097F0;
extern bActorCombatStatsView *lbl_80309DE4[12];
extern s8 lbl_80347334;
extern bBattleGridRow *lbl_80347350;
extern bBattleGridRow *lbl_80347354;

s32 bIsCurrentActionTarget(s32);
void bStartActorGridMove(s16);
void bResetActorActionState(s16, s32);
void bChangeActorActionState(s16, s32);
void bSetActorIdleState(s32, s32);
void bRestoreGridFootprintAndMarkActor(bActorActionGridView *, s16, s16, s8, s8);
void bClearActorGridMoveTrail(bActorActionGridView *, s16);
s32 bTryReserveActorGridPosition(bActorActionGridView *, s8, s8, s16);
s32 bTryPrepareCounterattack(s16, s16);
void bResolveAttackHit(s16, s16);
void bResolveCounterattackHit(s16, s16);
void bDispatchPendingActorResult(s16, s16);

#endif
