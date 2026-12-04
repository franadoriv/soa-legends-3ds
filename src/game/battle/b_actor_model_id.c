#include "game/battle/b_actor_model_id.h"

/* UNIT_STATUS: Matching */

typedef struct bActorModelIdRange {
    s16 baseModelId;
    s16 lastModelId;
} bActorModelIdRange;

typedef struct bActorModelIdRangeTable {
    bActorModelIdRange ranges[23];
} bActorModelIdRangeTable;

/* [V] Inclusive signed-halfword intervals, sentinel and trailing alignment
 * checked against this unit's complete 96-byte read-only contribution. */
const struct {
    bActorModelIdRangeTable rangeTable;
    u32 padding;
} bActorModelIdRanges = {
    {{
        {158, 162}, {163, 167}, {168, 172}, {173, 177},
        {178, 182}, {183, 187}, {188, 192}, {193, 197},
        {198, 202}, {203, 207}, {208, 212}, {213, 217},
        {218, 222}, {223, 227}, {228, 232}, {233, 237},
        {238, 242}, {243, 246}, {247, 248}, {249, 250},
        {251, 252}, {253, 254}, {-1, -1}
    }},
    0
};

s32 bActorResolveBaseModelId(s32 modelId)
{
    bActorModelIdRangeTable rangeTable = bActorModelIdRanges.rangeTable;
    s32 rangeIndex;

    if ((s16)modelId < 158) return modelId;
    for (rangeIndex = 0; rangeTable.ranges[rangeIndex].baseModelId != -1; rangeIndex++) {
        if ((s16)modelId >= rangeTable.ranges[rangeIndex].baseModelId && (s16)modelId <= rangeTable.ranges[rangeIndex].lastModelId) {
            return rangeTable.ranges[rangeIndex].baseModelId;
        }
    }
    return modelId;
}
