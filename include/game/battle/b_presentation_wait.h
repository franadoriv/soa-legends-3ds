#ifndef GAME_BATTLE_B_PRESENTATION_WAIT_H
#define GAME_BATTLE_B_PRESENTATION_WAIT_H

#include "game/battle/b_mlk_loader.h"

typedef struct bMldFileRefNode {
    s32 modelFileId;
    u32 refCount;
    u8 unk8[8];
    struct bMldFileRefNode *next;
} bMldFileRefNode;

extern bMldFileRefNode *lbl_8034739C;

s32 bIsPresentationWorkIdle(void);
s16 bGetMldFileRefCountTotal(s32);

#endif
