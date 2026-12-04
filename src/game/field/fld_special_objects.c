#include "game/field/fld_special_objects.h"
#include "game/memory.h"

typedef union fldSpecialGameFlagsView {
    u32 bits[0xD58 / sizeof(u32)];
    struct {
        u8 unk0[0xC8];
        u32 unkC8;
        u8 unkCC[0x70];
        u32 unk13C;
    } fields;
} fldSpecialGameFlagsView;
typedef struct fldSpecialScriptStateView {
    u8 unk0[0x1874];
    s32 unk1874;
} fldSpecialScriptStateView;

extern fldSpecialActorWork *lbl_80347450;
extern UnkTask *lbl_80346C30;
extern fldSpecialScriptStateView lbl_8030CEA0;
extern fldSpecialGameFlagsView lbl_80310B3C;
extern s32 lbl_80347444, lbl_803473A8;
extern u32 lbl_80346CE4;
extern u16 lbl_8034740C, lbl_80346CE8;
extern f32 lbl_80346788, lbl_8034678C;
extern f32 lbl_80347560;
extern void fldGridCellToWorldCenter(fldSpecialIntVector *grid, fldSpecialVector *point);
extern void fldMakeCellRelativeAndClassify(fldSpecialVector *point, fldSpecialIntVector *grid);
extern void fldGetWorldCellCenter(fldSpecialVector *point, fldSpecialVector *out);
extern s32 fldNameUpdateInteraction(fldSpecialActorWork *work);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern void gfxPushClipZ(void);
extern void gfxPopClipZ(void);
extern void njClipZ(f32 a, f32 b);
extern void mapSilverShild(UnkTask *task);
extern void effShieldSetBlendColor(fldSpecialActorWork *work, s32 value);
extern void effShieldSetNodeBlend(fldSpecialActorWork *work, s32 index, s32 a, s32 b, f32 value);
extern void sndPlaySequence(s32 a, s32 b, s32 c);
extern f64 atan2(f64 a, f64 b);
extern f32 fn_80291A5C(f32 value);
extern f32 njCos(s32 angle);
extern void pchangemot(UnkTask *task);
extern void texLoadTexList(void *handle);
extern void texListRelease(void *handle, s32 value);
extern fldSpecialModelNode *mldGetChunkPayload(void *model);
extern void *memAllocField(u32 size);
extern void *memcpy(void *dst, void *src, u32 size);
extern s32 rand(void);
extern void actorDrawMotion(fldSpecialActorWork *work);
extern void actorDrawStaticModel(fldSpecialActorWork *work);
extern void lightStackPush(void);
extern void lightSetRenderer1AmbientColor(f32 x, f32 y, f32 z);
extern void lightStackPop(void);
extern void fn_8029CE6C(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f);
extern void modelOffsetUv(void *model, s16 a, s32 b, s32 c);
extern u32 drawGetOverrideFlags(void);
extern void drawSetOverrideFlags(u32 value);
extern fldSpecialCollider *colliderCreateBox(fldSpecialBox *box);
extern void colliderUpdateWorldShapes(fldSpecialCollider *collision);
extern void colliderDestroy(fldSpecialCollider *collision);
extern void colliderListInsert(fldSpecialCollider *collision);
extern s32 scptTskInit(UnkTask *task);
extern void scptTskSetActorCallback(fldSpecialActorWork *work, s32 type, UnkTaskCallback callback);
extern void fldRestoreDiscoveryBasePosition(UnkTask *task);
extern s32 scptTskUpdateActor(fldSpecialActorWork *work);
extern s32 scptTskConsumeActorTaskRequest(fldSpecialActorWork *work);
extern void scptTskReleaseActor(fldSpecialActorWork *work);
extern void mldScrollObjectUV(void *model, s32 a, s32 b);
extern void drawSetAlphaReference(s32 value);
extern void drawResetAlphaReference(void);

const fldSpecialBox fldDiscoveryUnitBox = {{
    {-1, 1, -1}, {-1, 1, 1}, {1, 1, 1}, {1, 1, -1},
    {-1, -1, -1}, {-1, -1, 1}, {1, -1, 1}, {1, -1, -1}
}};
const fldSpecialBox fldDiscovery2UnitBox = {{
    {-1, 1, -1}, {-1, 1, 1}, {1, 1, 1}, {1, 1, -1},
    {-1, -1, -1}, {-1, -1, 1}, {1, -1, 1}, {1, -1, -1}
}};
s32 fldShieldImpactCooldownState[2];

static inline void follow_position(fldSpecialActorWork *work, fldSpecialIntVector *grid,
                                   fldSpecialVector *point)
{
    fldGetWorldCellCenter(&lbl_80347450->position, point);
    work->position.x = work->cellLocalPosition.x + point->x - 2400.0f * grid->x;
    work->position.y = work->cellLocalPosition.y;
    work->position.z = work->cellLocalPosition.z + point->z - 2400.0f * grid->z;
}

void fldName(UnkTask *task)
{
    fldSpecialIntVector grid;
    fldSpecialVector point;
    fldSpecialActorWork *work = task->unk24;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    fldGridCellToWorldCenter(&grid, &point);
    if (lbl_80347450 != 0) {
        fldMakeCellRelativeAndClassify(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    if (work->cellUnloadState->unloadRequested != 0) {
        task->unk19[0] = 255;
    } else if (lbl_80347450 == 0) {
        return;
    }
    switch (task->unk19[0]) {
    case 0:
        work->cellLocalPosition.x = work->position.x - point.x;
        work->cellLocalPosition.y = work->position.y;
        work->cellLocalPosition.z = work->position.z - point.z;
        task->unk20 = -1.3f;
        task->unk19[0]++;
        break;
    case 1:
        follow_position(work, &grid, &point);
        if (fldNameUpdateInteraction(work) != 0) {
            task->unk19[0]++;
        }
        break;
    case 2:
        follow_position(work, &grid, &point);
        fldNameUpdateInteraction(work);
        if (lbl_8030CEA0.unk1874 != 1) {
            lbl_80347444 = 0;
            task->unk19[0]--;
        }
        break;
    case 255:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void fldSilverShild(UnkTask *task)
{
    fldSpecialIntVector grid;
    fldSpecialVector point;
    fldSpecialActorWork *work = task->unk24;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    fldGridCellToWorldCenter(&grid, &point);
    if (lbl_80347450 != 0) {
        fldMakeCellRelativeAndClassify(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    if (work->cellUnloadState->unloadRequested != 0) {
        task->unk19[0] = 255;
    } else if (lbl_80347450 == 0) {
        return;
    }
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80346788, lbl_8034678C);
    if (fldShieldImpactCooldownState[0] != 0) {
        fldShieldImpactCooldownState[0]--;
    } else if ((lbl_8034740C & 0x7F00) == 0xD00 && task->unk19[0] != 255) {
        fldShieldStartImpactSpread(task);
        fldShieldImpactCooldownState[0] = 15;
    }
    switch (task->unk19[0]) {
    case 0:
        work->position.x -= point.x;
        work->position.z -= point.z;
        work->cellLocalPosition.x = work->position.x;
        work->cellLocalPosition.y = work->position.y;
        work->cellLocalPosition.z = work->position.z;
        work->depthFadeStart = -800.0f;
        work->depthFadeEnd = -1200.0f;
        mapSilverShild(task);
        effShieldSetBlendColor(work, -12529568);
        break;
    default:
        follow_position(work, &grid, &point);
        mapSilverShild(task);
        break;
    case 255:
        mapSilverShild(task);
        break;
    }
    gfxPopClipZ();
}

static inline s32 ring_first(s32 ring)
{
    s32 i, result;
    if (ring == 0) {
        return 0;
    }
    result = 1;
    for (i = 1; i < ring; i++) {
        result += i * 6;
    }
    return result;
}

static inline s32 ring_last(s32 ring)
{
    s32 i, result;
    if (ring == 0) {
        return 0;
    }
    result = 0;
    for (i = 1; i <= ring; i++) {
        result += i * 6;
    }
    return result;
}

static inline s32 ring_next(s32 index, s32 ring)
{
    return index == ring_last(ring) ? ring_first(ring) : index + 1;
}

static inline s32 ring_previous(s32 index, s32 ring)
{
    return index == ring_first(ring) ? ring_last(ring) : index - 1;
}

static inline s32 zero_pair(f32 a, f32 b)
{
    s32 result = 0;
    if (a == 0.0f && b == 0.0f) result = 1;
    return result;
}

/* NON_MATCHING: fldShieldStartImpactSpread - ring-sum temporaries, FP scheduling and zero/angle constant order differ after loop, local and expression probes. */
void fldShieldStartImpactSpread(UnkTask *task)
{
    s32 angle, ring, i, step, count, zero;
    f32 x, y, z, distance, value, factor;
    UnkTask *child;
    if (lbl_80346C30 != 0) {
        lbl_80310B3C.fields.unkC8 |= 8;
        if (!(lbl_80310B3C.fields.unk13C & 0x200)) {
            sndPlaySequence(8, 5, 11);
            x = lbl_80347450->position.x - 1800.0f;
            y = 40.0f + lbl_80347450->position.y;
            z = lbl_80347450->position.z - 600.0f;
            zero = zero_pair(z, x);
            factor = 10430.378f;
            if (zero) {
                angle = 0;
            } else {
                angle = (s32)(factor * (f32)atan2(x, z));
            }
            distance = fn_80291A5C(x * x + z * z);
            if (distance < 430.0f) {
                for (ring = 0, i = 0; ring < 12; ring++, i += 0x555) {
                    if (distance < 37.5f) {
                        break;
                    }
                    distance -= 70.0f * njCos(i);
                }
            } else if (y < 270.0f) {
                for (ring = 12; ring > 0; ring--) {
                    if (y < 37.5f) {
                        break;
                    }
                    value = 54.0f * njCos((11 - ring) * 0x555);
                    y -= value;
                }
            } else {
                ring = 7;
            }
            count = ring * 6 < 1 ? 1 : ring * 6;
            if (angle > 0) {
                step = (s32)((angle / 65536.0f) * count);
            } else {
                step = (s32)(((angle + 65536) / 65536.0f) * count);
            }
            angle = ring_first(ring);
            while (step > 0) {
                angle = ring_next(angle, ring);
                step--;
            }
            child = taskCreateAfterParentWithWork(lbl_80346C30, fldShieldImpactSpreadTaskUpdate, 0xA8);
            if (child != 0) {
                child->unk24 = &((fldShieldImpactSpreadTask *)child)->work;
                ((fldShieldImpactSpreadWork *)child->unk24)->targetTask = task;
                ((fldShieldImpactSpreadWork *)child->unk24)->startNodeIndex = angle;
                ((fldShieldImpactSpreadWork *)child->unk24)->remainingRings = 3;
            }
        }
    }
}

static inline s32 has_index(fldShieldImpactSpreadWork *work, s32 index)
{
    s32 count = work->visitedCount;
    s32 *cursor = work->visitedNodes + count;
    do {
        count--;
        cursor--;
        if (count < 0) return 0;
        if (index == *cursor) return 1;
    } while (1);
}

/* NON_MATCHING: fldShieldImpactSpreadTaskUpdate - indexed reverse membership scan retains swapped counter/cursor scratch registers after bounded permuter and manual probes. */
void fldShieldImpactSpreadTaskUpdate(UnkTask *task)
{
    s32 neighbors[6];
    fldShieldImpactSpreadWork *work = task->unk24;
    s32 i, j, count;
    if ((task->unk8->unk18 & 0x40) || (work->targetTask->unk18 & 0x40)) {
        task->unk18 |= 0x40;
        return;
    }
    switch (task->unk19[0]) {
    case 0:
        effShieldSetNodeBlend(work->targetTask->unk24, work->startNodeIndex, 2, 13, 1.0f);
        work->visitedNodes[work->visitedCount++] = work->startNodeIndex;
        task->unk19[0]++;
        break;
    case 1:
        count = work->visitedCount;
        for (i = 0; i < count; i++) {
            fldShieldGetRingNodeNeighbors(work->visitedNodes[i], neighbors);
            for (j = 0; j < 6; j++) {
                s32 remaining = work->visitedCount;
                s32 index = neighbors[j];
                s32 found;
                do {
                    remaining--;
                    if (remaining < 0) {
                        found = 0;
                        break;
                    }
                    if (index == work->visitedNodes[remaining]) {
                        found = 1;
                        break;
                    }
                } while (1);
                if (!found) {
                    effShieldSetNodeBlend(work->targetTask->unk24, neighbors[j], 2, 13, 0.25f * work->remainingRings);
                    work->visitedNodes[work->visitedCount++] = neighbors[j];
                }
            }
        }
        task->unk19[0]++;
        break;
    case 2:
        work->remainingRings--;
        if (work->remainingRings != 0) {
            task->unk19[0] = 1;
        } else {
            task->unk18 |= 0x40;
        }
        break;
    }
}

void fldShieldGetRingNodeNeighbors(s32 index, s32 *neighbors)
{
    s32 ring, remainder, size, offset, ringSize;
    if (index == 0) {
        neighbors[0] = 1;
        neighbors[1] = 2;
        neighbors[2] = 3;
        neighbors[3] = 4;
        neighbors[4] = 5;
        neighbors[5] = 6;
        return;
    }
    remainder = index;
    ring = 0;
    size = 6;
    while (remainder > 0) {
        remainder -= size;
        ring++;
        size += 6;
    }
    offset = index - ring_first(ring);
    ringSize = ring * 6;
    if ((offset * 6) % ringSize != 0) {
        neighbors[0] = ring_first(ring - 1) + offset * ((ring - 1) * 6) / ringSize;
        neighbors[1] = ring_next(neighbors[0], ring - 1);
        neighbors[2] = ring_next(index, ring);
        neighbors[3] = ring_previous(index, ring);
        neighbors[4] = ring_first(ring + 1) + offset * ((ring + 1) * 6) / ringSize;
        neighbors[5] = ring_next(neighbors[4], ring + 1);
    } else {
        neighbors[0] = ring_first(ring - 1) + offset * ((ring - 1) * 6) / ringSize;
        neighbors[1] = ring_next(index, ring);
        neighbors[2] = ring_previous(index, ring);
        neighbors[3] = ring_first(ring + 1) + offset * ((ring + 1) * 6) / ringSize;
        neighbors[4] = ring_next(neighbors[3], ring + 1);
        neighbors[5] = ring_previous(neighbors[3], ring + 1);
    }
}

static inline f32 absolute_value(f32 value)
{
    return value < 0.0f ? -value : value;
}

/* NON_MATCHING: kyoriB - wrapped-Z register allocation, branch layout and FP multiply operand order remain after a permuter parser failure and three manual probes. */
void kyoriB(UnkTask *task)
{
    fldSpecialActorWork *work = task->unk24;
    fldSpecialParameters *parameter = work->resource->parameters;
    f32 z, y, x, distance, alpha;
    if (lbl_80347450 == 0) {
        return;
    }
    if (task->unk19[0] != 255 && lbl_803473A8 == 0) {
        return;
    }
    /* Keep the original zero-pool loads separate for the three comparisons. */
    x = lbl_80347450->position.x - work->position.x;
    if (x < *(volatile const f32 *)&lbl_803495E4) x = -x;
    z = lbl_80347450->position.z - work->position.z;
    if (z < *(volatile const f32 *)&lbl_803495E4) z = -z;
    distance = 16800.0f - x;
    x = x < distance ? x : distance;
    distance = 14400.0f - z;
    z = z < distance ? z : distance;
    y = lbl_80347450->position.y - work->position.y;
    if (y < *(volatile const f32 *)&lbl_803495E4) y = -y;
    distance = x > (y > z ? y : z) ? x : (y > z ? y : z);
    if (distance < parameter->nearDistance) {
        alpha = -1.0f;
    } else if (distance >= parameter->farDistance) {
        alpha = 0.001f;
    } else {
        alpha = (distance - parameter->farDistance) / (parameter->farDistance - parameter->nearDistance);
    }
    work->alphaOffset = alpha;
    work->resource->parameters->sortKeyOffset = (s32)(distance * 0.00390625f) + 0x100;
    pchangemot(task);
}

/* NON_MATCHING: fldGansyo - component-loop pointer allocation and float scheduling differ after indexed/pointer walks, cached temporaries and branch-form probes. */
void fldGansyo(UnkTask *task)
{
    fldSpecialIntVector grid;
    fldSpecialVector point;
    fldSpecialVector *basePositionCursor, *displacedPositionCursor;
    fldSpecialActorWork *work = task->unk24;
    fldSpecialParameters *parameter;
    f32 *baseComponents, *velocityComponents;
    f32 *baseComponentCursor, *velocityCursor;
    s32 i;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    fldGridCellToWorldCenter(&grid, &point);
    if (lbl_80347450 != 0) {
        fldMakeCellRelativeAndClassify(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    if (work->cellUnloadState->unloadRequested != 0) {
        task->unk19[0] = 255;
    } else if (lbl_80347450 == 0) {
        return;
    }
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80346788, lbl_8034678C);
    switch (task->unk19[0]) {
    case 0:
        work->resourcesInitialized = 1;
        if (work->textureList != 0) texLoadTexList(work->textureList);
        work->depthFadeStart = -1100.0f;
        work->depthFadeEnd = -1200.0f;
        work->depthFadeMode = 1;
        work->visible = 1;
        work->position.x -= point.x;
        work->position.z -= point.z;
        work->cellLocalPosition.x = work->position.x;
        work->cellLocalPosition.y = work->position.y;
        work->cellLocalPosition.z = work->position.z;
        fldCountModelObjectNodes(mldGetChunkPayload(work->model), &work->modelNodeCount);
        work->baseNodePositions = memAllocField(work->modelNodeCount * 12);
        work->nodeVelocities = memAllocField(work->modelNodeCount * 12);
        work->displacedNodePositions = memAllocField(work->modelNodeCount * 12);
        basePositionCursor = work->baseNodePositions;
        fldReadModelObjectPositions(mldGetChunkPayload(work->model), &basePositionCursor);
        for (i = 0; i < work->modelNodeCount * 3; i++) {
            ((f32 *)work->nodeVelocities)[i] = (f32)(0.000030517578125f * rand() - 0.5);
        }
        memcpy(work->displacedNodePositions, work->baseNodePositions, work->modelNodeCount * 12);
        task->unk19[0] = 1;
        break;
    case 1:
        baseComponents = (f32 *)work->baseNodePositions;
        velocityComponents = (f32 *)work->nodeVelocities;
        displacedPositionCursor = work->displacedNodePositions;
        parameter = work->resource->parameters;
        follow_position(work, &grid, &point);
        baseComponentCursor = baseComponents;
        velocityCursor = velocityComponents;
        for (i = 0; i < work->modelNodeCount * 3; i++) {
            f32 componentVelocity = *velocityCursor;
            if (absolute_value(componentVelocity) < 0.1 ||
                absolute_value(((f32 *)displacedPositionCursor)[i] + componentVelocity - *baseComponentCursor) > parameter->unk24) {
                *velocityCursor = parameter->unk28 * (0.000030517578125f * rand() - 0.5f);
            } else {
                ((f32 *)displacedPositionCursor)[i] += componentVelocity;
            }
            velocityCursor++;
            baseComponentCursor++;
        }
        fldWriteModelObjectPositions(mldGetChunkPayload(work->model), &displacedPositionCursor);
        actorDrawMotion(work);
        break;
    case 255:
        if (work->resourcesInitialized) {
            memFreeField(work->baseNodePositions);
            memFreeField(work->nodeVelocities);
            memFreeField(work->displacedNodePositions);
            if (work->textureList != 0) texListRelease(work->textureList, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

void fldCountModelObjectNodes(fldSpecialModelNode *node, s32 *count)
{
    (*count)++;
    if (node->child != 0) fldCountModelObjectNodes(node->child, count);
    if (node->sibling != 0) fldCountModelObjectNodes(node->sibling, count);
}

void fldReadModelObjectPositions(fldSpecialModelNode *node, fldSpecialVector **point)
{
    (*point)->x = node->position.x;
    (*point)->y = node->position.y;
    (*point)->z = node->position.z;
    if (node->child != 0) {
        (*point)++;
        fldReadModelObjectPositions(node->child, point);
    }
    if (node->sibling != 0) {
        (*point)++;
        fldReadModelObjectPositions(node->sibling, point);
    }
}

void fldWriteModelObjectPositions(fldSpecialModelNode *node, fldSpecialVector **point)
{
    node->position.x = (*point)->x;
    node->position.y = (*point)->y;
    node->position.z = (*point)->z;
    if (node->child != 0) {
        (*point)++;
        fldWriteModelObjectPositions(node->child, point);
    }
    if (node->sibling != 0) {
        (*point)++;
        fldWriteModelObjectPositions(node->sibling, point);
    }
}

void fldAsterWall(UnkTask *task)
{
    fldSpecialIntVector grid;
    fldSpecialVector point;
    fldSpecialActorWork *work = task->unk24;
    fldSpecialMotionTable *table;
    u16 flags;
    u32 surface;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    fldGridCellToWorldCenter(&grid, &point);
    if (lbl_80347450 != 0) {
        fldMakeCellRelativeAndClassify(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    if (work->cellUnloadState->unloadRequested != 0) {
        task->unk19[0] = 255;
    } else {
        flags = lbl_80347450->groundContact->surfaceFlags;
        surface = (flags >> 8) & 0x7F;
        if (lbl_80347450 == 0) return;
        if ((((u32)flags >> 8) & 0xFF) != 0 && (surface == 5 || surface == 7) &&
            lbl_80347450->position.y > -180.0f && lbl_80347450->position.y < 180.0f) {
            if (work->alphaOffset > -1.0f) work->alphaOffset -= 0.1f;
        } else {
            if (work->alphaOffset < lbl_803495E4) work->alphaOffset += 0.1f;
        }
    }
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80346788, lbl_8034678C);
    switch (task->unk19[0]) {
    case 0:
        work->resourcesInitialized = 1;
        if (work->textureList != 0) texLoadTexList(work->textureList);
        work->depthFadeStart = -1100.0f;
        work->depthFadeEnd = -1200.0f;
        work->depthFadeMode = 1;
        work->visible = 1;
        work->flags = 0;
        work->position.x -= point.x;
        work->position.z -= point.z;
        work->cellLocalPosition.x = work->position.x;
        work->cellLocalPosition.y = work->position.y;
        work->cellLocalPosition.z = work->position.z;
        task->unk20 = -20000.0f;
        work->flags |= 0x2000;
        task->unk19[0] = 1;
        break;
    case 1:
        follow_position(work, &grid, &point);
        lightStackPush();
        lightSetRenderer1AmbientColor(1.0f, 1.0f, 1.0f);
        fn_8029CE6C(6, 128, 0, 6, 128, 1);
        table = work->resource->motionTable;
        work->secondaryMotion = table->count > 0 ? table->motions[0] : 0;
        if (work->modelMotion == 0) {
            actorDrawStaticModel(work);
        } else {
            table = work->resource->motionTable;
            work->secondaryMotion = table->count > 1 ? table->motions[1] : 0;
            actorDrawMotion(work);
        }
        fn_8029CE6C(4, 0, 0, 7, 0, 1);
        lightStackPop();
        break;
    case 255:
        if (work->resourcesInitialized && work->textureList != 0) texListRelease(work->textureList, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

void fldStorm1(UnkTask *task)
{
    fldSpecialIntVector grid;
    fldSpecialVector point;
    fldSpecialActorWork *work = task->unk24;
    fldSpecialMotionTable *table;
    u32 flags;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    fldGridCellToWorldCenter(&grid, &point);
    if (lbl_80347450 != 0) {
        fldMakeCellRelativeAndClassify(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    if (work->cellUnloadState->unloadRequested != 0) {
        task->unk19[0] = 255;
    } else if (lbl_80347450 == 0) {
        return;
    }
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80346788, lbl_8034678C);
    switch (task->unk19[0]) {
    case 0:
        work->resourcesInitialized = 1;
        if (work->textureList != 0) {
            work->resourcesInitialized = 1;
            texLoadTexList(work->textureList);
        }
        work->depthFadeStart = -1100.0f;
        work->depthFadeEnd = -1200.0f;
        work->depthFadeMode = 1;
        work->visible = 1;
        work->flags = 0;
        work->position.x -= point.x;
        work->position.z -= point.z;
        work->cellLocalPosition.x = work->position.x;
        work->cellLocalPosition.y = work->position.y;
        work->cellLocalPosition.z = work->position.z;
        modelOffsetUv(work->model, (s16)(lbl_80346CE8 * 3), 0, 0);
        work->flags = 0x2001;
        work->resource->parameters->flags |= 1;
        work->visible = 0;
        task->unk20 = -300.0f;
        task->unk19[0] = 1;
        break;
    case 1:
        if (task->unk20 == -300.0f) {
            follow_position(work, &grid, &point);
            task->unk20 = -255.0f;
        }
        lightStackPush();
        lightSetRenderer1AmbientColor(1.0f, 1.0f, 1.0f);
        modelOffsetUv(work->model, 3, 0, 0);
        table = work->resource->motionTable;
        work->secondaryMotion = table->count > 0 ? table->motions[0] : 0;
        if (work->modelMotion == 0) {
            flags = drawGetOverrideFlags();
            drawSetOverrideFlags(flags | 0x405000);
            actorDrawStaticModel(work);
            drawSetOverrideFlags(flags);
        } else {
            table = work->resource->motionTable;
            work->secondaryMotion = table->count > 1 ? table->motions[1] : 0;
            actorDrawMotion(work);
        }
        follow_position(work, &grid, &point);
        lightStackPop();
        break;
    case 255:
        if (work->resourcesInitialized && work->textureList != 0) texListRelease(work->textureList, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}

static inline void scale_box(fldSpecialBox *box, fldSpecialParameters *parameter)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        box->points[i].x *= parameter->unk30;
        box->points[i].y *= parameter->unk34;
        box->points[i].z *= parameter->unk30;
    }
}

static inline void create_collision(fldSpecialActorWork *work, fldSpecialBox *box)
{
    work->discoveryCollider = colliderCreateBox(box);
    work->discoveryCollider->unk10 = 0xC0;
    work->discoveryCollider->unk12 = 0x2E;
    work->discoveryCollider->ownerId = work->resource->objectId;
    work->discoveryCollider->position->x = work->position.x;
    work->discoveryCollider->position->y = work->position.y;
    work->discoveryCollider->position->z = work->position.z;
    work->discoveryCollider->rotation->x = work->rotation.x;
    work->discoveryCollider->rotation->y = work->rotation.y;
    work->discoveryCollider->rotation->z = work->rotation.z;
    colliderUpdateWorldShapes(work->discoveryCollider);
}

static inline u8 discovery_flag(u32 index)
{
    u8 result;
    index += 0xB54;
    if (lbl_80310B3C.bits[index >> 5] & (1U << (index & 31))) {
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

static inline void check_proximity(fldSpecialActorWork *work, fldSpecialParameters *parameter)
{
    if (work->position.x + parameter->unk30 > lbl_80347450->position.x &&
        work->position.x - parameter->unk30 < lbl_80347450->position.x &&
        work->position.z + parameter->unk30 > lbl_80347450->position.z &&
        work->position.z - parameter->unk30 < lbl_80347450->position.z &&
        work->position.y + parameter->unk34 > lbl_80347450->position.y &&
        work->position.y - parameter->unk34 < lbl_80347450->position.y) {
        lbl_80346CE4 |= 1;
    }
}

static inline void activate_collision(fldSpecialActorWork *work)
{
    work->discoveryCollider->flags |= 0x8000;
    if (work->collider != 0) work->collider->flags &= ~0x8000;
}

void fldHakken2(UnkTask *task)
{
    fldSpecialParameters *parameter;
    u32 discovery;
    fldSpecialActorWork *work = task->unk24;
    parameter = work->resource->parameters;
    if (lbl_80347450 == 0) return;
    if (task->unk19[0] != 255 && lbl_803473A8 == 0) return;
    switch (task->unk19[0]) {
    case 0:
        {
            fldSpecialBox box = fldDiscovery2UnitBox;
            scale_box(&box, parameter);
            if (work->textureList != 0) texLoadTexList(work->textureList);
            work->depthFadeStart = -1100.0f;
            work->depthFadeEnd = -1200.0f;
            work->depthFadeMode = 1;
            work->visible = 1;
            create_collision(work, &box);
        }
        scptTskInit(task);
        scptTskSetActorCallback(work, 13, fldRestoreDiscoveryBasePosition);
        work->flags |= 0x1000;
        discovery = parameter->discoveryId;
        discovery += 0xB54;
        discovery = (lbl_80310B3C.bits[discovery >> 5] & (1U << (discovery & 31))) != 0;
        if (!discovery) {
            colliderListInsert(work->discoveryCollider);
            if (work->collider != 0) work->collider->flags |= 0x8000;
            work->modelMotionSpeed = lbl_803495E4;
            task->unk19[0] = 1;
        } else {
            task->unk19[0] = 2;
        }
        break;
    case 1:
        check_proximity(work, parameter);
        scptTskUpdateActor(work);
        if (scptTskConsumeActorTaskRequest(work) == 1) {
            activate_collision(work);
            work->modelMotionSpeed = parameter->unk24;
            task->unk19[0] = 2;
        }
        break;
    case 2:
        scptTskConsumeActorTaskRequest(work);
        mldScrollObjectUV(work->model, (s32)parameter->unk28, (s32)parameter->unk2C);
        if (scptTskUpdateActor(work) == 0) actorDrawMotion(work);
        break;
    case 255:
        colliderDestroy(work->discoveryCollider);
        if (work->textureList != 0) texListRelease(work->textureList, 0);
        scptTskReleaseActor(work);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void fldHakken(UnkTask *task)
{
    fldSpecialIntVector grid;
    fldSpecialVector point;
    fldSpecialParameters *parameter;
    u32 discovery;
    fldSpecialActorWork *work = task->unk24;
    parameter = work->resource->parameters;
    grid.x = work->cellX;
    grid.y = 0;
    grid.z = work->cellZ;
    fldGridCellToWorldCenter(&grid, &point);
    if (lbl_80347450 != 0) {
        fldMakeCellRelativeAndClassify(&lbl_80347450->position, &grid);
    } else {
        return;
    }
    if (work->cellUnloadState->unloadRequested != 0) {
        task->unk19[0] = 255;
    } else {
        if (lbl_80347450 == 0) return;
        if (task->unk19[0] != 255 && lbl_803473A8 == 0) return;
    }
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560;
    lbl_8034678C = -1200.0f;
    njClipZ(lbl_80346788, lbl_8034678C);
    switch (task->unk19[0]) {
    case 0:
        work->resourcesInitialized = 1;
        {
            fldSpecialBox box = fldDiscoveryUnitBox;
            scale_box(&box, parameter);
            create_collision(work, &box);
        }
        if (work->textureList != 0) texLoadTexList(work->textureList);
        work->depthFadeStart = -1100.0f;
        work->depthFadeEnd = -1200.0f;
        work->depthFadeMode = 1;
        work->visible = 1;
        work->position.x -= point.x;
        work->position.z -= point.z;
        work->cellLocalPosition.x = work->position.x;
        work->cellLocalPosition.y = work->position.y;
        work->cellLocalPosition.z = work->position.z;
        scptTskInit(task);
        scptTskSetActorCallback(work, 13, fldRestoreDiscoveryBasePosition);
        work->flags |= 0x1000;
        if ((work->resource->parameters->count > 3 ? work->resource->parameters->sortKeyOffset : 0) >= 0) {
            task->unk20 = -60000.0f;
        }
        discovery = parameter->discoveryId;
        discovery += 0xB54;
        discovery = (lbl_80310B3C.bits[discovery >> 5] & (1U << (discovery & 31))) != 0;
        if (!discovery) {
            colliderListInsert(work->discoveryCollider);
            if (work->collider != 0) work->collider->flags |= 0x8000;
            work->modelMotionSpeed = lbl_803495E4;
            task->unk19[0] = 1;
        } else {
            task->unk19[0] = 2;
        }
        break;
    case 1:
        follow_position(work, &grid, &point);
        check_proximity(work, parameter);
        work->alphaOffset = -1.0f;
        scptTskUpdateActor(work);
        work->alphaOffset = lbl_803495E4;
        if (scptTskConsumeActorTaskRequest(work) == 1) {
            activate_collision(work);
            work->modelMotionSpeed = parameter->unk24;
            task->unk19[0] = 2;
        }
        break;
    case 2:
        follow_position(work, &grid, &point);
        scptTskConsumeActorTaskRequest(work);
        mldScrollObjectUV(work->model, (s32)parameter->unk28, (s32)parameter->unk2C);
        drawSetAlphaReference(0xC0);
        if (scptTskUpdateActor(work) == 0) actorDrawMotion(work);
        drawResetAlphaReference();
        break;
    case 255:
        if (work->resourcesInitialized) {
            colliderDestroy(work->discoveryCollider);
            if (work->textureList != 0) texListRelease(work->textureList, 0);
            scptTskReleaseActor(work);
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
    gfxPopClipZ();
}
