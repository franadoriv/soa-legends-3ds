#include "game/effect/eff_rope.h"
#include "game/memory.h"

/* [V] The numeric initializers and compiler-generated constants reproduce the
 * assigned .data (0x10) and .sdata2 (0x58) contributions. Code differences keep
 * this unit on the assembly fallback. */
extern void effGetNodeTransformWithOffset(void *, s32, effRopeVector *, s32, effRopeVector *, s32, s32);
extern UnkTask *mldFindTaskById(s32);
extern void *scptTskGetControlledActor(void *);
extern s32 scptTskConsumeActorTaskRequest(effRopeWork *);
extern void scptTskInit(UnkTask *);
extern void scptTskReleaseActor(effRopeWork *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern void njCalcVector(f32 (*)[4], f32 *, effRopeVector *);
extern f32 njOuterProduct(effRopeVector *, effRopeVector *, effRopeVector *);
extern f32 njUnitVector(effRopeVector *);
extern void fn_8028A8C0(void *, s32, s32);
extern void fn_80299040(u32);
extern void fn_80298FE4(s32);
extern f64 cos(f64);
extern f64 sin(f64);
extern f64 __fabs(f64);
extern f64 __frsqrte(f64);
extern f64 __fnmsub(f64, f64, f64);
extern s32 lbl_803473AC;

f32 eff_ropeRibbonAxis[4] = { 0.0f, 0.0f, 1.0f, 0.0f };

#define COPY_VEC(out, in) do { \
    f32 vx = (in)->x, vy = (in)->y, vz = (in)->z; \
    (out)->z = vz; (out)->y = vy; (out)->x = vx; \
} while (0)
#define ADD_VEC(out, in) do { \
    f32 az = (out)->z, bz = (in)->z; \
    f32 ax = (out)->x, ay = (out)->y; \
    f32 bx = (in)->x, by = (in)->y; \
    (out)->z = az + bz; (out)->y = ay + by; (out)->x = ax + bx; \
} while (0)
#define SUB_VEC(out, a, b) do { \
    f32 dx = (a)->x - (b)->x, dy = (a)->y - (b)->y, dz = (a)->z - (b)->z; \
    (out)->x = dx; (out)->y = dy; (out)->z = dz; \
} while (0)

/* [V] Three double-precision refinement steps, followed by a volatile float
 * round-trip. The squared components are separately rounded single products. */
#define LENGTH(out, v) do { \
    f32 xx = (v)->x * (v)->x; \
    f32 yy = (v)->y * (v)->y; \
    f32 zz = (v)->z * (v)->z; \
    f32 magnitude = __fabs(zz + (xx + yy)); \
    if (magnitude > 0.0f) { \
        f64 estimate = __frsqrte(magnitude); \
        volatile f32 rounded; \
        estimate = 0.5 * estimate * __fnmsub(magnitude, estimate * estimate, 3.0); \
        estimate = 0.5 * estimate * __fnmsub(magnitude, estimate * estimate, 3.0); \
        estimate = 0.5 * estimate * __fnmsub(magnitude, estimate * estimate, 3.0); \
        rounded = (f32)(magnitude * estimate); \
        magnitude = rounded; \
    } \
    (out) = magnitude; \
} while (0)

#pragma dont_inline on
void eff_ropeResetPoints(effRopeWork *work)
{
    effRopeParameters *parameters = work->resource->parameters;
    effRopeState *state = work->rope;
    effRopeVector *start = &state->startPosition;
    effRopeVector *end = &state->endPosition;
    effRopeVector delta;
    effRopeVector *velocity, *previousPoint, *point;
    s32 pointIndex;
    effGetNodeTransformWithOffset(state->startActor, parameters->startNodeSelector, start, 0, &parameters->startOffset, 0, 1);
    effGetNodeTransformWithOffset(state->endActor, parameters->endNodeSelector, end, 0, &parameters->endOffset, 0, 1);
    delta.x = end->x - start->x;
    delta.y = end->y - start->y;
    delta.z = end->z - start->z;
    velocity = state->velocities;
    previousPoint = state->previousPoints;
    point = state->points;
    for (pointIndex = 0; pointIndex < 50; pointIndex++, point++, previousPoint++, velocity++) {
        f32 t = (f32)pointIndex / 50.0f;
        velocity->x = velocity->y = velocity->z = 0.0f;
        point->x = previousPoint->x = delta.x * t + start->x;
        point->y = previousPoint->y = delta.y * t + start->y;
        point->z = previousPoint->z = delta.z * t + start->z;
    }
}
#pragma dont_inline off

/* NON_MATCHING: drawTexturedRibbonFromPoints - Scalar endpoint caching improves the schedule; volatile/nonvolatile vectors and inline-copy/subtract probes still differ in stack temporaries and floating-point allocation. All corner signs and the unconditional first segment were reviewed. */
void drawTexturedRibbonFromPoints(effRopeVector *points, s32 count, f32 u0, f32 v0, f32 u1, f32 v1)
{
    effRopeVector basis;
    struct { effRopeVector position; f32 u, v; u32 color; } vertices[4];
    volatile effRopeVector first, second;
    effRopeVector delta, normal;
    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = -1;
    vertices[0].u = u0; vertices[0].v = v0;
    vertices[1].u = u0; vertices[1].v = v1;
    vertices[2].u = u1; vertices[2].v = v0;
    vertices[3].u = u1; vertices[3].v = v1;
    njCalcVector(0, eff_ropeRibbonAxis, &basis);
    count = (s32)((u32)count - 1);
    /* [V] The reference processes one segment even when count starts below 2. */
    do {
        f32 x0 = points[0].x, x1 = points[1].x;
        f32 y0 = points[0].y, y1 = points[1].y;
        f32 z0 = points[0].z, z1 = points[1].z;
        f32 dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
        first.z = z0; first.y = y0; first.x = x0;
        second.z = z1; second.y = y1; second.x = x1;
        delta.z = dz; delta.y = dy; delta.x = dx;
        points++;
        njOuterProduct(&basis, &delta, &normal);
        njUnitVector(&normal);
        x0 = first.x; x1 = second.x;
        y0 = first.y; y1 = second.y;
        z0 = first.z; z1 = second.z;
        vertices[0].position.x = x0 - normal.x;
        vertices[0].position.y = y0 + normal.y;
        vertices[0].position.z = z0 + normal.z;
        vertices[2].position.x = x0 + normal.x;
        vertices[2].position.y = y0 - normal.y;
        vertices[2].position.z = z0 - normal.z;
        vertices[1].position.x = x1 - normal.x;
        vertices[1].position.y = y1 + normal.y;
        vertices[1].position.z = z1 + normal.z;
        vertices[3].position.x = x1 + normal.x;
        vertices[3].position.y = y1 - normal.y;
        vertices[3].position.z = z1 - normal.z;
        fn_8028A8C0(vertices, 4, 1);
        count = (s32)((u32)count - 1);
    } while (count > 0);
}

#pragma dont_inline on
#pragma fp_contract off
/* NON_MATCHING: effRopeUpdateAndDraw - Pointer/index loops, vector macros/helpers, explicit square-root refinement and inline probes leave unrolling and scratch allocation different; all ten constraint passes and unguarded zero-length division were reviewed. */
void effRopeUpdateAndDraw(effRopeWork *work)
{
    effRopeState *state = work->rope;
    effRopeParameters *parameters = work->resource->parameters;
    f32 spacing = work->segmentLength;
    s32 pointIndex, constraintPass;
    effRopeVector *point, *previousPoint, *velocity;
    state->segmentLength = spacing;
    state->startActor = scptTskGetControlledActor(mldFindTaskById(parameters->startTaskId)->unk24);
    state->endActor = scptTskGetControlledActor(mldFindTaskById(parameters->endTaskId)->unk24);
    effGetNodeTransformWithOffset(state->startActor, parameters->startNodeSelector, &state->startPosition, 0, &parameters->startOffset, 0, 1);
    effGetNodeTransformWithOffset(state->endActor, parameters->endNodeSelector, &state->endPosition, 0, &parameters->endOffset, 0, 1);
    for (pointIndex = 0, point = state->points; pointIndex < 50; pointIndex++, point++) point->y += -0.0049f;
    for (pointIndex = 0, point = state->points, velocity = state->velocities; pointIndex < 50; pointIndex++, point++, velocity++) {
        ADD_VEC(point, velocity);
    }
    for (constraintPass = 0; constraintPass < 10; constraintPass++) {
        COPY_VEC(&state->previousPoints[0], &state->startPosition);
        COPY_VEC(&state->points[0], &state->startPosition);
        COPY_VEC(&state->previousPoints[49], &state->endPosition);
        COPY_VEC(&state->points[49], &state->endPosition);
        for (pointIndex = 0, point = state->points; pointIndex < 49; pointIndex++, point++) {
            effRopeVector delta;
            f32 length, scale;
            SUB_VEC(&delta, &state->points[pointIndex + 1], point);
            LENGTH(length, &delta);
            /* [V] Coincident points are not guarded before this division. */
            scale = (0.2f * (spacing - length)) / length;
            delta.x *= scale; delta.y *= scale; delta.z *= scale;
            point->x -= delta.x; point->y -= delta.y; point->z -= delta.z;
            point[1].x += delta.x; point[1].y += delta.y; point[1].z += delta.z;
        }
    }
    for (pointIndex = 0, point = state->points, previousPoint = state->previousPoints, velocity = state->velocities; pointIndex < 50; pointIndex++, point++, previousPoint++, velocity++) {
        velocity->x = 0.96f * (point->x - previousPoint->x);
        velocity->y = 0.96f * (point->y - previousPoint->y);
        velocity->z = 0.96f * (point->z - previousPoint->z);
    }
    for (pointIndex = 0, point = state->points, previousPoint = state->previousPoints; pointIndex < 50; pointIndex++, point++, previousPoint++) COPY_VEC(previousPoint, point);
    if (work->textureList != 0) {
        fn_80299040(work->textureList);
        fn_80298FE4(0);
    }
    drawTexturedRibbonFromPoints(state->points, 50, parameters->u0, parameters->v0, parameters->u1, parameters->v1);
}
#pragma dont_inline off

/* NON_MATCHING: eff_ropeInitState - Declaration/store order, vector copies and macro/inline distance probes leave different distance temporaries; the accumulated float angle, double trigonometry and three refinement steps were reviewed. */
void eff_ropeInitState(effRopeWork *work)
{
    effRopeVector *point, *previousPoint, *velocity;
    effRopeState *state = work->rope;
    effRopeVector delta;
    f32 angle = 0.0f;
    s32 pointIndex;
    point = state->points; previousPoint = state->previousPoints; velocity = state->velocities;
    state->startActor = state->endActor = 0;
    work->endTaskId = work->startTaskId = -1;
    state->initialOrigin.x = 5.0f; state->initialOrigin.y = 15.0f; state->initialOrigin.z = 10.0f;
    COPY_VEC(&state->startPosition, &state->initialOrigin);
    for (pointIndex = 0; pointIndex < 50; pointIndex++, point++, previousPoint++, velocity++) {
        angle += 0.3926875f;
        point->x = 5.0 * cos(angle);
        point->y = -10.0f;
        point->z = 5.0 * sin(angle);
        ADD_VEC(point, &state->startPosition);
        COPY_VEC(previousPoint, point);
        velocity->z = velocity->y = velocity->x = 0.0f;
    }
    COPY_VEC(&state->endPosition, &state->points[49]);
    SUB_VEC(&delta, &state->points[1], &state->points[0]);
    LENGTH(state->segmentLength, &delta);
    work->segmentLength = state->segmentLength;
    work->textureList = work->resource->textureList;
}
#pragma fp_contract on

void eff_ropeact(UnkTask *task)
{
    effRopeWork *work = task->unk24;
    effRopeParameters *parameters;
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        work->rope = memCallocField(1, 0x744);
        eff_ropeInitState(work);
        lbl_803473AC = 0;
        work->unk26C = 1;
        scptTskInit(task);
        if (work->resource->parameters->count < 0x16) {
            task->unk19[0] = 4;
            break;
        }
        work->startTaskId = work->resource->parameters->startTaskId;
        work->endTaskId = work->resource->parameters->endTaskId;
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        task->unk19[0] = 2;
        break;
    case 2:
        if (lbl_803473AC == 1) {
            task->unk19[0] = 150;
            eff_ropeResetPoints(work);
            lbl_803473AC = 0;
        }
        switch (scptTskConsumeActorTaskRequest(work)) {
        case 1: eff_ropeResetPoints(work); break;
        case 2: task->unk19[0] = 1; break;
        }
        effRopeUpdateAndDraw(work);
        break;
    case 3:
    case 0xFF:
        scptTskReleaseActor(work);
        if (work->rope != 0) {
            memFreeField(work->rope);
            work->rope = 0;
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 4:
        parameters = work->resource->parameters;
        if (parameters->count >= 0x16) {
            task->unk19[0] = 1;
            work->startTaskId = work->resource->parameters->startTaskId;
            work->endTaskId = work->resource->parameters->endTaskId;
            parameters->u0 = 0.06f; parameters->v0 = 0.0f;
            parameters->u1 = 0.75f; parameters->v1 = 1.0f;
        }
        break;
    case 150:
        lbl_803473AC = 0;
        eff_ropeResetPoints(work);
        effRopeUpdateAndDraw(work);
        if (scptTskConsumeActorTaskRequest(work) == 2) task->unk19[0] = 1;
        break;
    case 151:
        if (lbl_803473AC == 0) task->unk19[0] = 2;
        lbl_803473AC = 0;
        eff_ropeResetPoints(work);
        effRopeUpdateAndDraw(work);
        if (scptTskConsumeActorTaskRequest(work) == 2) task->unk19[0] = 1;
        break;
    }
}
