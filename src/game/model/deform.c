#include "game/model/deform.h"
#include "game/memory.h"

extern s32 mldGetVertexChunkStride(s32);
extern u16 *mldSkipNullVertexChunks(void *);
extern s32 mldCountChunkVertices(void *);
extern f32 njSin(s32);
extern f32 fn_80291A5C(f32);
extern f32 fn_8028FD98(deformReference *, deformReference *, f32 *);
extern f32 fn_8028FEA4(f32 *, deformReference *, f32 *);
extern f32 fn_802900C0(f32 *, deformReference *, f32 *);
extern void njCalcPoint(f32 *, f32 *, f32 *);
extern void njCalcVector(f32 *, f32 *, f32 *);
extern void fn_80291C44(f32 *);
extern void njInvertMatrix(f32 *);
extern void njRotateXYZ(f32 *, s32, s32, s32);
extern void njScale(f32 *, f32, f32, f32);
extern void njTranslate(f32 *, f32, f32, f32);
extern void njUnitMatrix(f32 *);
extern f32 njUnitVector(f32 *);
extern void njPopMatrixEx(void);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
__declspec(section ".sdata2") extern const f32 deformNegativePhaseScale[2];
#ifdef PORT_GUEST
/* The port draws models from meshes made once: positions written here are told, as the game's other writers do. */
extern void DCStoreRange(void *, u32);
#define DEFORM_WRITTEN(from, records, stride) DCStoreRange((from), (u32)(records) * (u32)(stride) * 4)
#else
#define DEFORM_WRITTEN(from, records, stride) ((void)0)
#endif

/* [V] Mutable plane origins and axis directions, checked in the reference
 * .data and all writes in deformCalcBoundsFalloff. These are numeric parameters. */
deformReference deformBoundsFacePlanes[6] = {
    {{0.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}},
    {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}},
    {{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},
    {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
    {{0.0f, 0.0f, 0.0f}, {0.0f, -1.0f, 0.0f}},
    {{0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}}
};

#pragma dont_inline on
deformVertex *deformCollectTreeVertices(deformNode *node, deformEntry **entry,
                              deformVertex *vertex)
{
    s32 count;
    if (!(node->evalFlags & 8) && node->model != 0) {
        count = mldCountChunkVertices(*node->model);
        if (count != 0) {
            (*entry)->vertexChunks = mldSkipNullVertexChunks(*node->model);
            (*entry)->vertices = vertex;
            deformSaveVertices(*entry, 1);
            (*entry)->preparedVertexCount = 0;
            (*entry)++;
            vertex += count;
        }
    }
    if (node->child != 0 && !(node->evalFlags & 0x10)) {
        vertex = deformCollectTreeVertices(node->child, entry, vertex);
    }
    if (node->sibling != 0) {
        vertex = deformCollectTreeVertices(node->sibling, entry, vertex);
    }
    return vertex;
}

#pragma dont_inline reset
void deformCountTreeVerticesAndEntries(deformNode *node, s32 *entries, s32 *vertices)
{
    s32 count;
    if (!(node->evalFlags & 8) && node->model != 0) {
        count = mldCountChunkVertices(*node->model);
        if (count != 0) {
            *vertices += count;
            (*entries)++;
        }
    }
    if (node->child != 0 && !(node->evalFlags & 0x10)) {
        deformCountTreeVerticesAndEntries(node->child, entries, vertices);
    }
    if (node->sibling != 0) {
        deformCountTreeVerticesAndEntries(node->sibling, entries, vertices);
    }
}

void deformRelease(deformWork *work)
{
    deformRestoreVertices(work->entries, work->entryCount);
    memFree(work);
}

deformWork *deformCreate(deformNode *node)
{
    s32 entries;
    s32 vertices;
    deformEntry *entry;
    deformWork *work;
    entries = vertices = 0;
    deformCountTreeVerticesAndEntries(node, &entries, &vertices);
    if (vertices == 0) {
        return 0;
    }
    work = fn_801E1C7C(sizeof(deformWork) + entries * sizeof(deformEntry) +
                     vertices * sizeof(deformVertex));
    if (work != 0) {
        entry = (deformEntry *)(work + 1);
        {
            deformVertex *vertex = (deformVertex *)(entry + entries);
            work->entryCount = entries;
            work->root = node;
            work->entries = entry;
            deformCollectTreeVertices(node, &entry, vertex);
        }
        work->waveMode = 0;
        work->reference.origin[0] = work->reference.origin[2] = 0.0f;
        work->reference.origin[1] = -32768.0f;
        work->reference.directionOrNormal[0] = work->reference.directionOrNormal[2] = 0.0f;
        work->reference.directionOrNormal[1] = 1.0f;
        work->phase = 0.0f;
        work->phaseStep = 0.25f;
        work->frequency = 45.0f;
        work->amplitude = 1.0f;
        work->bounds.min[0] = work->bounds.min[1] = work->bounds.min[2] = -32768.0f;
        work->bounds.max[0] = work->bounds.max[1] = work->bounds.max[2] = 32768.0f;
        work->bounds.falloffDistance = 0.0f;
    }
    return work;
}

#pragma opt_lifetimes off
s32 deformRestoreVertices(deformEntry *entry, s32 count)
{
    s32 opcode;
    s32 words;
    s32 remaining;
    s32 total;
    deformVertex *vertex;
    u16 *record;
    u16 *data;
    s32 stride;
    f32 *dest;
    if (count == 0) {
        return 0;
    }
    total = 0;
    do {
        if (entry->vertexChunks != 0) {
            record = entry->vertexChunks;
            vertex = entry->vertices;
            do {
                opcode = record[1] & 0xFF;
                words = record[0];
                data = record + 2;
                record = data;
                stride = mldGetVertexChunkStride(opcode);
                if (stride >= 0) {
                    remaining = data[0];
                    data += 2;
                } else {
                    words = stride & 0xFFFF;
                }
                if (stride > 0) {
                    dest = (f32 *)data;
                    total += remaining;
                    DEFORM_WRITTEN(dest, remaining, stride);
                    do {
                        dest[0] = vertex->basePosition[0];
                        dest[1] = vertex->basePosition[1];
                        dest[2] = vertex->basePosition[2];
                        vertex++;
                        dest += stride;
                    } while (--remaining > 0);
                }
                record = (u16 *)((f32 *)record + words);
            } while (opcode != 0xFF);
        }
        entry++;
    } while (--count > 0);
    return total;
}

#pragma dont_inline on
s32 deformSaveVertices(deformEntry *entry, s32 count)
{
    s32 opcode;
    s32 words;
    s32 remaining;
    s32 total;
    deformVertex *vertex;
    u16 *record;
    u16 *data;
    s32 stride;
    f32 *src;
    if (count == 0) {
        return 0;
    }
    total = 0;
    do {
        if (entry->vertexChunks != 0) {
            record = entry->vertexChunks;
            vertex = entry->vertices;
            do {
                opcode = record[1] & 0xFF;
                words = record[0];
                data = record + 2;
                record = data;
                stride = mldGetVertexChunkStride(opcode);
                if (stride >= 0) {
                    remaining = data[0];
                    data += 2;
                } else {
                    words = stride & 0xFFFF;
                }
                if (stride > 0) {
                    src = (f32 *)data;
                    total += remaining;
                    do {
                        vertex->basePosition[0] = src[0];
                        vertex->basePosition[1] = src[1];
                        vertex->basePosition[2] = src[2];
                        src += stride;
                        vertex++;
                    } while (--remaining > 0);
                }
                record = (u16 *)((f32 *)record + words);
            } while (opcode != 0xFF);
        }
        entry++;
    } while (--count > 0);
    return total;
}

/* NON_MATCHING: deformApplySineWave - FP register allocation and invariant-load scheduling differ after pointer-shape, local-order, lifetimes and inline probes; packed counts and deformation paths reviewed and host-tested. */
void deformApplySineWave(f32 *parameters, deformEntry *entry, s32 count, f32 phase)
{
    register f32 frequency;
    register f32 amplitude;
    s32 opcode;
    s32 words;
    s32 remaining;
    deformVertex *vertex;
    u16 *record;
    u16 *data;
    f32 amount;
    s32 stride;
    if (count == 0) {
        return;
    }
    frequency = parameters[0];
    amplitude = parameters[1];
    do {
        if (entry->preparedVertexCount != 0) {
            record = entry->vertexChunks;
            vertex = entry->vertices;
            do {
                opcode = record[1] & 0xFF;
                words = record[0];
                data = record + 2;
                record = data;
                stride = mldGetVertexChunkStride(opcode);
                if (stride >= 0) {
                    remaining = data[0];
                    data += 2;
                } else {
                    words = stride & 0xFFFF;
                }
                if (stride > 0) {
                    DEFORM_WRITTEN(data, remaining, stride);
                    do {
                        amount = amplitude * njSin((s32)(182.04445f * (frequency * (vertex->phaseDistance + phase))));
                        ((f32 *)data)[0] = vertex->displacementVector[0] * amount + vertex->basePosition[0];
                        ((f32 *)data)[1] = vertex->displacementVector[1] * amount + vertex->basePosition[1];
                        ((f32 *)data)[2] = vertex->displacementVector[2] * amount + vertex->basePosition[2];
                        vertex++;
                        data = (u16 *)((f32 *)data + stride);
                    } while (--remaining > 0);
                }
                record = (u16 *)((f32 *)record + words);
            } while (opcode != 0xFF);
        }
        entry++;
    } while (--count > 0);
}

#pragma opt_lifetimes reset
#pragma dont_inline reset
void deformWaveUpdate(deformWork *work)
{
    s32 turns;
    work->phase += work->phaseStep;
    turns = (s32)((work->phase * work->frequency) / 360.0f);
    if (turns != 0) {
        work->phase -= (360.0f * turns) / work->frequency;
    }
    deformApplySineWave(&work->frequency, work->entries, work->entryCount, work->phase);
}

f32 deformCalcBoundsFalloff(f32 *point, deformBounds *bounds)
{
    f32 hit[3];
    deformReference line;
    deformReference *plane = deformBoundsFacePlanes;
    f32 *corner = bounds->min;
    s32 count = 2;
    f32 dx, dy, dz, distance;

    line.origin[0] = point[0];
    line.origin[1] = point[1];
    line.origin[2] = point[2];
    line.directionOrNormal[0] = point[0] - (bounds->min[0] + bounds->max[0]) / 2.0f;
    line.directionOrNormal[1] = point[1] - (bounds->min[1] + bounds->max[1]) / 2.0f;
    line.directionOrNormal[2] = point[2] - (bounds->min[2] + bounds->max[2]) / 2.0f;
    do {
        plane[0].origin[0] = corner[0];
        plane[0].origin[1] = corner[1];
        plane[0].origin[2] = corner[2];
        if (-0.001f <= plane[0].directionOrNormal[0] * (point[0] - corner[0]) +
                       plane[0].directionOrNormal[2] * (point[2] - corner[2])) {
            if (fn_8028FD98(&line, plane, hit) == 0.0f &&
                bounds->min[1] <= hit[1] && bounds->max[1] >= hit[1] &&
                bounds->min[2] <= hit[2] && bounds->max[2] >= hit[2]) {
                dx = point[0] - hit[0];
                dy = point[1] - hit[1];
                dz = point[2] - hit[2];
                distance = fn_80291A5C(dz * dz + (dx * dx + dy * dy));
                if (bounds->falloffDistance > distance) {
                    return (bounds->falloffDistance - distance) / bounds->falloffDistance;
                }
                return 0.0f;
            }
        }
        plane[1].origin[0] = corner[0];
        plane[1].origin[1] = corner[1];
        plane[1].origin[2] = corner[2];
        if (-0.001f <= plane[1].directionOrNormal[0] * (point[0] - corner[0]) +
                       plane[1].directionOrNormal[2] * (point[2] - corner[2])) {
            if (fn_8028FD98(&line, plane + 1, hit) == 0.0f &&
                bounds->min[1] <= hit[1] && bounds->max[1] >= hit[1] &&
                bounds->min[0] <= hit[0] && bounds->max[0] >= hit[0]) {
                dx = point[0] - hit[0];
                dy = point[1] - hit[1];
                dz = point[2] - hit[2];
                distance = fn_80291A5C(dz * dz + (dx * dx + dy * dy));
                if (bounds->falloffDistance > distance) {
                    return (bounds->falloffDistance - distance) / bounds->falloffDistance;
                }
                return 0.0f;
            }
        }
        plane += 2;
        corner += 3;
    } while (--count > 0);
    corner = bounds->min;
    count = 2;
    do {
        plane->origin[0] = corner[0];
        plane->origin[1] = corner[1];
        plane->origin[2] = corner[2];
        if (-0.001f <= plane->directionOrNormal[1] * (point[1] - corner[1])) {
            if (fn_8028FD98(&line, plane, hit) == 0.0f &&
                bounds->min[0] <= hit[0] && bounds->max[0] >= hit[0] &&
                bounds->min[2] <= hit[2] && bounds->max[2] >= hit[2]) {
                dx = point[0] - hit[0];
                dy = point[1] - hit[1];
                dz = point[2] - hit[2];
                distance = fn_80291A5C(dz * dz + (dx * dx + dy * dy));
                if (bounds->falloffDistance > distance) {
                    return (bounds->falloffDistance - distance) / bounds->falloffDistance;
                }
                return 0.0f;
            }
        }
        plane++;
        corner += 3;
    } while (--count > 0);
    return 0.0f;
}

#pragma fp_contract off
void deformPreparePlaneVertex(deformVertex *vertex, deformReference *line,
                  f32 *matrix, deformBounds *bounds)
{
    f32 point[3];
    f32 hit[3];
    f32 delta[3];
    f32 factor;

    njCalcPoint(0, vertex->basePosition, point);
    if (point[0] > bounds->min[0] &&
        point[1] > bounds->min[1] &&
        point[2] > bounds->min[2] &&
        point[0] < bounds->max[0] &&
        point[1] < bounds->max[1] &&
        point[2] < bounds->max[2]) {
        fn_802900C0(point, line, hit);
        delta[0] = hit[0] - line->origin[0];
        delta[1] = hit[1] - line->origin[1];
        delta[2] = hit[2] - line->origin[2];
        vertex->phaseDistance = fn_80291A5C(delta[2] * delta[2] +
                                  (delta[0] * delta[0] + delta[1] * delta[1]));
        delta[0] = point[0] - hit[0];
        delta[1] = point[1] - hit[1];
        delta[2] = point[2] - hit[2];
        if (delta[0] == 0.0f && delta[1] == 0.0f && delta[2] == 0.0f) {
            delta[0] = line->directionOrNormal[0];
            delta[1] = line->directionOrNormal[1];
            delta[2] = line->directionOrNormal[2];
        }
        njUnitVector(delta);
        njCalcVector(matrix, delta, vertex->displacementVector);
    } else {
        if (bounds->falloffDistance == 0.0f) {
            vertex->displacementVector[0] = vertex->displacementVector[1] = vertex->displacementVector[2] = 0.0f;
            return;
        }
        factor = deformCalcBoundsFalloff(point, bounds);
        if (factor == 0.0f) {
            vertex->displacementVector[0] = vertex->displacementVector[1] = vertex->displacementVector[2] = 0.0f;
            return;
        }
        fn_802900C0(point, line, hit);
        delta[0] = hit[0] - line->origin[0];
        delta[1] = hit[1] - line->origin[1];
        delta[2] = hit[2] - line->origin[2];
        vertex->phaseDistance = fn_80291A5C(delta[2] * delta[2] +
                                  (delta[0] * delta[0] + delta[1] * delta[1]));
        delta[0] = point[0] - hit[0];
        delta[1] = point[1] - hit[1];
        delta[2] = point[2] - hit[2];
        if (delta[0] == 0.0f && delta[1] == 0.0f && delta[2] == 0.0f) {
            delta[0] = line->directionOrNormal[0];
            delta[1] = line->directionOrNormal[1];
            delta[2] = line->directionOrNormal[2];
        }
        njUnitVector(delta);
        delta[0] *= factor;
        delta[1] *= factor;
        delta[2] *= factor;
        njCalcVector(matrix, delta, vertex->displacementVector);
    }
}
#pragma fp_contract reset

/* NON_MATCHING: deformPreparePlaneTree - Register allocation and negative-stride predicate differ after local-order, pointer-type, signed-cast and inline probes; traversal, flags and packed-record paths reviewed and host-tested. */
deformEntry *deformPreparePlaneTree(deformReference *line, deformNode *node,
                                   deformEntry *entry, deformBounds *bounds)
{
    f32 matrix[16];
    deformReference referenceCopy;
    u16 *record;
    register u16 *data;
    register deformVertex *vertex;
    u32 words;
    s32 opcode;
    register s32 remaining;
    s32 stride;

    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    if (!(node->evalFlags & 1)) {
        njTranslate(0, node->position[0], node->position[1], node->position[2]);
    }
    if (!(node->evalFlags & 2)) {
        njRotateXYZ(0, node->rotation[0], node->rotation[1], node->rotation[2]);
    }
    if (!(node->evalFlags & 4)) {
        njScale(0, node->scale[0], node->scale[1], node->scale[2]);
    }
    if (!(node->evalFlags & 8) && node->model != 0) {
        record = mldSkipNullVertexChunks(*node->model);
        if (entry->vertexChunks == record) {
            fn_80291C44(matrix);
            njInvertMatrix(matrix);
            referenceCopy.origin[0] = line->origin[0];
            referenceCopy.origin[1] = line->origin[1];
            referenceCopy.origin[2] = line->origin[2];
            referenceCopy.directionOrNormal[0] = line->directionOrNormal[0];
            referenceCopy.directionOrNormal[1] = line->directionOrNormal[1];
            referenceCopy.directionOrNormal[2] = line->directionOrNormal[2];
            vertex = entry->vertices;
            entry->preparedVertexCount = 0;
            do {
                opcode = record[1] & 0xFF;
                words = record[0];
                data = record + 2;
                stride = mldGetVertexChunkStride(opcode);
                if (stride >= 0) {
                    remaining = data[0];
                }
                if (stride < 0LL) {
                    words = stride & 0xFFFF;
                }
                if (stride > 0) {
                    entry->preparedVertexCount += remaining;
                    do {
                        deformPreparePlaneVertex(vertex, &referenceCopy, matrix, bounds);
                        vertex++;
                    } while (--remaining > 0);
                }
                record = (u16 *)((f32 *)data + words);
            } while (opcode != 0xFF);
            entry++;
        }
    }
    if (node->child != 0 && !(node->evalFlags & 0x10)) {
        entry = deformPreparePlaneTree(line, node->child, entry, bounds);
    }
    njPopMatrixEx();
    if (node->sibling != 0) {
        entry = deformPreparePlaneTree(line, node->sibling, entry, bounds);
    }
    return entry;
}

void deformPreparePlaneWave(deformWork *work)
{
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    deformPreparePlaneTree(&work->reference, work->root, work->entries, &work->bounds);
    njPopMatrixEx();
}

#pragma fp_contract off
void deformPrepareLineVertex(deformVertex *vertex, deformReference *line,
                  f32 *matrix, deformBounds *bounds)
{
    f32 point[3];
    f32 hit[3];
    f32 delta[3];
    f32 factor;

    njCalcPoint(0, vertex->basePosition, point);
    if (point[0] > bounds->min[0] &&
        point[1] > bounds->min[1] &&
        point[2] > bounds->min[2] &&
        point[0] < bounds->max[0] &&
        point[1] < bounds->max[1] &&
        point[2] < bounds->max[2]) {
        fn_8028FEA4(point, line, hit);
        delta[0] = hit[0] - line->origin[0];
        delta[1] = hit[1] - line->origin[1];
        delta[2] = hit[2] - line->origin[2];
        vertex->phaseDistance = fn_80291A5C(delta[2] * delta[2] +
                                  (delta[0] * delta[0] + delta[1] * delta[1]));
        if (0.0f >= delta[0] * line->directionOrNormal[0] &&
            0.0f >= delta[1] * line->directionOrNormal[1] &&
            0.0f >= delta[2] * line->directionOrNormal[2]) {
            vertex->phaseDistance *= deformNegativePhaseScale[0];
        }
        delta[0] = point[0] - hit[0];
        delta[1] = point[1] - hit[1];
        delta[2] = point[2] - hit[2];
        if (delta[0] == 0.0f && delta[1] == 0.0f && delta[2] == 0.0f) {
            vertex->displacementVector[0] = vertex->displacementVector[1] = vertex->displacementVector[2] = 0.0f;
            return;
        }
        njUnitVector(delta);
        njCalcVector(matrix, delta, vertex->displacementVector);
    } else {
        if (bounds->falloffDistance == 0.0f) {
            vertex->displacementVector[0] = vertex->displacementVector[1] = vertex->displacementVector[2] = 0.0f;
            return;
        }
        factor = deformCalcBoundsFalloff(point, bounds);
        if (factor == 0.0f) {
            vertex->displacementVector[0] = vertex->displacementVector[1] = vertex->displacementVector[2] = 0.0f;
            return;
        }
        fn_8028FEA4(point, line, hit);
        delta[0] = hit[0] - line->origin[0];
        delta[1] = hit[1] - line->origin[1];
        delta[2] = hit[2] - line->origin[2];
        vertex->phaseDistance = fn_80291A5C(delta[2] * delta[2] +
                                  (delta[0] * delta[0] + delta[1] * delta[1]));
        if (0.0f >= delta[0] * line->directionOrNormal[0] &&
            0.0f >= delta[1] * line->directionOrNormal[1] &&
            0.0f >= delta[2] * line->directionOrNormal[2]) {
            vertex->phaseDistance *= deformNegativePhaseScale[0];
        }
        delta[0] = point[0] - hit[0];
        delta[1] = point[1] - hit[1];
        delta[2] = point[2] - hit[2];
        if (delta[0] == 0.0f && delta[1] == 0.0f && delta[2] == 0.0f) {
            vertex->displacementVector[0] = vertex->displacementVector[1] = vertex->displacementVector[2] = 0.0f;
            return;
        }
        njUnitVector(delta);
        delta[0] *= factor;
        delta[1] *= factor;
        delta[2] *= factor;
        njCalcVector(matrix, delta, vertex->displacementVector);
    }
}
#pragma fp_contract reset

/* NON_MATCHING: deformPrepareLineTree - Register allocation and negative-stride predicate differ after local-order, pointer-type, signed-cast and inline probes; traversal, flags and packed-record paths reviewed and host-tested. */
deformEntry *deformPrepareLineTree(deformReference *line, deformNode *node,
                                   deformEntry *entry, deformBounds *bounds)
{
    f32 matrix[16];
    deformReference referenceCopy;
    u16 *record;
    register u16 *data;
    register deformVertex *vertex;
    u32 words;
    s32 opcode;
    register s32 remaining;
    s32 stride;

    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    if (!(node->evalFlags & 1)) {
        njTranslate(0, node->position[0], node->position[1], node->position[2]);
    }
    if (!(node->evalFlags & 2)) {
        njRotateXYZ(0, node->rotation[0], node->rotation[1], node->rotation[2]);
    }
    if (!(node->evalFlags & 4)) {
        njScale(0, node->scale[0], node->scale[1], node->scale[2]);
    }
    if (!(node->evalFlags & 8) && node->model != 0) {
        record = mldSkipNullVertexChunks(*node->model);
        if (entry->vertexChunks == record) {
            fn_80291C44(matrix);
            njInvertMatrix(matrix);
            referenceCopy.origin[0] = line->origin[0];
            referenceCopy.origin[1] = line->origin[1];
            referenceCopy.origin[2] = line->origin[2];
            referenceCopy.directionOrNormal[0] = line->directionOrNormal[0];
            referenceCopy.directionOrNormal[1] = line->directionOrNormal[1];
            referenceCopy.directionOrNormal[2] = line->directionOrNormal[2];
            vertex = entry->vertices;
            entry->preparedVertexCount = 0;
            do {
                opcode = record[1] & 0xFF;
                words = record[0];
                data = record + 2;
                stride = mldGetVertexChunkStride(opcode);
                if (stride >= 0) {
                    remaining = data[0];
                }
                if (stride < 0LL) {
                    words = stride & 0xFFFF;
                }
                if (stride > 0) {
                    entry->preparedVertexCount += remaining;
                    do {
                        deformPrepareLineVertex(vertex, &referenceCopy, matrix, bounds);
                        vertex++;
                    } while (--remaining > 0);
                }
                record = (u16 *)((f32 *)data + words);
            } while (opcode != 0xFF);
            entry++;
        }
    }
    if (node->child != 0 && !(node->evalFlags & 0x10)) {
        entry = deformPrepareLineTree(line, node->child, entry, bounds);
    }
    njPopMatrixEx();
    if (node->sibling != 0) {
        entry = deformPrepareLineTree(line, node->sibling, entry, bounds);
    }
    return entry;
}

void deformPrepareLineWave(deformWork *work)
{
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    deformPrepareLineTree(&work->reference, work->root, work->entries, &work->bounds);
    njPopMatrixEx();
}

/* [V] The last scalar shares its eight-byte symbol with four zero padding
 * bytes. The earlier .sdata2 literals are emitted by the expressions above. */
__declspec(section ".sdata2") const f32 deformNegativePhaseScale[2] = {-1.0f, 0.0f};
