#ifndef GAME_SHIP_BATTLE_SB_COMMAND_GRID_H
#define GAME_SHIP_BATTLE_SB_COMMAND_GRID_H

#include "game/task.h"

/* [V] Read-only -1.2f pool entry, checked against the original .sdata2 bytes. */
extern const f32 sbCommandGridBaseDepth;

/* [V] Field widths and array strides checked in 80131500-801323F0.
 * [I] Names describe the observed menu/drawing roles. */
typedef struct sbCommandGridQuadColorView {
    u8 unk0[0x14];
    u32 argb;
} sbCommandGridQuadColorView;

typedef struct sbCommandGridImageView {
    u32 uvTableAddress;
    sbCommandGridQuadColorView *quads;
    s32 quadCount;
    u8 unkC[8];
    f32 x, y;
} sbCommandGridImageView;

typedef struct sbCommandGridDrawParams {
    sbCommandGridImageView *image;
    f32 depth, angle;
    s32 drawFlags, blendMode;
    f32 brightness, alpha;
} sbCommandGridDrawParams;

typedef struct sbCommandGridWork {
    s8 hidden;
    u8 unk1;
    s8 hideCursor, cursorRow;
    f32 pulseAlpha;
    s8 pulseDirection;
    s8 icons[8][4][4];
    s8 highlights[8][4];
    s8 characters[4];
    s8 selectedRow;
    u8 partyCount;
    u8 unkAF;
} sbCommandGridWork;

typedef struct sbCommandGridTask {
    UnkTaskCallback callback;
    UnkTask *next, *parent;
    u8 unkC[4];
    u32 inlineWorkSize;
    s32 inheritedValue;
    u8 flags, stateBytes[2], taskDepth, unk1C[4];
    f32 sortKey;
    sbCommandGridWork *work;
    sbCommandGridImageView **backgrounds;
    u8 unk2C[0x14];
} sbCommandGridTask;

typedef struct sbCommandGridCellUpdate {
    s8 column, row, layer, icon, highlight;
} sbCommandGridCellUpdate;

typedef struct sbCommandGridPartyStateView {
    u8 unk0[0x2D4];
    u8 partyCount;
} sbCommandGridPartyStateView;

#ifdef __MWERKS__
typedef char sbCommandGridWorkSize[sizeof(sbCommandGridWork) == 0xB0 ? 1 : -1];
typedef char sbCommandGridTaskSize[sizeof(sbCommandGridTask) == 0x40 ? 1 : -1];
typedef char sbCommandGridDrawSize[sizeof(sbCommandGridDrawParams) == 0x1C ? 1 : -1];
#endif

void sbCommandGridSetPartyCount(s8 partyCount);
void sbCommandGridSetSelectedRow(s8 selectedRow);
void sbCommandGridSetCharacters(const s8 *characters);
void sbCommandGridSetCursorRow(s8 row);
void sbCommandGridSetCursorHidden(s8 hidden);
void sbCommandGridSetCellHighlight(s8 column, s8 row, s8 highlight);
void sbCommandGridSetBaseIcon(s8 column, s8 row, s8 icon);
void sbCommandGridUpdateCell(const sbCommandGridCellUpdate *update);
void sbCommandGridSetHidden(s8 hidden);
void sbCommandGridRequestDestroy(void);
void sbCommandGridCreateTask(void);
void sbCommandGridTaskUpdate(UnkTask *task);
void sbCommandGridDrawCharacters(void);
void sbCommandGridDrawIconsAndCursor(void);
void sbCommandGridDrawBackground(void);
void sbCommandGridInit(void);

#endif
