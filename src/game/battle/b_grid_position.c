#include "game/battle/b_grid_position.h"

extern const f32 lbl_80348AD8;
extern const f32 lbl_80348AC8;

/* ORIGINAL_BUG: bGridRowToWorldZ - dimensions other than 1, 2 and 3 return the never-assigned worldZ local (f1). */
/* NON_MATCHING: bGridRowToWorldZ - instructions agree except the compiler-generated integer-conversion bias references a local literal instead of external lbl_80348AD0. */
f32 bGridRowToWorldZ(s8 gridRow, u8 footprintSize)
{
    f32 worldZ;

    switch ((s8)footprintSize) {
    case 1:
        worldZ = (f32)(gridRow * 15 - 75);
        break;
    case 2:
        worldZ = (f32)(gridRow * 15 - 75);
        worldZ += lbl_80348AD8;
        break;
    case 3:
        worldZ = (f32)(gridRow * 15 - 75);
        worldZ += lbl_80348AC8;
        break;
    }
    return worldZ;
}
