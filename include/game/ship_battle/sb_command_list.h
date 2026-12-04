#ifndef GAME_SHIP_BATTLE_SB_COMMAND_LIST_H
#define GAME_SHIP_BATTLE_SB_COMMAND_LIST_H

#include "game/task.h"

/* [V] Access widths, strides and allocation sizes checked in 8012E404-8012F458.
 * [I] Original declarations and unnamed field meanings remain unknown. */
typedef struct sbCommandListImageQuadView { u8 unk0[0x14]; u32 color; } sbCommandListImageQuadView;
typedef struct sbCommandListImage {
    u32 uvAddress;
    sbCommandListImageQuadView *quads;
    u8 unk8[0xC];
    f32 x, y;
} sbCommandListImage;
typedef struct sbCommandListImages { sbCommandListImage *images[16]; } sbCommandListImages;
typedef struct sbCommandListWork {
    s8 hidden;
    u8 unk1;
    s8 mode;
    u8 unk3;
    s16 categoryMask;
    s8 selectedCategory;
    u8 pageCount;
    s8 pageIndex, selectedRow;
    u8 unkA[2];
    const u8 *rowText[6];
    s8 rowValues[6], rowIcons[6], enabledRows;
    u8 pageControlsVisible, categoryCursorVisible;
    s8 blinkDirection;
    f32 blinkAlpha;
} sbCommandListWork;
typedef struct sbCommandListTask {
    UnkTaskCallback callback;
    UnkTask *next, *parent;
    u8 unkC[4];
    u32 inlineWorkSize;
    s32 unk14;
    u8 flags, stateBytes[2], nestingDepth, unk1C[4];
    f32 sortKey;
    sbCommandListWork *work;
    sbCommandListImages *images;
    u8 unk2C[0x14];
} sbCommandListTask;

#ifdef __MWERKS__
typedef char sbCommandListWorkSize[sizeof(sbCommandListWork) == 0x38 ? 1 : -1];
typedef char sbCommandListImagesSize[sizeof(sbCommandListImages) == 0x40 ? 1 : -1];
typedef char sbCommandListTaskSize[sizeof(sbCommandListTask) == 0x40 ? 1 : -1];
#endif

void sbCommandListSetPageControlsVisible(u8 visible);
void sbCommandListSetCategoryCursorVisible(u8 visible);
void sbCommandListSetEnabledRows(s8 enabledRows);
void sbCommandListSetRowIcons(s8 *icons);
void sbCommandListSetRowValues(s8 *rowValues);
void sbCommandListSetRowText(const u8 **rowText);
void sbCommandListSetSelectedRow(s8 row);
void sbCommandListSetPageIndex(s8 pageIndex);
void sbCommandListSetPageCount(u8 pageCount);
void sbCommandListSetSelectedCategory(s8 category);
void sbCommandListSetCategoryMask(s16 mask);
void sbCommandListSetMode(s8 mode);
void sbCommandListSetHidden(s8 hidden);
void sbCommandListRequestDestroy(void);
void sbCommandListCreateTask(void);
void sbCommandListTaskUpdate(UnkTask *task);
void sbCommandListDrawCategoryCursor(void);
void sbCommandListDrawRows(void);
void sbCommandListDrawPanel(void);
void sbCommandListInitImages(void);
void sbCommandListReset(void);

#endif
