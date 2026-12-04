#ifndef GAME_FIELD_SKY_MAP_REVEAL_H
#define GAME_FIELD_SKY_MAP_REVEAL_H

#include "types.h"

/* [V] All accesses checked in 8016D12C-8016E220.
 * [I] Original declarations are unknown. */
typedef struct skyMapCell { s32 column,row; } skyMapCell;
typedef struct skyMapGrid { f32 originX,originZ,cellSizeX,cellSizeZ,wrapWidth,wrapDepth; } skyMapGrid;
typedef struct skyMapPosition { f32 x,y,z; } skyMapPosition;

#ifdef __MWERKS__
typedef char skyMapCellSizeCheck[sizeof(skyMapCell)==8?1:-1];
typedef char skyMapGridSizeCheck[sizeof(skyMapGrid)==0x18?1:-1];
#endif

void skyMapProjectRevealedCells(u32,u32,u32 *),skyMapConvert(u32);
void skyMapWorldToCell(skyMapCell *,skyMapGrid *,f32,f32);
void skyMapRevealPosition(skyMapCell *,skyMapPosition *);
s32 skyMapRevealPositionIfEnabled(skyMapPosition *);

#endif
