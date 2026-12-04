#include "game/field/sky_map_reveal.h"

/* [V] Complete reference bodies and assigned data read in 8016D12C-8016E220.
 * [I] Original declarations and invalid-input preconditions remain unknown. */
typedef skyMapCell Cell;
typedef skyMapGrid Map;
typedef skyMapPosition Position;
typedef struct skyMapStatusView { u8 unk0[0x30]; s8 mapVersion; } skyMapStatusView;
extern skyMapStatusView lbl_80310A1C;
extern u32 lbl_80310B3C[];
extern f32 fn_80291888(f32);
extern void debugPrintf(const char *,...);
extern u16 skyMapVersion1RevealMask[12];

const char skyMapConversionOrderErrorFormat[]="NotConvertSkyMap %d %d";
const char skyMapInvalidVersionErrorFormat[]="NoConvert SkyMap %d";
Map skyMapGrids[3]={
    {-4800.0f,-1200.0f,600.0f,600.0f,-1.0f,-1.0f},
    {-4950.0f,-3600.0f,900.0f,900.0f,-1.0f,-1.0f},
    {-8400.0f,-4800.0f,1200.0f,1200.0f,16800.0f,14400.0f}
};

enum { SKY_FIRST_BIT=0x520, SKY_ENABLED_BIT=0x442, SKY_FULL_BIT=0x635 };
#define READ_FLAG(bit) ((lbl_80310B3C[(u32)(bit)/32]&(1u<<((u32)(bit)%32)))!=0)
#define SET_CELL(cell) do { \
    if((u32)(cell).column<14 && (u32)(cell).row<12) { \
        u32 bit=(cell).row*14+(cell).column+SKY_FIRST_BIT; \
        lbl_80310B3C[bit/32]|=1u<<(bit%32); \
    } \
} while(0)
#define MASKED_CELL(cell) do { \
    if(skyMapVersion1RevealMask[(cell).row]&(1u<<(cell).column)) SET_CELL(cell); \
} while(0)
#define CONVERT_CORNER_MASKED(xValue,yValue) do { \
    skyMapWorldToCell(&cornerCell,destinationGrid,(xValue),(yValue)); \
    /* [V] The row comparison can admit the mask read before the inner bounds check. */ \
    if(((u32)cornerCell.column<14 && (u32)cornerCell.row<12 && centerCell.column!=cornerCell.column) || centerCell.row!=cornerCell.row) MASKED_CELL(cornerCell); \
} while(0)
#define CONVERT_CORNER(xValue,yValue) do { \
    skyMapWorldToCell(&cornerCell,destinationGrid,(xValue),(yValue)); \
    if(centerCell.column!=cornerCell.column || centerCell.row!=cornerCell.row) SET_CELL(cornerCell); \
} while(0)

#pragma dont_inline off
static inline void clear_flag(u32 bit)
{
    lbl_80310B3C[bit/32]&=~(1u<<(bit%32));
}
static inline u32 read_flag(u32 bit)
{
    return (lbl_80310B3C[bit/32]&(1u<<(bit%32)))!=0;
}

#pragma dont_inline on

/* NON_MATCHING: skyMapProjectRevealedCells - map/coordinate registers and neighbor bound-load scheduling differ */
void skyMapProjectRevealedCells(u32 destinationVersion,u32 sourceVersion,u32 *revealedBits)
{
    Cell centerCell,cornerCell;
    Map *destinationGrid;
    Map *sourceGrid=&skyMapGrids[sourceVersion];
    f32 revealOffsetX=0.125f*sourceGrid->cellSizeX;
    f32 revealOffsetZ=0.125f*sourceGrid->cellSizeZ;
    f32 z,x,plusZ,plusX,minusZ,minusX;
    s32 cellIndex=0;
    destinationGrid=&skyMapGrids[destinationVersion];
    if(destinationVersion==1) {
        for(;cellIndex<168;++cellIndex) {
            if(revealedBits[cellIndex/32]&(1u<<(cellIndex%32))) {
                f32 column=0.5f+(f32)(cellIndex%14);
                f32 row=0.5f+(f32)(cellIndex/14);
                x=column*sourceGrid->cellSizeX+sourceGrid->originX;
                z=row*sourceGrid->cellSizeZ+sourceGrid->originZ;
                skyMapWorldToCell(&centerCell,destinationGrid,x,z);
                MASKED_CELL(centerCell);
                plusX=x+revealOffsetX; plusZ=z+revealOffsetZ;
                CONVERT_CORNER_MASKED(plusX,plusZ);
                minusX=x-revealOffsetX;
                CONVERT_CORNER_MASKED(minusX,plusZ);
                minusZ=z-revealOffsetZ;
                CONVERT_CORNER_MASKED(plusX,minusZ);
                CONVERT_CORNER_MASKED(minusX,minusZ);
            }
        }
    } else {
        for(;cellIndex<168;++cellIndex) {
            if(revealedBits[cellIndex/32]&(1u<<(cellIndex%32))) {
                f32 column=0.5f+(f32)(cellIndex%14);
                f32 row=0.5f+(f32)(cellIndex/14);
                x=column*sourceGrid->cellSizeX+sourceGrid->originX;
                z=row*sourceGrid->cellSizeZ+sourceGrid->originZ;
                skyMapWorldToCell(&centerCell,destinationGrid,x,z);
                SET_CELL(centerCell);
                plusX=x+revealOffsetX; plusZ=z+revealOffsetZ;
                CONVERT_CORNER(plusX,plusZ);
                minusX=x-revealOffsetX;
                CONVERT_CORNER(minusX,plusZ);
                minusZ=z-revealOffsetZ;
                CONVERT_CORNER(plusX,minusZ);
                CONVERT_CORNER(minusX,minusZ);
            }
        }
    }
}

#pragma dont_inline off
/* NON_MATCHING: skyMapConvert - normalized bit-test comparison and scratch-word register allocation differ */
void skyMapConvert(u32 destinationVersion)
{
    /* [V] The reference writes each of the 168 used scratch bits separately. */
    u32 revealedBits[6];
    s32 cellIndex;
    u32 sourceVersion=(s32)lbl_80310A1C.mapVersion;
    if(sourceVersion==0 && destinationVersion==0) {
        cellIndex=0;
        do {
            clear_flag(cellIndex+SKY_FIRST_BIT);
        } while(++cellIndex<168);
    } else if(sourceVersion>=destinationVersion) {
        debugPrintf(skyMapConversionOrderErrorFormat,sourceVersion,destinationVersion);
    } else if(destinationVersion>=3) {
        debugPrintf(skyMapInvalidVersionErrorFormat,destinationVersion);
    } else {
        cellIndex=0;
        for(;;) {
            if(read_flag(cellIndex+SKY_FIRST_BIT)==1) revealedBits[cellIndex/32]|=1u<<(cellIndex%32);
            else {
                s32 shift=cellIndex%32;
                s32 word=cellIndex/32;
                revealedBits[word]&=~(1u<<shift);
            }
            if(++cellIndex>=168) break;
        }
        cellIndex=0;
        do {
            clear_flag(cellIndex+SKY_FIRST_BIT);
        } while(++cellIndex<168);
        skyMapProjectRevealedCells(destinationVersion,sourceVersion,revealedBits);
        lbl_80310A1C.mapVersion=destinationVersion;
    }
}

#pragma dont_inline on
void skyMapWorldToCell(Cell *outCell,Map *grid,f32 x,f32 z)
{
    x-=grid->originX; z-=grid->originZ;
    if(0.0f<grid->wrapWidth) {
        if(0.0f>x) x=grid->wrapWidth+x;
        else if(grid->wrapWidth<=x) x-=grid->wrapWidth;
        if(0.0f>z) z=grid->wrapDepth+z;
        else if(grid->wrapDepth<=z) z-=grid->wrapDepth;
    }
    outCell->column=(s32)fn_80291888(x/grid->cellSizeX);
    outCell->row=(s32)fn_80291888(z/grid->cellSizeZ);
}

#define VISIT_MASKED(cell) do { \
    if((u32)(cell).column<14 && (u32)(cell).row<12 && (skyMapVersion1RevealMask[(cell).row]&(1u<<(cell).column))) SET_CELL(cell); \
} while(0)
#define POSITION_CORNER(xValue,yValue) do { \
    skyMapWorldToCell(&cornerCell,grid,(xValue),(yValue)); \
    if(outCell->column!=cornerCell.column || outCell->row!=cornerCell.row) SET_CELL(cornerCell); \
} while(0)
#define POSITION_CORNER_MASKED(xValue,yValue) do { \
    skyMapWorldToCell(&cornerCell,grid,(xValue),(yValue)); \
    if((u32)cornerCell.column<14 && (u32)cornerCell.row<12 && (outCell->column!=cornerCell.column || outCell->row!=cornerCell.row)) MASKED_CELL(cornerCell); \
} while(0)

void skyMapRevealPosition(Cell *outCell,Position *position)
{
    Cell cornerCell;
    u32 mapVersion=(s32)lbl_80310A1C.mapVersion;
    Map *grid;
    f32 revealOffsetX,revealOffsetZ;
    f32 revealFraction=0.125f;
    if(mapVersion>=3) mapVersion=2;
    grid=&skyMapGrids[mapVersion];
    revealOffsetX=grid->cellSizeX*revealFraction; revealOffsetZ=grid->cellSizeZ*revealFraction;
    skyMapWorldToCell(outCell,grid,position->x,position->z);
    if(mapVersion!=1 || READ_FLAG(SKY_FULL_BIT)) {
        s32 column=outCell->column;
        s32 row=outCell->row;
        if((u32)column<14 && (u32)row<12) {
            u32 bit=row*14+column+SKY_FIRST_BIT;
            lbl_80310B3C[bit/32]|=1u<<(bit%32);
        }
        skyMapWorldToCell(&cornerCell,grid,position->x+revealOffsetX,position->z+revealOffsetZ);
        if(outCell->column!=cornerCell.column || outCell->row!=cornerCell.row) {
            s32 row=cornerCell.row;
            if((u32)cornerCell.column<14 && (u32)cornerCell.row<12) {
                u32 bit=row*14+cornerCell.column+SKY_FIRST_BIT;
                lbl_80310B3C[bit/32]|=1u<<(bit%32);
            }
        }
        skyMapWorldToCell(&cornerCell,grid,position->x-revealOffsetX,position->z+revealOffsetZ);
        if(outCell->column!=cornerCell.column || outCell->row!=cornerCell.row) {
            s32 row=cornerCell.row;
            if((u32)cornerCell.column<14 && (u32)cornerCell.row<12) {
                u32 bit=row*14+cornerCell.column+SKY_FIRST_BIT;
                lbl_80310B3C[bit/32]|=1u<<(bit%32);
            }
        }
        skyMapWorldToCell(&cornerCell,grid,position->x+revealOffsetX,position->z-revealOffsetZ);
        if(outCell->column!=cornerCell.column || outCell->row!=cornerCell.row) {
            s32 row=cornerCell.row;
            if((u32)cornerCell.column<14 && (u32)cornerCell.row<12) {
                u32 bit=row*14+cornerCell.column+SKY_FIRST_BIT;
                lbl_80310B3C[bit/32]|=1u<<(bit%32);
            }
        }
        skyMapWorldToCell(&cornerCell,grid,position->x-revealOffsetX,position->z-revealOffsetZ);
        if(outCell->column!=cornerCell.column || outCell->row!=cornerCell.row) {
            s32 row=cornerCell.row;
            if((u32)cornerCell.column<14 && (u32)cornerCell.row<12) {
                u32 bit=row*14+cornerCell.column+SKY_FIRST_BIT;
                lbl_80310B3C[bit/32]|=1u<<(bit%32);
            }
        }
    } else {
        VISIT_MASKED(*outCell);
        POSITION_CORNER_MASKED(position->x+revealOffsetX,position->z+revealOffsetZ);
        POSITION_CORNER_MASKED(position->x-revealOffsetX,position->z+revealOffsetZ);
        POSITION_CORNER_MASKED(position->x+revealOffsetX,position->z-revealOffsetZ);
        POSITION_CORNER_MASKED(position->x-revealOffsetX,position->z-revealOffsetZ);
    }
}

s32 skyMapRevealPositionIfEnabled(Position *position)
{
    Cell cell;
    if(!READ_FLAG(SKY_ENABLED_BIT)) return 0;
    skyMapRevealPosition(&cell,position);
    return 1;
}

u16 skyMapVersion1RevealMask[12]={0,0,0,0x03F8,0x03FE,0x03FE,0x01FE,0x01FE,0x01FE,0x00F8,0x0078,0};

/* [V] Assigned zero tail after the compiler-generated used zero. */
__declspec(section ".sdata2") const f32 lbl_8034AC9C=0.0f;
