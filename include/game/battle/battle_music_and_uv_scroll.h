#ifndef GAME_BATTLE_BATTLE_MUSIC_AND_UV_SCROLL_H
#define GAME_BATTLE_BATTLE_MUSIC_AND_UV_SCROLL_H

#include "game/task.h"
#include "game/model/model_node_lookup.h"

/* [V] GEAE8P loads and stores in 8007D42C-8007DFC0 establish these
 * field widths and the 0x14/0x4C array strides. [I] Partial storage views;
 * the original structure names and the meanings of unused fields are unknown. */
typedef struct battleMusicActorHpView {
    u8 unk0[0x14];
    s32 currentHp, maximumHp;
} battleMusicActorHpView;

typedef struct battleMusicEnemyHpView {
    u8 unk0[0x24];
    s32 maximumHp;
} battleMusicEnemyHpView;

typedef struct battleMusicRosterSnapshot {
    s16 actorIds[12];
} battleMusicRosterSnapshot;

typedef struct bStageUvScrollModelView {
    bModelTreeNode *node;
    u8 unk4[0x48];
} bStageUvScrollModelView;

typedef struct bStageUvScrollGroupView {
    bStageUvScrollModelView *models;
    u8 unk4[8];
    u8 modelCount;
    u8 unkD[7];
} bStageUvScrollGroupView;

typedef struct bStageUvScrollStageView {
    u8 unk0[0x20];
    s32 groupIndex;
    u8 unk24[4];
    bStageUvScrollGroupView *groups;
} bStageUvScrollStageView;

typedef struct bStageUvScrollRequest {
    s16 modelIndex, nodeIndex, scrollU, scrollV;
} bStageUvScrollRequest;

typedef struct bStageUvScrollCommand {
    u8 unk0[0xC];
    bStageUvScrollRequest *parameters;
} bStageUvScrollCommand;

typedef struct bStageUvScrollState {
    u8 unk0[4];
    s16 scrollU, scrollV;
} bStageUvScrollState;

typedef struct bStageUvScrollWork {
    bModelTreeNode *node;
    u8 unk4[0x48];
    bStageUvScrollState *scrollState;
    u8 unk50[8];
} bStageUvScrollWork;

typedef char bStageUvScrollModelSizeCheck[sizeof(bStageUvScrollModelView) == 0x4C ? 1 : -1];
typedef char bStageUvScrollGroupSizeCheck[sizeof(bStageUvScrollGroupView) == 0x14 ? 1 : -1];
typedef char bStageUvScrollWorkSizeCheck[sizeof(bStageUvScrollWork) == 0x58 ? 1 : -1];

void battleDynamicMusicTask(UnkTask *);
void battleStaticMusicTask(UnkTask *);
void bStageCreateNodeUvScrollTask(bStageUvScrollCommand *);

#endif
