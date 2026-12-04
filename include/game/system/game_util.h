#ifndef GAME_SYSTEM_GAME_UTIL_H
#define GAME_SYSTEM_GAME_UTIL_H

#include "types.h"
#include "game/task.h"

/* [V] Partial layouts from the accesses in 800608C8-80061FCC.
 * [I] Offset names and types do not recover historical declarations. */
typedef struct gameVec3 { f32 x, y, z; } gameVec3;
/* [V] Three 16-bit angle words held in s32 slots (degrees * 65536 / 360). */
typedef struct gameAngles3 { s32 x, y, z; } gameAngles3;
/* [V] Planar point (x, z) and one triangle edge with slope/intercept in triangleContainsPointXZ. */
typedef struct gamePointXZ { f32 x, z; } gamePointXZ;
typedef struct gameTriangleEdgeXZ {
    gamePointXZ minXPoint, maxXPoint;
    f32 zSlope, zIntercept;
} gameTriangleEdgeXZ;
typedef struct effectFogSettings {
    u8 unk0[0x34];
    void *fogColor;
    f32 fogDistanceScale;
} effectFogSettings;
/* [V] Five bytes copied from a request and clamped by padQueueRumbleRequest. */
typedef struct padRumbleRequest {
    u8 active, modeFlags;
    s8 strength;
    u8 unk3, unk4;
} padRumbleRequest;

void angleChooseRandomOrbitDegrees(f32 *out);
void renderApplyFog(effectFogSettings *render);
void padQueueRumbleRequest(padRumbleRequest *request);
void padRefreshEffectRumbleAvailability(void);
s32 padFlushRumbleRequest(void);
void vecCalcWedgeEdgeXZ(gameVec3 *out, f32 openingDegrees);
s32 triangleContainsPointXZ(gameVec3 *a, gameVec3 *b, gameVec3 *c,
                gameVec3 *point);
void calcEllipsePointBetweenPoints(gameVec3 *out, gameVec3 *a, gameVec3 *b,
                 f32 unused, f32 orbitDegrees, f32 widthScale);
s16 bitArrayOperate(s16 bit, u32 *flags, s16 operation);
void vecBetweenPoints(gameVec3 *start, gameVec3 *end, gameVec3 *out);
void stripFileExtension(char *name);
s32 angleUnwrapPairForShortestPath(f32 *startDegrees, f32 *endDegrees);
s32 stepFloatToLimit(f32 *value, f32 limit, f32 step);
f32 angleToDegrees(s32 angle);
s32 vec3StepTowardTarget(gameVec3 *current, gameVec3 *target, gameVec3 *step);
u8 stepVecTowardGoalXZ(gameVec3 *current, gameVec3 *step, f32 x, f32 z);
void vecMidpoint(gameVec3 *a, gameVec3 *b, gameVec3 *out);
void copyAngles(gameAngles3 *src, gameAngles3 *dst);
void transformPointByMatrix(gameVec3 *src, gameVec3 *dst, gameAngles3 *matrix);
void rotatePointByEulerXYZ(gameVec3 *src, gameVec3 *dst, gameAngles3 *rotation);
void rotatePointAroundPivot(gameVec3 *point, gameVec3 *pivot, gameVec3 *degrees,
                 gameVec3 *out, UnkTask *task);
void vecCalcRibbonBendOffset(gameVec3 *out, gameVec3 *a, gameVec3 *b,
                 f32 heightScale, f32 bendDegrees);
void calcPointAroundSegmentMidpoint(gameVec3 *out, gameVec3 *a, gameVec3 *b,
                 f32 angleZ, f32 angleY, f32 extraRadius);
void calcArcPointBetweenPoints(gameVec3 *out, gameVec3 *a, gameVec3 *b,
                 f32 angleZ, f32 angleY);
void vecCalcRotatedOffset(gameVec3 *out, s8 mode, f32 angleA, f32 angleY, f32 distance);
void calcRotatedRingPoint(gameVec3 *out, gameAngles3 *rotation, f32 orbitDegrees, f32 radius, f32 height);
void vec3Copy(gameVec3 *src, gameVec3 *dst);
s32 memAllocFilled(void **out, u32 size, u8 value);

#endif
