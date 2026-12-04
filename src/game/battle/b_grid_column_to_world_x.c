#include "game/battle/b_grid_column_to_world_x.h"

extern const f32 lbl_80348AD8;
extern const f32 lbl_80348AC8;

/* ORIGINAL_BUG: bGridColumnToWorldX - dimensions other than 1, 2 and 3 return the never-assigned worldX local (f1). */
/* NON_MATCHING: bGridColumnToWorldX - instructions agree except the compiler-generated integer-conversion bias references a local literal instead of external lbl_80348AD0. */
f32 bGridColumnToWorldX(s8 gridColumn, u8 footprintWidth)
{
    f32 worldX;

    switch ((s8)footprintWidth) {
    case 1:
        worldX = (f32)(gridColumn * 15 - 75);
        break;
    case 2:
        worldX = (f32)(gridColumn * 15 - 75);
        worldX += lbl_80348AD8;
        break;
    case 3:
        worldX = (f32)(gridColumn * 15 - 75);
        worldX += lbl_80348AC8;
        break;
    }
    return worldX;
}
