#ifndef GAME_FIELD_FLD_UTILITIES_H
#define GAME_FIELD_FLD_UTILITIES_H

#include "types.h"

/* [V] Field widths and offsets checked against this unit's GEAE8P loads/stores.
 * [I] These are local views of the shared actor and rendering structures. */
typedef struct fldVector3 {
    f32 x, y, z;
} fldVector3;

typedef struct fldIntVector3 {
    s32 x, y, z;
} fldIntVector3;

typedef struct fldManshipActorView {
    u8 pad0[0x38];
    fldVector3 position;
    u8 pad44[0x136];
    u16 id;
} fldManshipActorView;

typedef struct fldManshipState {
    u8 active;
    u8 bytes[0x6F];
} fldManshipState;

typedef struct fldManshipSaveTable {
    u16 ids[0x40];
    u8 records[0x40][0x2E];
} fldManshipSaveTable;

typedef struct gfxTexturedColorVertex {
    fldVector3 position;
    f32 u, v;
    u32 color;
} gfxTexturedColorVertex;

typedef struct gfxObjectTransform {
    void *textureList;
    void *object;
    fldVector3 translation;
    fldIntVector3 rotation;
    fldVector3 scale;
} gfxObjectTransform;

typedef struct gfxQuadUV {
    s16 u, v;
} gfxQuadUV;

typedef struct gfxQuad {
    void *textureList;
    fldVector3 points[4];
    u32 colors[4];
    gfxQuadUV texcoords[4];
    fldVector3 *positions;
    u32 *vertexColors;
    gfxQuadUV *uvs;
    s32 vertexCount;
    fldVector3 translation;
    fldIntVector3 rotation;
    fldVector3 scale;
} gfxQuad;

void fldManshipStoreState(u16 id, const fldManshipState *state);
s32 fldManshipIsNewState(void);
fldManshipState *fldManshipAcquireState(fldManshipActorView *actor);
void fldWorldToCellLocalPos(fldVector3 *point, fldVector3 *result);
void vecSetLength(fldVector3 *vector, f32 length);
s32 findEntryIndex(const void *base, const void *key, s32 entryCount, s32 entrySize);
s32 countDecimalDigits(s32 number);
/* [V] Both original callers in CAC04 pass digits 1..10, counted down from
 * 90278(number). Full caller/helper bodies and all active references checked. */
s32 getDecimalDigit(s32 number, s32 digitPosition);
void gfxDrawTexturedRect(u32 texture, u32 color, f32 x, f32 y, f32 priority,
    f32 width, f32 height, f32 u, f32 v, f32 uWidth, f32 vHeight);
void zeroBytes(u8 *bytes, u32 size);
f32 fldCalcBlendWeight(s32 sampleX, s32 sampleZ, f32 targetX, f32 targetZ);
void drawObjectWithTransform(gfxObjectTransform *transform);
void drawTransformedObject(gfxObjectTransform *transform);
void gfxDrawTransformedQuad(s32 useQuadRotation, gfxQuad *quad);
void gfxInitQuad(gfxQuad *quad);
void mldScrollObjectUV(void *object, s32 uOffset, s32 vOffset);
void fldGetWorldCellCenter(fldVector3 *point, fldVector3 *result);
void fldGridCellToWorldCenter(fldIntVector3 *grid, fldVector3 *result);
s32 fldMakeCellRelativeAndClassify(fldVector3 *point, fldIntVector3 *grid);
void fldWorldToGridCell(fldVector3 *point, fldIntVector3 *grid);
s32 fldPollBattleResults(void);
void fldInitBattleResults(void);

#endif
