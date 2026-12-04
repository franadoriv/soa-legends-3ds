#include "game/field/fld_ship.h"
#include "game/memory.h"
#include "game/system/game_state.h"

typedef struct fldShipSelectionView { u8 unk0[6]; s8 shipIndex; u8 unk7[0x119]; } fldShipSelectionView;
typedef struct fldShipAreaView { u32 unk0; s32 mapNumber; u8 mapPart; } fldShipAreaView;
typedef struct fldShipSceneView {
    u8 unk0[0x1774];
    fldShipVector savedFlightPosition;
    f32 savedFlightHeadingDegrees;
} fldShipSceneView;
typedef struct fldShipInputView {
    u8 unk0[8];
    u32 pressedButtons;
    u8 unkC[4];
    u16 ascentTrigger, descentTrigger;
    u8 unk14[6];
    s16 verticalStick;
} fldShipInputView;
typedef struct fldShipFlagsView {
    u8 unk0[0x88];
    u32 interactionFlags;
    u8 unk8C[0x54];
    u32 unkE0;
} fldShipFlagsView;
typedef struct fldShipCameraView {
    u8 unk0[0x54];
    fldShipVector targetPosition;
    fldShipAngles targetAngles;
} fldShipCameraView;
typedef struct fldShipGroundIds { u32 aboveObjectId, belowObjectId; s32 wallObjectId; } fldShipGroundIds;
typedef union fldShipDriftNormalStorage {
    struct { fldShipVector vector; u32 unkC; } fields;
    f64 alignment;
} fldShipDriftNormalStorage;

extern fldShipSelectionView lbl_80310A1C;
extern fldShipAreaView lbl_80311AC0;
extern fldShipParameters lbl_802E1154[17];
extern fldShipMotionState lbl_802E1118;
extern fldShipWork *lbl_80347450;
extern UnkTask *lbl_80347454;
extern fldShipSceneView lbl_8030CEA0;
extern fldShipInputView *lbl_80311A60[];
extern fldShipFlagsView lbl_80310B3C;
extern fldShipCameraView lbl_8030A794;
extern fldShipGroundIds lbl_8030A3C8;
extern fldShipVector lbl_8030A2E8;
extern u8 lbl_8030A35C[0x24];
extern s32 lbl_80347408, lbl_803473EC, lbl_80347444, lbl_803473A8, lbl_803473B8;
extern s32 lbl_8034757C, lbl_8034753C, lbl_80347448, lbl_80346D94;
extern f32 lbl_80346D88, lbl_80347410;
extern u16 lbl_8034740C, lbl_8034740E;
extern u32 lbl_803474EC;
extern s32 rand(void);
extern s32 shipCrewBuildActiveRoster(void *state);
extern s32 shipCalcMaxHp(void *progress, void *state);
extern void mapPrepareWarpByName(s32 value);
extern void scptSetSystemVar15(s32 value);
extern void sonarSetUiMode(s32 value);
extern s32 fldShipFindBlockingSurfaceEdge(fldShipVector *out, fldShipVector *a, fldShipVector *b, fldShipCollisionView *collision);
extern s32 fldShipFindPassableSurfaceEdge(fldShipVector *out, fldShipVector *a, fldShipVector *b, fldShipCollisionView *collision);
extern f32 njSin(s32 angle);
extern f32 njCos(s32 angle);
extern f32 fn_8028FEA4(fldShipVector *point, fldShipLine *line, fldShipVector *nearest);
extern void njUnitVector(fldShipVector *vector);
extern void vecRotateY(fldShipVector *out, fldShipVector *vector, s32 angle);
extern s32 collisionSnapPointToSurface(fldShipVector *point, fldShipCollisionView *collision);
extern s32 fldShipIsBlockingSurfaceHit(s32 hit, fldShipVector *point, fldShipCollisionView *collision, f32 height);
extern f32 fn_80291A5C(f32 value);
extern s32 colliderTestOverlap(void *object, fldShipCollisionView *collision);
extern s32 angleEaseToward(s32 target, s32 angle, f32 speed);
extern void calcForwardOffsetFromAngles(fldShipVector *out, fldShipAngles *angles, f32 value);
extern s32 angleDiffWrapped16(s32 a, s32 b);
extern f32 controllerGetStickMagnitude(s32 axis, s32 player);
extern s32 controllerGetStickAngle(s32 axis, s32 player);
extern s32 collisionSnapPointToObjectSurface(fldShipVector *point, fldShipCollisionView *collision, u16 a, u16 b);
extern s32 vecGetYawAngle(f32 x, f32 z);
extern void *sndPlaySequence(s32 a, s8 b, s8 c);
extern s32 sndIsHandleActive(void *sound);
extern void sndStopHandle(void *sound);
extern void actorDrawMotion(fldShipWork *work);
extern void actorDrawStaticModel(fldShipWork *work);
extern void actorDrawSequenceFrame(fldShipWork *work);
extern void actorRecordModelWithCurrentState(fldShipWork *work);
extern void modelSetRotationYAtDepth(void *model, s32 a, s32 angle);
extern void modelSetRotationXAtDepth(void *model, s32 a, s32 angle);
extern void texAnimCacheReleaseBinding(void *context, fldShipTextureAnimation *animation);
extern void animFreeFrameSequence(fldShipFrameSequence *frame);
extern void texListRelease(void *resource, s32 value);
extern void *mldRecordGetModelByIndex(void **resource, fldShipResource *data, s32 index);
extern void texLoadTexList(void *resource);
extern void modelUpdateNodeFlagsAtDepth(void *model, s32 a, s32 b, s32 c);
extern fldShipTextureAnimation *texAnimCacheAcquireBinding(void *context, void *model, void *a, void *b, s16 *size);
extern fldShipFrameSequence *animAllocFrameSequence(void);
extern void debugPrintf(char *format, ...);
extern void fldFlightHudSetAltitudeTarget(f32 height);
extern void fldFlightHudSetCompassSteeringTarget(s32 angle);
extern void fldFlightHudSetCompassHeadingTarget(s32 angle);
extern s32 scptTskUpdateActor(fldShipWork *work);
extern void fldPlayerApplyPlacementRequest(fldShipWork *work);
extern void fldFlightHudSetCompassHeading(s32 a, s32 b);
extern s32 fldShipCanOpenYButtonMenu(void);
extern s32 fldPauseMenuTryOpen(s32 value);
extern void skyMapRevealPositionIfEnabled(fldShipVector *point);
extern void fldShipResolveAxisObstructions(fldShipVector *point, fldShipWork *work);
extern void fldShipResolveDestination(fldShipWork *work, fldShipVector *point, fldShipVector *old);
extern void fldActorResolveSolidCollisions(fldShipWork *work);
extern s32 fldShipIsPositionValid(fldShipWork *work);
extern void fldPlayerScanInteractions(fldShipWork *work);
extern void cameraCreateTask(void);
extern void fldFlightHudCreateForFieldMode(s8 value);
extern fldShipCollisionView *collisionContactCreate(u16 a, u16 b, s32 mode);
extern void memCopy(void *dst, void *src, u32 size);
extern fldShipCollisionView *colliderCreateBox(fldShipVector *box);
extern void colliderUpdateWorldShapes(fldShipCollisionView *collision);
extern void scptTskInit(UnkTask *task);
extern void scptTskSetActorCallback(fldShipWork *work, s32 index, void *callback);
extern void fldFlightHudSetAltitudeHidden(s32 value);
extern void fldFlightHudSetAltitudeMode(s32 value);
extern void fldFlightHudSetCompassHidden(s32 value);
extern void fldFlightHudSetCompassMode(s32 value);
extern void fldFlightHudSetAltitude(f32 a, f32 b);
extern void fldFlightHudSetCompassSteering(s32 a, s32 b);
extern void scptTskReleaseActor(fldShipWork *work);
extern void fldFlightHudRelease(void);
extern void cameraRequestTaskStop(void);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);

const fldShipVector fldShipZeroVector = {0.0f, 0.0f, 0.0f};
const char fldShipBadModelPartFormat[] = "Bad Ship Model Parts %d";
const char fldShipMissingShipFormat[] = "Not Found PlayerShip %d";
const char fldShipMissingModelMessage[] = "No Player Model";
fldShipDriftNormalStorage fldShipSurfaceDriftNormal;
s32 fldShipExternalVelocityUpdated;
f32 fldShipSurfaceEdgeDistance;

#define apply_turn(work, parts) do { \
    (work)->angles.y -= (s32)(parts)->turnRate; \
    (work)->angularVelocity.y = angleEaseToward((s32)(4.0f * -(parts)->turnRate), (work)->angularVelocity.y, 4.0f); \
} while (0)

#pragma dont_inline on

void fldShipEnterBridge(void)
{
    u32 crewRoster[6];
    fldShipParameters *stats = &lbl_802E1154[lbl_80310A1C.shipIndex];
    s32 bridgeVariant = 0;
    s32 crewCount, maxHp, currentHp;
    f32 hpRatio;
    if ((u32)stats->bridgeWarps[1] != 0) {
        if ((lbl_80311AC0.mapNumber == 0x7A && (s32)lbl_80311AC0.mapPart == 0x61) ||
            (lbl_80311AC0.mapNumber == 0x7D && ((s8)lbl_80311AC0.mapPart == 0x61 || (s8)lbl_80311AC0.mapPart == 0x62 || (s8)lbl_80311AC0.mapPart == 0x64)) ||
            (lbl_80311AC0.mapNumber == 0x7F && ((s8)lbl_80311AC0.mapPart == 0x61 || (s8)lbl_80311AC0.mapPart == 0x62))) {
            bridgeVariant = 3;
        } else {
            crewCount = shipCrewBuildActiveRoster(crewRoster);
            maxHp = shipCalcMaxHp(((u8 *)&gameState.ship), crewRoster);
            currentHp = gameState.ship.currentHp;
            hpRatio = maxHp > 0 ? (f32)currentHp / maxHp : 1.0f;
            if (0.3f >= hpRatio) bridgeVariant = 2;
            else if (crewCount >= 10) {
                if (rand() & 1) bridgeVariant = 0;
                else bridgeVariant = 1;
            }
            else bridgeVariant = 0;
        }
    }
    lbl_8030CEA0.savedFlightPosition.x = lbl_80347450->position.x;
    lbl_8030CEA0.savedFlightPosition.y = lbl_80347450->position.y;
    lbl_8030CEA0.savedFlightPosition.z = lbl_80347450->position.z;
    lbl_8030CEA0.savedFlightHeadingDegrees = 0.005493164f * (lbl_80347450->angles.y & 0xFFFF);
    mapPrepareWarpByName(stats->bridgeWarps[bridgeVariant]);
    scptSetSystemVar15(30000);
    sonarSetUiMode(3);
}

s32 fldShipHasBridge(void)
{
    s32 result;
    u32 bridgeWarp = lbl_802E1154[lbl_80310A1C.shipIndex].bridgeWarps[0];
    result = 0;
    if (result == bridgeWarp) return result;
    return 1;
}

f32 fldShipGetSurfaceDriftSpeedLimit(fldShipVector *point, fldShipCollisionView *collision)
{
    fldShipParameters *stats = &lbl_802E1154[lbl_80310A1C.shipIndex];
    f32 result = 0.0f;
    u16 flags = collision->surfaceFlags;
    if (flags & 0x8000) {
        switch ((flags >> 8) & 0x7F) {
        case 0: case 1: case 30:
            if (!(stats->traversalFlags & 1)) result = 2.0f * stats->maxSpeed;
            else if (150.0f >= point->y) result = 0.5f * stats->maxSpeed;
            break;
        case 2: case 3:
            if (!(stats->traversalFlags & 2)) result = 2.0f * stats->maxSpeed;
            else if (150.0f >= point->y) result = 2.0f * stats->maxSpeed;
            break;
        case 4: case 5:
            if (!(stats->traversalFlags & 4)) result = 2.0f * stats->maxSpeed;
            else if (150.0f >= point->y && -150.0f <= point->y) result = 0.5f * stats->maxSpeed;
            break;
        case 6: case 7:
            if (!(stats->traversalFlags & 8)) result = 2.0f * stats->maxSpeed;
            else if (150.0f >= point->y && -150.0f <= point->y) result = 0.5f * stats->maxSpeed;
            break;
        }
    }
    return result;
}

/* NON_MATCHING: fldShipApplyBlockingEdgeDrift - collision window copies, saved hit registers and FP scheduling differ after array and branch probes */
s32 fldShipApplyBlockingEdgeDrift(fldShipVector *point, fldShipWork *work, fldShipCollisionView *collision)
{
    fldShipCollisionView query;
    fldShipVector points[3];
    fldShipLine nextLine, currentLine;
    fldShipVector initialPoint[2];
    fldShipLine initialLine, candidate, bestLine;
    fldShipVector end, start, nearest, savedEnd;
    s32 initialHit[2];
    s32 currentHit, nextHit, previousHit;
    fldShipVector *next = &points[2];
    s32 found = 0;
    s32 angle, count, hit;
    f32 distance, bestDistance, normalX, normalZ, offsetX, offsetZ, limit, length;
    query.body.line = collision->body.line;
    query.objectKey = collision->objectKey;
    query.slotIndex = collision->slotIndex;
    query.objectIndex = collision->objectIndex;
    query.options = collision->options;
    start.x = end.x = point->x;
    start.y = end.y = point->y;
    start.z = point->z - 1.0f;
    end.z = 30.0f + point->z;
    initialHit[0] = fldShipFindBlockingSurfaceEdge(&initialPoint[0], &start, &end, &query);
    if (initialHit[0] != 0) {
        initialLine = query.body.line;
        points[1].x = initialPoint[0].x;
        points[1].z = initialPoint[0].z;
    }
    currentHit = initialHit[0];
    end.x = njSin(0x2000);
    start.x = point->x - end.x;
    end.x = 30.0f * end.x + point->x;
    end.z = njCos(0x2000);
    start.z = point->z - end.z;
    end.z = 30.0f * end.z + point->z;
    initialHit[1] = fldShipFindBlockingSurfaceEdge(&initialPoint[1], &start, &end, &query);
    if (initialHit[1] != 0) {
        nextLine = query.body.line;
        points[2].x = initialPoint[1].x;
        points[2].z = initialPoint[1].z;
    }
    savedEnd = initialLine.endOrDirection;
    nextHit = initialHit[1];
    angle = 0x2000;
    count = 8;
    do {
        previousHit = currentHit;
        if (currentHit != 0) {
            points[0].x = points[1].x;
            points[0].z = points[1].z;
        }
        currentHit = nextHit;
        if (nextHit != 0) {
            points[1].x = points[2].x;
            points[1].z = points[2].z;
            currentLine = nextLine;
        }
        if (count >= 2) {
            angle += 0x2000;
            end.x = njSin(angle);
            start.x = point->x - end.x;
            end.x = 30.0f * end.x + point->x;
            end.z = njCos(angle);
            start.z = point->z - end.z;
            end.z = 30.0f * end.z + point->z;
            nextHit = fldShipFindBlockingSurfaceEdge(next, &start, &end, &query);
            if (nextHit != 0) nextLine = query.body.line;
        } else {
            nextHit = initialHit[2 - count];
            if (nextHit != 0) {
                points[2].x = initialPoint[2 - count].x;
                points[2].z = initialPoint[2 - count].z;
                nextLine.start = initialLine.start;
                nextLine.endOrDirection = savedEnd;
            }
        }
        if (currentHit != 0) {
            if (nextHit != 0) {
                candidate.start.x = points[1].x;
                candidate.start.y = point->y;
                candidate.start.z = points[1].z;
                candidate.endOrDirection.x = points[2].x - points[1].x;
                candidate.endOrDirection.y = 0.0f;
                candidate.endOrDirection.z = points[2].z - points[1].z;
                if (0.010000001f > candidate.endOrDirection.x * candidate.endOrDirection.x + candidate.endOrDirection.z * candidate.endOrDirection.z) {
                    candidate.start.x = currentLine.start.x;
                    candidate.start.y = point->y;
                    candidate.start.z = currentLine.start.z;
                    candidate.endOrDirection.x = currentLine.endOrDirection.x - currentLine.start.x;
                    candidate.endOrDirection.y = 0.0f;
                    candidate.endOrDirection.z = currentLine.endOrDirection.z - currentLine.start.z;
                }
                distance = fn_8028FEA4(point, &candidate, &nearest);
                if (!found) {
                    found = 1;
                    bestDistance = distance;
                    normalX = nearest.x;
                    normalZ = nearest.z;
                    bestLine = candidate;
                } else if (bestDistance > distance) {
                    found = 1;
                    bestDistance = distance;
                    normalX = nearest.x;
                    normalZ = nearest.z;
                    bestLine = candidate;
                }
            } else if (previousHit == 0) {
                candidate.start.x = currentLine.start.x;
                candidate.start.y = point->y;
                candidate.start.z = currentLine.start.z;
                candidate.endOrDirection.x = currentLine.endOrDirection.x - currentLine.start.x;
                candidate.endOrDirection.y = 0.0f;
                candidate.endOrDirection.z = currentLine.endOrDirection.z - currentLine.start.z;
                distance = fn_8028FEA4(point, &candidate, &nearest);
                if (!found) {
                    found = 1;
                    bestDistance = distance;
                    normalX = nearest.x;
                    normalZ = nearest.z;
                    bestLine = candidate;
                } else if (bestDistance > distance) {
                    found = 1;
                    bestDistance = distance;
                    normalX = nearest.x;
                    normalZ = nearest.z;
                    bestLine = candidate;
                }
            }
        }
    } while (--count > 0);
    if (found) {
        if (0.0f < bestDistance) {
            normalX = (normalX - point->x) / bestDistance;
            normalZ = (normalZ - point->z) / bestDistance;
        } else {
            njUnitVector(&bestLine.endOrDirection);
            vecRotateY(&start, &bestLine.endOrDirection, 0x4000);
            normalX = start.x;
            normalZ = start.z;
        }
        offsetX = 20.0f * normalX;
        offsetZ = 20.0f * normalZ;
        start.x = point->x + offsetX;
        start.z = point->z + offsetZ;
        hit = collisionSnapPointToSurface(&start, &query);
        initialHit[0] = hit;
        if (fldShipIsBlockingSurfaceHit(hit, &start, &query, point->y) == 0) {
            start.x = point->x - offsetX;
            start.y = point->y;
            start.z = point->z - offsetZ;
            hit = collisionSnapPointToSurface(&start, &query);
            initialHit[0] = hit;
            if (fldShipIsBlockingSurfaceHit(hit, &start, &query, point->y) != 0) {
                normalX = -normalX;
                normalZ = -normalZ;
            } else {
                normalX = normalZ = 0.0f;
            }
        }
        work->velocity.x += 0.2f * normalX;
        work->velocity.z += 0.2f * normalZ;
        limit = fldShipGetSurfaceDriftSpeedLimit(point, collision);
        if (0.0f < limit) {
            length = fn_80291A5C(work->velocity.x * work->velocity.x + work->velocity.z * work->velocity.z);
            if (limit < length) {
                work->velocity.x = (work->velocity.x * limit) / length;
                work->velocity.z = (work->velocity.z * limit) / length;
            }
        }
        fldShipSurfaceDriftNormal.fields.vector.x = normalX;
        fldShipSurfaceEdgeDistance = bestDistance;
        fldShipSurfaceDriftNormal.fields.vector.z = normalZ;
    }
    return found;
}

/* NON_MATCHING: fldShipApplyPassableEdgeDrift - collision window copies and FP scheduling differ after array, local-order and branch probes */
s32 fldShipApplyPassableEdgeDrift(fldShipVector *point, fldShipWork *work, fldShipCollisionView *collision)
{
    fldShipCollisionView query;
    fldShipVector points[3];
    fldShipLine nextLine, currentLine;
    fldShipVector initialPoint[2];
    fldShipLine initialLine, candidate, bestLine;
    fldShipVector end, start, nearest, savedEnd;
    s32 initialHit[2];
    s32 currentHit, nextHit, previousHit;
    fldShipVector *next = &points[2];
    s32 found = 0;
    s32 angle, count, hit;
    f32 distance, bestDistance, normalX, normalZ, offsetX, offsetZ, limit, length;
    query.body.line = collision->body.line;
    query.objectKey = collision->objectKey;
    query.slotIndex = collision->slotIndex;
    query.objectIndex = collision->objectIndex;
    query.options = collision->options;
    start.x = end.x = point->x;
    start.y = end.y = point->y;
    start.z = point->z - 1.0f;
    end.z = 30.0f + point->z;
    initialHit[0] = fldShipFindPassableSurfaceEdge(&initialPoint[0], &start, &end, &query);
    if (initialHit[0] != 0) {
        initialLine = query.body.line;
        points[1].x = initialPoint[0].x;
        points[1].z = initialPoint[0].z;
    }
    currentHit = initialHit[0];
    end.x = njSin(0x2000);
    start.x = point->x - end.x;
    end.x = 30.0f * end.x + point->x;
    end.z = njCos(0x2000);
    start.z = point->z - end.z;
    end.z = 30.0f * end.z + point->z;
    initialHit[1] = fldShipFindPassableSurfaceEdge(&initialPoint[1], &start, &end, &query);
    if (initialHit[1] != 0) {
        nextLine = query.body.line;
        points[2].x = initialPoint[1].x;
        points[2].z = initialPoint[1].z;
    }
    savedEnd = initialLine.endOrDirection;
    nextHit = initialHit[1];
    angle = 0x2000;
    count = 8;
    do {
        previousHit = currentHit;
        if (currentHit != 0) {
            points[0].x = points[1].x;
            points[0].z = points[1].z;
        }
        currentHit = nextHit;
        if (nextHit != 0) {
            points[1].x = points[2].x;
            points[1].z = points[2].z;
            currentLine = nextLine;
        }
        if (count >= 2) {
            angle += 0x2000;
            end.x = njSin(angle);
            start.x = point->x - end.x;
            end.x = 30.0f * end.x + point->x;
            end.z = njCos(angle);
            start.z = point->z - end.z;
            end.z = 30.0f * end.z + point->z;
            nextHit = fldShipFindPassableSurfaceEdge(&points[2], &start, &end, &query);
            if (nextHit != 0) nextLine = query.body.line;
        } else {
            nextHit = initialHit[2 - count];
            if (nextHit != 0) {
                points[2].x = initialPoint[2 - count].x;
                points[2].z = initialPoint[2 - count].z;
                nextLine.start = initialLine.start;
                nextLine.endOrDirection = savedEnd;
            }
        }
        if (currentHit != 0) {
            if (nextHit != 0) {
                candidate.start.x = points[1].x;
                candidate.start.y = point->y;
                candidate.start.z = points[1].z;
                candidate.endOrDirection.x = points[2].x - points[1].x;
                candidate.endOrDirection.y = 0.0f;
                candidate.endOrDirection.z = points[2].z - points[1].z;
                if (0.010000001f > candidate.endOrDirection.x * candidate.endOrDirection.x + candidate.endOrDirection.z * candidate.endOrDirection.z) {
                    candidate.start.x = currentLine.start.x;
                    candidate.start.y = point->y;
                    candidate.start.z = currentLine.start.z;
                    candidate.endOrDirection.x = currentLine.endOrDirection.x - currentLine.start.x;
                    candidate.endOrDirection.y = 0.0f;
                    candidate.endOrDirection.z = currentLine.endOrDirection.z - currentLine.start.z;
                }
                distance = fn_8028FEA4(point, &candidate, &nearest);
                if (20.0f > distance) {
                    if (!found) {
                        found = 1;
                        bestDistance = distance;
                        normalX = nearest.x;
                        normalZ = nearest.z;
                        bestLine = candidate;
                    } else if (bestDistance > distance) {
                        found = 1;
                        bestDistance = distance;
                        normalX = nearest.x;
                        normalZ = nearest.z;
                        bestLine = candidate;
                    }
                }
            } else if (previousHit == 0) {
                candidate.start.x = currentLine.start.x;
                candidate.start.y = point->y;
                candidate.start.z = currentLine.start.z;
                candidate.endOrDirection.x = currentLine.endOrDirection.x - currentLine.start.x;
                candidate.endOrDirection.y = 0.0f;
                candidate.endOrDirection.z = currentLine.endOrDirection.z - currentLine.start.z;
                distance = fn_8028FEA4(point, &candidate, &nearest);
                if (20.0f > distance) {
                    if (!found) {
                        found = 1;
                        bestDistance = distance;
                        normalX = nearest.x;
                        normalZ = nearest.z;
                        bestLine = candidate;
                    } else if (bestDistance > distance) {
                        found = 1;
                        bestDistance = distance;
                        normalX = nearest.x;
                        normalZ = nearest.z;
                        bestLine = candidate;
                    }
                }
            }
        }
    } while (--count > 0);
    if (found) {
        if (0.0f < bestDistance) {
            normalX = (point->x - normalX) / bestDistance;
            normalZ = (point->z - normalZ) / bestDistance;
        } else {
            njUnitVector(&bestLine.endOrDirection);
            vecRotateY(&start, &bestLine.endOrDirection, 0x4000);
            normalX = start.x;
            normalZ = start.z;
        }
        offsetX = 20.0f * normalX;
        offsetZ = 20.0f * normalZ;
        start.x = point->x + offsetX;
        start.z = point->z + offsetZ;
        hit = collisionSnapPointToSurface(&start, &query);
        initialHit[0] = hit;
        if (fldShipIsBlockingSurfaceHit(hit, &start, &query, point->y) == 0) {
            start.x = point->x - offsetX;
            start.y = point->y;
            start.z = point->z - offsetZ;
            hit = collisionSnapPointToSurface(&start, &query);
            initialHit[0] = hit;
            if (fldShipIsBlockingSurfaceHit(hit, &start, &query, point->y) != 0) {
                normalX = -normalX;
                normalZ = -normalZ;
            } else {
                normalX = normalZ = 0.0f;
            }
        }
        work->velocity.x += 0.2f * normalX;
        work->velocity.z += 0.2f * normalZ;
        limit = fldShipGetSurfaceDriftSpeedLimit(point, collision);
        if (0.0f < limit) {
            length = fn_80291A5C(work->velocity.x * work->velocity.x + work->velocity.z * work->velocity.z);
            if (limit < length) {
                work->velocity.x = (work->velocity.x * limit) / length;
                work->velocity.z = (work->velocity.z * limit) / length;
            }
        }
        fldShipSurfaceDriftNormal.fields.vector.x = normalX;
        fldShipSurfaceEdgeDistance = bestDistance;
        fldShipSurfaceDriftNormal.fields.vector.z = normalZ;
    }
    return found;
}

void fldShipAddSurfaceDrift(fldShipVector *out, fldShipVector *point, fldShipWork *work, fldShipCollisionView *collision)
{
    s32 result = 0;
    s32 type;
    if (150.0f >= point->y && (collision->surfaceFlags & 0x8000)) {
        switch ((collision->surfaceFlags >> 8) & 0x7F) {
        case 0: case 2: type = 1; break;
        case 1: case 3: case 30: type = 2; break;
        case 4: case 6: type = -150.0f <= point->y ? 1 : 0; break;
        case 5: case 7: type = -150.0f <= point->y ? 2 : 0; break;
        default: type = 0; break;
        }
        if (type == 1) result = fldShipApplyPassableEdgeDrift(point, work, collision);
        else if (type == 2) result = fldShipApplyBlockingEdgeDrift(point, work, collision);
    }
    if (result == 0) {
        work->velocity.x *= 0.9f;
        work->velocity.z *= 0.9f;
    } else {
        fldShipSurfaceEdgeDistance = -1.0f;
    }
    out->x += work->velocity.x;
    out->z += work->velocity.z;
}

void fldShipDampVerticalSpeedNearLimits(fldShipVector *speed, fldShipVector *point)
{
    f32 factor;
    s32 ship;
    if (0.0f < speed->y) {
        if (380.0f < point->y) { factor = point->y - 380.0f; factor = 20.0f - factor; speed->y *= factor / 20.0f; }
        else {
            ship = lbl_80310A1C.shipIndex;
            if (!(lbl_802E1154[ship].traversalFlags & 0x10) && 130.0f < point->y) { factor = point->y - 130.0f; factor = 20.0f - factor; speed->y *= factor / 20.0f; }
        }
    } else if (0.0f > speed->y) {
        if (-230.0f > point->y) { factor = -230.0f - point->y; factor = 20.0f - factor; speed->y *= factor / 20.0f; }
        else {
            ship = lbl_80310A1C.shipIndex;
            if (!(lbl_802E1154[ship].traversalFlags & 0x20) && -130.0f > point->y) { factor = -130.0f - point->y; factor = 20.0f - factor; speed->y *= factor / 20.0f; }
        }
    }
}

void vecAddDeltaWithSpeedLimit(fldShipVector *speed, fldShipVector *delta, f32 limit)
{
    f32 x = speed->x + delta->x;
    f32 y = speed->y + delta->y;
    f32 z = speed->z + delta->z;
    f32 oldLength = speed->z * speed->z + (speed->x * speed->x + speed->y * speed->y);
    f32 newLength = z * z + (x * x + y * y);
    f32 factor;
    if (oldLength > newLength) {
        speed->x = x;
        speed->y = y;
        speed->z = z;
    } else if (0.000000009999999f < limit * limit) {
        if (newLength < limit * limit) {
            speed->x = x;
            speed->y = y;
            speed->z = z;
        } else {
            factor = limit / fn_80291A5C(newLength);
            speed->x = x * factor;
            speed->y = y * factor;
            speed->z = z * factor;
        }
    }
}

void fldShipAddExternalVelocity(fldShipVector *delta, f32 limit)
{
    fldShipExternalVelocityUpdated = 1;
    vecAddDeltaWithSpeedLimit(&lbl_802E1118.externalVelocity, delta, limit);
}

void fldShipSetPositionAndHeading(fldShipVector *position, s32 *heading)
{
    if (lbl_80347450 == 0) return;
    if (position != 0) {
        lbl_80347450->position.x = position->x;
        lbl_80347450->position.y = position->y;
        lbl_80347450->position.z = position->z;
    }
    if (heading != 0) lbl_80347450->angles.y = *heading;
}

s32 fldShipTestColliderOverlap(void *collider)
{
    s32 result = 0;
    if (lbl_80347450 != 0 && lbl_80347450->bodyCollider != 0) result = colliderTestOverlap(collider, lbl_80347450->bodyCollider);
    return result;
}

f32 fldShipUpdateVerticalSpeed(fldShipVector *out, fldShipWork *work, fldShipParts *parts, f32 input)
{
    f32 speed, step;
    work->angles.x = angleEaseToward(0, work->angles.x, 4.0f);
    if (parts->verticalInput != 0.0f) {
        speed = 0.1f * parts->verticalInput + work->velocity.y;
        step = parts->maxSpeed / 2.0f;
        if (speed > step) speed = step;
        else if (speed < -step) speed = -step;
    } else if (work->velocity.y != 0.0f) {
        if (0.0f >= input) step = 0.078125f;
        else { step = input / 128.0f; step = 0.5f * step; }
        if (0.0f < work->velocity.y) {
            speed = work->velocity.y - step;
            if (0.0f > speed) speed = 0.0f;
        } else {
            speed = work->velocity.y + step;
            if (0.0f < speed) speed = 0.0f;
        }
    } else speed = 0.0f;
    work->velocity.y = speed;
    out->y = speed;
    out->x = out->z = 0.0f;
    return speed;
}

f32 fldShipUpdateReverseSpeed(fldShipVector *out, fldShipWork *work, fldShipParts *parts, f32 input)
{
    f32 limit;
    f32 step;
    work->angles.x = angleEaseToward(0, work->angles.x, 4.0f);
    work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
    parts->turnRate = 0.0f;
    if (0.0f > input) {
        step = input / 128.0f;
        input = step * 0.1f + work->forwardSpeed;
        limit = 0.5f * -parts->maxSpeed;
        if (input < limit) input = limit;
        calcForwardOffsetFromAngles(out, &work->angles, -input);
    } else {
        if (0.0f < input) step = input / 128.0f;
        else step = 0.15625f + (f32)__fabs(parts->verticalInput);
        input = 0.5f * step + work->forwardSpeed;
        if (0.0f <= input) {
            out->x = out->y = out->z = 0.0f;
            input = 0.0f;
        } else calcForwardOffsetFromAngles(out, &work->angles, -input);
    }
    work->forwardSpeed = input;
    return input;
}

f32 fldShipUpdateForwardSpeed(fldShipVector *out, fldShipWork *work, fldShipParts *parts, f32 input)
{
    f32 speed, factor;
    if (0.0f < input) {
        factor = input / 128.0f;
        speed = 0.1f * factor + work->forwardSpeed;
        if (parts->maxSpeed < speed) speed = parts->maxSpeed;
        work->angles.y -= (s32)parts->turnRate;
        work->angularVelocity.y = angleEaseToward((s32)(4.0f * -parts->turnRate), work->angularVelocity.y, 4.0f);
        work->angles.x = angleEaseToward((s32)(-3712.0f * parts->verticalInput), work->angles.x, 4.0f);
        if (parts->turnRate != 0.0f) {
            factor = -work->forwardSpeed / parts->maxSpeed;
            parts->targetRoll = factor * angleDiffWrapped16(0, work->angularVelocity.y);
        }
        calcForwardOffsetFromAngles(out, &work->angles, -speed);
    } else {
        if (0.0f > input) factor = input / 128.0f;
        else factor = -(f32)__fabs(parts->verticalInput) - 0.15625f;
        speed = 0.5f * factor + work->forwardSpeed;
        work->angles.x = angleEaseToward(0, work->angles.x, 4.0f);
        work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
        parts->turnRate = 0.0f;
        if (0.0f >= speed) {
            out->x = out->y = out->z = 0.0f;
            speed = 0.0f;
        } else calcForwardOffsetFromAngles(out, &work->angles, -speed);
    }
    work->forwardSpeed = speed;
    return speed;
}

#pragma dont_inline reset
/* [V] Startup 801DC65C-801DC688 selects unscaled u16/s16 in GQR3/GQR5. */
static inline f32 input_u16(register const u16 *input)
{
#ifdef __MWERKS__
    register f32 result;
    asm { psq_l result, 0(input), 1, 3 }
    return result;
#else
    return (f32)*input;
#endif
}

static inline f32 input_s16(register const s16 *input)
{
#ifdef __MWERKS__
    register f32 result;
    asm { psq_l result, 0(input), 1, 5 }
    return result;
#else
    return (f32)*input;
#endif
}

/* NON_MATCHING: fldShipMoveFromInput - input lifetimes, range tests and shared-vector addressing differ after conversion and dispatch probes */
void fldShipMoveFromInput(fldShipWork *work)
{
    fldShipVector delta = fldShipZeroVector;
    fldShipParts *parts = work->parts;
    fldShipInputView *controller;
    s32 stickMode, turning, verticalMode, stickAngle;
    s16 requestedMode;
    f32 stickMagnitude = controllerGetStickMagnitude(5, 0);
    f32 trigger, length, x, y, z, factor;
    stickAngle = controllerGetStickAngle(5, 0);
    stickMode = turning = 0;
    parts->turnRate = parts->targetRoll = 0.0f;
    if ((0xC000 < stickAngle || stickAngle < 0x4000) && 20.0f < stickMagnitude) {
        stickMode = 1;
        turning = 1;
        parts->turnRate = angleDiffWrapped16(0, stickAngle) / 50.0f;
    } else if (stickAngle > 0x7000 && 0x9000 > stickAngle && 20.0f < stickMagnitude) {
        stickMode = 2;
    } else if ((stickAngle <= 0x7000 || 0x9000 <= stickAngle) && 20.0f < stickMagnitude) {
        turning = 1;
        parts->turnRate = angleDiffWrapped16(0, stickAngle) / 50.0f;
    }
    parts->verticalInput = 0.0f;
    verticalMode = 0;
    controller = lbl_80311A60[0];
    if (controller->verticalStick != 0) {
        verticalMode = controller->verticalStick > 0 ? 1 : 2;
        parts->verticalInput = input_s16(&controller->verticalStick) / 44.0f;
    } else if (controller->descentTrigger != 0 || controller->ascentTrigger != 0) {
        if (controller->ascentTrigger != 0) {
            verticalMode = 1;
            trigger = input_u16(&controller->ascentTrigger);
        }
        if (controller->descentTrigger != 0) {
            verticalMode |= 2;
            trigger = input_u16(&controller->descentTrigger) * -1.0f;
        }
        if (verticalMode == 1 || verticalMode == 2) parts->verticalInput = trigger / 150.0f;
    }
    requestedMode = 0;
    if (stickMode == 1) requestedMode = 1;
    else if (stickMode == 2) requestedMode = 3;
    else if (turning) requestedMode = (verticalMode >= 1 && verticalMode <= 2) ? 5 : 2;
    else if (verticalMode == 1 || verticalMode == 2) requestedMode = 4;
    if (parts->movementMode == 0) parts->movementMode = requestedMode;
    switch (parts->movementMode) {
    case 1:
        if (requestedMode == 1) fldShipUpdateForwardSpeed(&delta, work, parts, stickMagnitude);
        else if (fldShipUpdateForwardSpeed(&delta, work, parts, requestedMode == 0 ? 0.0f : -stickMagnitude) == 0.0f) parts->movementMode = 0;
        break;
    case 2:
        parts->movementMode = requestedMode;
        switch (requestedMode) {
        case 1: fldShipUpdateForwardSpeed(&delta, work, parts, stickMagnitude); break;
        case 2: apply_turn(work, parts); break;
        case 3: fldShipUpdateReverseSpeed(&delta, work, parts, -stickMagnitude); break;
        case 4:
            fldShipUpdateVerticalSpeed(&delta, work, parts, stickMagnitude);
            work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
            break;
        case 5:
            apply_turn(work, parts);
            fldShipUpdateVerticalSpeed(&delta, work, parts, stickMagnitude);
            break;
        default:
            work->angles.x = angleEaseToward(0, work->angles.x, 4.0f);
            work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
            break;
        }
        break;
    case 3:
        if (requestedMode == 3) fldShipUpdateReverseSpeed(&delta, work, parts, -stickMagnitude);
        else {
            if (requestedMode == 0) stickMagnitude = 0.0f;
            if (fldShipUpdateReverseSpeed(&delta, work, parts, stickMagnitude) == 0.0f) parts->movementMode = 0;
        }
        break;
    case 4:
        if (requestedMode == 4) {
            work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
            fldShipUpdateVerticalSpeed(&delta, work, parts, 0.0f);
        } else if (requestedMode == 1 || requestedMode == 3) {
            parts->verticalInput = 0.0f;
            work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
            if (fldShipUpdateVerticalSpeed(&delta, work, parts, stickMagnitude) == 0.0f) parts->movementMode = 0;
        } else if (requestedMode == 2) {
            apply_turn(work, parts);
            if (fldShipUpdateVerticalSpeed(&delta, work, parts, 0.0f) == 0.0f) parts->movementMode = 2;
        } else if (requestedMode == 5) {
            apply_turn(work, parts);
            fldShipUpdateVerticalSpeed(&delta, work, parts, stickMagnitude);
            parts->movementMode = 5;
        } else {
            work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
            if (fldShipUpdateVerticalSpeed(&delta, work, parts, 0.0f) == 0.0f) parts->movementMode = 0;
        }
        break;
    case 5:
        if (requestedMode == 5) {
            apply_turn(work, parts);
            fldShipUpdateVerticalSpeed(&delta, work, parts, stickMagnitude);
        } else if (requestedMode == 1 || requestedMode == 3) {
            parts->verticalInput = 0.0f;
            work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
            apply_turn(work, parts);
            if (fldShipUpdateVerticalSpeed(&delta, work, parts, stickMagnitude) == 0.0f) parts->movementMode = 0;
        } else if (requestedMode == 2) {
            apply_turn(work, parts);
            if (fldShipUpdateVerticalSpeed(&delta, work, parts, 0.0f) == 0.0f) parts->movementMode = 2;
        } else if (requestedMode == 4) {
            work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
            fldShipUpdateVerticalSpeed(&delta, work, parts, 0.0f);
            parts->movementMode = 4;
        } else {
            work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
            if (fldShipUpdateVerticalSpeed(&delta, work, parts, 0.0f) == 0.0f) parts->movementMode = 0;
        }
        break;
    default:
        work->angles.x = angleEaseToward(0, work->angles.x, 4.0f);
        work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
        break;
    }
    delta.x += lbl_802E1118.correctionVelocity.x + lbl_802E1118.externalVelocity.x;
    delta.y += lbl_802E1118.correctionVelocity.y + lbl_802E1118.externalVelocity.y;
    delta.z += lbl_802E1118.correctionVelocity.z + lbl_802E1118.externalVelocity.z;
    if (lbl_80311AC0.mapNumber == 0x63) {
        fldShipAddSurfaceDrift(&delta, &work->position, work, work->surfaceContact);
        fldShipDampVerticalSpeedNearLimits(&delta, &work->position);
    }
    x = delta.x * delta.x;
    y = delta.y * delta.y;
    z = delta.z * delta.z;
    length = z + (x + y);
    if (length > 16.0f) {
        factor = 4.0f / fn_80291A5C(length);
        delta.x *= factor;
        delta.y *= factor;
        delta.z *= factor;
    }
    work->position.x += delta.x;
    work->position.y += delta.y;
    work->position.z += delta.z;
}

#pragma dont_inline on

s32 fldShipUpdateSurfaceContact(fldShipWork *work)
{
    fldShipVector point;
    s32 result = 0;
    f32 speed;
    f64 absolute;
    if (work->surfaceContact != 0) {
        work->surfaceContact->options = 1;
        point.x = work->position.x;
        point.y = 1.0f + work->position.y;
        point.z = work->position.z;
        result = collisionSnapPointToObjectSurface(&point, work->surfaceContact, 0xFFFF, (u16)lbl_8030A3C8.aboveObjectId);
        work->surfaceContact->options = 4;
        if (result != 0) {
            lbl_8034740E = work->surfaceContact->surfaceFlags & 0xF;
            lbl_80346D88 = point.y;
        }
        if ((work->surfaceContact->surfaceFlags & 0xFF00) == 0x8300 && 150.0f < work->position.y && 170.0f >= work->position.y) {
            point.x = 0.0f;
            point.y = 0.5f;
            point.z = 0.0f;
            fldShipExternalVelocityUpdated = 1;
            vecAddDeltaWithSpeedLimit(&lbl_802E1118.externalVelocity, &point, 4.0f);
        }
    }
    if (lbl_8034740E < 1 || lbl_8034740E > 9) lbl_80347410 = 0.0f;
    else {
        absolute = __fabs(work->forwardSpeed);
        speed = absolute;
        if (0.0f < speed) { speed /= work->parts->maxSpeed; lbl_80347410 += 1.7f * speed; }
    }
    return result;
}

void fldShipDrawParts(fldShipWork *work)
{
    fldShipParts *parts = work->parts;
    fldShipPart *part = parts->entries;
    s32 count = parts->partCount;
    s32 savedRoll, savedPitch, savedRecordState;
    f32 savedVisibility, lastFrame;
    do {
        if (part->enabled != 0) {
            switch (part->type) {
            case 0:
                work->textureList = part->textureList;
                work->model = part->model;
                work->motion = part->motion;
                work->secondaryMotion = part->secondaryMotion;
                work->motionFrame = part->frameOrDeflection;
                work->motionSpeed = part->motionSpeed;
                actorDrawMotion(work);
                part->frameOrDeflection = work->motionFrame;
                if (part->motion != 0) {
                    lastFrame = (f32)(part->motion->frameCount - 1);
                    if (part->frameOrDeflection > lastFrame) part->frameOrDeflection -= lastFrame;
                }
                break;
            case 1: case 2: case 5:
                work->textureList = part->textureList;
                work->model = part->model;
                actorDrawStaticModel(work);
                break;
            case 3:
                savedVisibility = work->visibilityOffset;
                work->visibilityOffset = part->visibilityOffset;
                work->textureAnimation = part->textureAnimation;
                work->frameSequence = part->frameSequence;
                work->drawMode |= 0x4000;
                actorDrawSequenceFrame(work);
                work->drawMode &= ~0x4000;
                work->visibilityOffset = savedVisibility;
                break;
            case 4:
                savedPitch = work->angles.x;
                savedRoll = work->angles.z;
                work->angles.x = work->angles.z = 0;
                savedRecordState = lbl_8034753C;
                lbl_8034753C = 1;
                work->textureList = 0;
                work->model = part->model;
                actorRecordModelWithCurrentState(work);
                lbl_8034753C = savedRecordState;
                work->angles.x = savedPitch;
                work->angles.z = savedRoll;
                break;
            }
        }
        part++;
    } while (--count > 0);
}

/* NON_MATCHING: fldShipUpdateMovementEffectPart - fade distance and cached resource values use different registers after lifetime and pointer probes */
void fldShipUpdateMovementEffectPart(fldShipWork *shipWork, fldShipPart *effectPart)
{
    register f32 distance;
    f32 x, z, speedX, speedZ, y, length, hideEffect;
    fldShipPart *part = effectPart;
    fldShipWork *work = shipWork;
    fldShipMotionState *state = &lbl_802E1118;
    s32 movementAngle, driftAngle, angleDifference;
    fldShipParameters *stats;
    fldShipTextureAnimation *animation = part->textureAnimation;
    fldShipFrameSequence *frame = part->frameSequence;
    if (animation == 0 || frame == 0) return;
    frame->currentFrame++;
    if (animation->frameCount <= frame->currentFrame) frame->currentFrame = 0;
    if (0.1f < work->forwardSpeed) {
        x = state->correctionVelocity.x * state->correctionVelocity.x;
        y = state->correctionVelocity.y * state->correctionVelocity.y;
        z = state->correctionVelocity.z * state->correctionVelocity.z;
        if (0.0f < z + (x + y)) hideEffect = -1.0f;
        else {
            x = work->position.x - work->previousPosition.x;
            y = work->position.y - work->previousPosition.y;
            z = work->position.z - work->previousPosition.z;
            speedX = work->velocity.x + state->externalVelocity.x;
            speedZ = work->velocity.z + state->externalVelocity.z;
            distance = fn_80291A5C(z * z + (x * x + y * y));
            if (speedX != 0.0f || speedZ != 0.0f) {
                movementAngle = vecGetYawAngle(x, z);
                driftAngle = vecGetYawAngle(speedX, speedZ);
                if ((angleDifference = angleDiffWrapped16(movementAngle, driftAngle)) < 0) angleDifference = -angleDifference;
                length = fn_80291A5C(speedX * speedX + speedZ * speedZ);
                if (angleDifference > 0x7000) distance += length;
                else distance -= length;
            }
            hideEffect = distance >= 3.99f ? 0.0f : -1.0f;
        }
        if (hideEffect != 0.0f) {
            part->visibilityOffset -= 0.06666667f;
            if (-1.0f > part->visibilityOffset) part->visibilityOffset = -1.0f;
        } else {
            part->visibilityOffset = 0.033333335f + part->visibilityOffset;
            if (0.0f < part->visibilityOffset) part->visibilityOffset = 0.0f;
        }
    } else {
        part->visibilityOffset -= 0.06666667f;
        if (-1.0f > part->visibilityOffset) part->visibilityOffset = -1.0f;
    }
    part->enabled = -1.0f < part->visibilityOffset ? 1 : 0;
    if (part->enabled != 0) {
        stats = &state->shipParameters[lbl_80310A1C.shipIndex];
        if (stats->soundBank < 0) return;
        part->soundCheckTimer--;
        if (work->movementSound == 0) {
            work->movementSound = sndPlaySequence(1, (s8)stats->soundBank, (s8)stats->soundSequence);
            part->soundCheckTimer = 30;
        } else if (part->soundCheckTimer <= 0) {
            part->soundCheckTimer = 30;
            if (sndIsHandleActive(work->movementSound) == 0) work->movementSound = 0;
        }
    } else if (work->movementSound != 0) {
        sndStopHandle(work->movementSound);
        work->movementSound = 0;
    }
}

/* NON_MATCHING: fldShipUpdatePartAnimations - the part switch tree and interpolation FP scheduling differ after explicit-case and temporary probes */
void fldShipUpdatePartAnimations(fldShipWork *work)
{
    fldShipParts *parts = work->parts;
    fldShipPart *part;
    s32 count;
    f32 target;
    work->angles.z = angleEaseToward((s32)parts->targetRoll, work->angles.z, 4.0f);
    part = parts->entries;
    count = parts->partCount;
    do {
        switch (part->type) {
        case 0:
            parts = work->parts;
            if (0.0f < work->forwardSpeed) part->motionSpeed = 0.2f + work->forwardSpeed / parts->maxSpeed;
            else part->motionSpeed = 0.2f;
            break;
        case 1:
            parts = work->parts;
            target = parts->movementMode == 1 ? parts->turnRate / 819.0f : 0.0f;
            target -= part->frameOrDeflection;
            part->frameOrDeflection = target * 0.25f + part->frameOrDeflection;
            modelSetRotationYAtDepth(part->model, 1, (s32)(8192.0f * part->frameOrDeflection));
            break;
        case 2:
            parts = work->parts;
            target = parts->movementMode == 1 ? parts->verticalInput : 0.0f;
            target -= part->frameOrDeflection;
            part->frameOrDeflection = target * 0.25f + part->frameOrDeflection;
            modelSetRotationXAtDepth(part->model, 1, (s32)(5461.0f * part->frameOrDeflection));
            break;
        case 3:
            fldShipUpdateMovementEffectPart(work, part);
            break;
        case 4:
            break;
        case 5:
            break;
        }
        part++;
    } while (--count > 0);
}

UnkTask *fldShipRestoreBobPhase(UnkTask *task, fldShipWork *work)
{
    ((fldShipWork *)task->unk24)->pivotAngles.x = work->pivotAngles.x;
    return task;
}

/* NON_MATCHING: fldShipIdleActorCallback - bob-ratio FP registers still differ after a three-minute permuter run and three manual expression probes */
s32 fldShipIdleActorCallback(fldShipWork *work)
{
    s32 heading, bobPhase;
    fldShipParts *parts = work->parts;
    f32 factor, ratio, speed;
    parts->movementMode = 0;
    parts->turnRate = parts->verticalInput = parts->targetRoll = 0.0f;
    work->angularVelocity.y = angleEaseToward(0, work->angularVelocity.y, 4.0f);
    work->previousPosition.x = work->position.x;
    work->previousPosition.y = work->position.y;
    work->previousPosition.z = work->position.z;
    work->velocity.y = work->forwardSpeed = 0.0f;
    heading = work->angles.y;
    work->angles.y = heading + work->angularVelocity.y;
    work->usePivotTransform = 1;
    fldShipUpdatePartAnimations(work);
    bobPhase = work->pivotAngles.x;
    work->pivotAngles.x = 0;
    factor = 1.0f;
    speed = parts->maxSpeed;
    ratio = (f32)__fabs(work->forwardSpeed);
    ratio /= speed;
    factor -= ratio;
    factor *= 0.3f;
    work->pivotOffset.y = factor * njSin(bobPhase);
    if (0.0f < work->forwardSpeed) {
        if (bobPhase & 0x7FFFF) bobPhase = (bobPhase + 0x100) & 0xFFFF;
    } else bobPhase = (bobPhase + 0x100) & 0xFFFF;
    fldShipDrawParts(work);
    work->usePivotTransform = 0;
    work->pivotAngles.x = bobPhase;
    work->angles.y = heading;
    return 1;
}

/* NON_MATCHING: fldShipDrawWithBobbing - the bob ratio still uses different FP registers after a bounded permuter search and three compiled source-shape probes */
void fldShipDrawWithBobbing(fldShipWork *work)
{
    s32 heading = work->angles.y, bobPhase;
    fldShipParts *parts = work->parts;
    f32 ratio, factor, limit;
    work->angles.y = heading + work->angularVelocity.y;
    work->usePivotTransform = 1;
    fldShipUpdatePartAnimations(work);
    bobPhase = work->pivotAngles.x;
    work->pivotAngles.x = 0;
    limit = parts->maxSpeed;
    factor = 1.0f;
    ratio = (f32)__fabs(work->forwardSpeed);
    ratio /= limit;
    factor -= ratio;
    factor *= 0.3f;
    ratio = 0.0f;
    work->pivotOffset.y = factor * njSin(bobPhase);
    if (ratio < work->forwardSpeed) {
        if (bobPhase & 0x7FFFF) bobPhase = (bobPhase + 0x100) & 0xFFFF;
    } else bobPhase = (bobPhase + 0x100) & 0xFFFF;
    fldShipDrawParts(work);
    work->usePivotTransform = 0;
    work->pivotAngles.x = bobPhase;
    work->angles.y = heading;
}

void fldShipFreeModelParts(fldShipWork *work)
{
    s32 count;
    fldShipParts *parts;
    fldShipPart *part;
    if ((count = work->modelPartCount) > 0) {
        parts = work->parts;
        if (parts != 0) {
            part = parts->entries;
            do {
                if (part->textureAnimation != 0) texAnimCacheReleaseBinding(&lbl_803474EC, part->textureAnimation);
                if (part->frameSequence != 0) animFreeFrameSequence(part->frameSequence);
                if (part->textureList != 0) texListRelease(part->textureList, 0);
                part++;
            } while (--count > 0);
            memFree(parts);
            work->parts = 0;
        }
    }
    work->textureAnimation = 0;
    work->frameSequence = 0;
}

void fldShipInitModelParts(fldShipWork *work)
{
    s16 textureSize[2];
    s32 count, partIndex, parameterCount, motionCount, motionsUsed;
    fldShipResource *resource;
    fldShipParts *parts;
    fldShipPart *part;
    fldShipResourceParameters *parameters;
    fldShipResourceTable *motions;
    u32 *parameter;
    void **motion;
    s32 type;
    work->parts = 0;
    resource = work->resource;
    count = resource->models->count;
    if (count > 0) {
        parts = fn_801E1C7C((count - 1) * sizeof(fldShipPart) + sizeof(*parts));
        if (parts != 0) {
            parts->movementMode = 0;
            parts->partCount = count;
            parts->shipIndex = lbl_80310A1C.shipIndex;
            parts->maxSpeed = lbl_802E1154[parts->shipIndex].maxSpeed;
            parts->turnRate = parts->verticalInput = parts->targetRoll = 0.0f;
            parameters = resource->parameters;
            motions = resource->motions;
            parameterCount = parameters->count;
            parameter = &parameters->values[8];
            motionCount = motions->count;
            motion = motions->entries;
            motionsUsed = 0;
            part = parts->entries;
            work->parts = parts;
            for (partIndex = 0; partIndex < count; part++, partIndex++) {
                part->model = mldRecordGetModelByIndex(&part->textureList, resource, partIndex);
                if (part->textureList != 0) texLoadTexList(part->textureList);
                if (part->model != 0) {
                    type = parameterCount > partIndex + 8 ? (s32)*parameter : 6;
                    switch (type) {
                    case 0:
                        if (motionCount > motionsUsed) { part->motion = *motion; motion++; motionsUsed++; }
                        else part->motion = 0;
                        if (motionCount > motionsUsed) { part->secondaryMotion = *motion; motion++; motionsUsed++; }
                        else part->secondaryMotion = 0;
                        part->enabled = 1;
                        part->type = 0;
                        part->frameOrDeflection = 0.0f;
                        part->motionSpeed = 0.0f;
                        part->textureAnimation = 0;
                        part->frameSequence = 0;
                        break;
                    case 1:
                        part->enabled = 1;
                        part->type = 1;
                        modelUpdateNodeFlagsAtDepth(part->model, 1, -3, 0);
                        part->frameOrDeflection = 0.0f;
                        part->textureAnimation = 0;
                        part->frameSequence = 0;
                        break;
                    case 2:
                        part->enabled = 1;
                        part->type = 2;
                        modelUpdateNodeFlagsAtDepth(part->model, 1, -3, 0);
                        part->frameOrDeflection = 0.0f;
                        part->textureAnimation = 0;
                        part->frameSequence = 0;
                        break;
                    case 3:
                        part->enabled = 0;
                        part->visibilityOffset = -1.0f;
                        part->type = 3;
                        textureSize[0] = 32;
                        textureSize[1] = 32;
                        part->textureAnimation = texAnimCacheAcquireBinding(&lbl_803474EC, part->model, part->textureList, part->textureList, textureSize);
                        part->frameSequence = animAllocFrameSequence();
                        break;
                    case 4:
                        part->enabled = 1;
                        part->type = 4;
                        break;
                    case 5:
                        part->enabled = (lbl_80310B3C.unkE0 >> 22) & 1;
                        part->type = 5;
                        part->textureAnimation = 0;
                        part->frameSequence = 0;
                        break;
                    default:
                        part->enabled = 0;
                        part->type = type;
                        break;
                    }
                    parameter++;
                } else {
                    debugPrintf((char *)fldShipBadModelPartFormat, partIndex);
                    break;
                }
            }
        } else count = 0;
        work->modelPartCount = count;
    } else work->modelPartCount = 0;
}

/* NON_MATCHING: fldShipUpdateControlledTask - the nonzero caller-register case is explicit in C; movement temporaries and shared-vector addressing differ */
void fldShipUpdateControlledTask(UnkTask *task)
{
    fldShipVector previousPosition;
    s32 menuActive, heading;
    fldShipWork *work = task->unk24;
    u32 buttons;
    f32 y, z, x, wrapped;
    fldFlightHudSetAltitudeTarget(work->position.y);
    fldFlightHudSetCompassSteeringTarget(work->angularVelocity.y);
    fldFlightHudSetCompassHeadingTarget(work->angles.y);
    lbl_80347408 = 1;
    lbl_803473EC = 1;
    if (scptTskUpdateActor(work) == 0) {
        heading = work->angles.y;
        fldPlayerApplyPlacementRequest(work);
        if (heading != work->angles.y) fldFlightHudSetCompassHeading(work->angles.y, work->angles.y);
        fldShipDrawWithBobbing(work);
        previousPosition.x = work->position.x;
        previousPosition.y = work->position.y;
        previousPosition.z = work->position.z;
        if (lbl_80347444 != 1) {
            buttons = lbl_80311A60[lbl_8034757C]->pressedButtons;
            /* [V] The sole named DOL caller is fldShip at 800D1FE4, which
             * carries its non-null work pointer in r30. The original leaves
             * r30 unchanged when the 0x800 branch's first query returns zero;
             * only its zero/nonzero test is used. Preserve that nonzero case. */
            menuActive = 1;
            if (buttons & 0x800) {
                if (fldShipCanOpenYButtonMenu() != 0) menuActive = fldPauseMenuTryOpen(1);
            } else if (buttons & 0x1000) menuActive = fldPauseMenuTryOpen(0);
            else menuActive = 0;
            if (menuActive == 0) {
                lbl_80347408 = 0;
                lbl_803473EC = 0;
            }
            skyMapRevealPositionIfEnabled(&work->position);
            fldShipMoveFromInput(work);
            x = work->position.x;
            y = work->position.y;
            z = work->position.z;
            fldShipResolveAxisObstructions(&work->position, work);
            fldShipResolveDestination(work, &work->position, &previousPosition);
            fldActorResolveSolidCollisions(work);
            if (fldShipIsPositionValid(work) != 0) {
                lbl_802E1118.correctionVelocity.x *= 0.5f;
                lbl_802E1118.correctionVelocity.y *= 0.5f;
                lbl_802E1118.correctionVelocity.z *= 0.5f;
                if (x != work->position.x || y != work->position.y || z != work->position.z) {
                    lbl_802E1118.correctionVelocity.x += work->position.x - x;
                    lbl_802E1118.correctionVelocity.y += work->position.y - y;
                    lbl_802E1118.correctionVelocity.z += work->position.z - z;
                }
            } else {
                work->position.x = previousPosition.x;
                work->position.y = previousPosition.y;
                work->position.z = previousPosition.z;
            }
            fldShipUpdateSurfaceContact(work);
            if (menuActive == 0) fldPlayerScanInteractions(work);
        } else {
            work->velocity.y = 0.0f;
            work->forwardSpeed = 0.0f;
        }
        if (lbl_80311AC0.mapNumber == 0x63) {
            wrapped = work->position.x - -8400.0f;
            if (wrapped < 0.0f) {
                work->position.x = 8400.0f + wrapped;
                previousPosition.x = (8400.0f + previousPosition.x) - -8400.0f;
            } else {
                wrapped = work->position.x - 8400.0f;
                if (wrapped > 0.0f) {
                    work->position.x = -8400.0f + wrapped;
                    previousPosition.x = (-8400.0f + previousPosition.x) - 8400.0f;
                }
            }
            wrapped = work->position.z - -7200.0f;
            if (wrapped < 0.0f) {
                work->position.z = 7200.0f + wrapped;
                previousPosition.z = (7200.0f + previousPosition.z) - -7200.0f;
            } else {
                wrapped = work->position.z - 7200.0f;
                if (wrapped > 0.0f) {
                    work->position.z = -7200.0f + wrapped;
                    previousPosition.z = (-7200.0f + previousPosition.z) - 7200.0f;
                }
            }
        }
        lbl_8030A794.targetPosition.x = work->position.x;
        lbl_8030A794.targetPosition.y = work->position.y;
        lbl_8030A794.targetPosition.z = work->position.z;
        lbl_8030A794.targetAngles.x = work->angles.x;
        lbl_8030A794.targetAngles.y = work->angles.y;
        lbl_8030A794.targetAngles.z = work->angles.z;
        work->previousPosition.x = previousPosition.x;
        work->previousPosition.y = previousPosition.y;
        work->previousPosition.z = previousPosition.z;
    } else {
        work->previousPosition.x = work->position.x;
        work->previousPosition.y = work->position.y;
        work->previousPosition.z = work->position.z;
        work->velocity.y = 0.0f;
        work->forwardSpeed = 0.0f;
    }
    if (fldShipExternalVelocityUpdated == 0) {
        lbl_802E1118.externalVelocity.x *= 0.9f;
        lbl_802E1118.externalVelocity.y *= 0.9f;
        lbl_802E1118.externalVelocity.z *= 0.9f;
    }
    fldShipExternalVelocityUpdated = 0;
}

void fldShipUpdateScriptedTask(UnkTask *task)
{
    s32 heading;
    fldShipWork *work = task->unk24;
    fldFlightHudSetAltitudeTarget(work->position.y);
    fldFlightHudSetCompassSteeringTarget(work->angularVelocity.y);
    fldFlightHudSetCompassHeadingTarget(work->angles.y);
    lbl_80347408 = 1;
    lbl_803473EC = 1;
    if (scptTskUpdateActor(work) == 0) {
        heading = work->angles.y;
        fldPlayerApplyPlacementRequest(work);
        if (heading != work->angles.y) fldFlightHudSetCompassHeading(work->angles.y, work->angles.y);
        fldShipDrawWithBobbing(work);
        lbl_8030A794.targetPosition.x = work->position.x;
        lbl_8030A794.targetPosition.y = work->position.y;
        lbl_8030A794.targetPosition.z = work->position.z;
        lbl_8030A794.targetAngles.x = work->angles.x;
        lbl_8030A794.targetAngles.y = work->angles.y;
        lbl_8030A794.targetAngles.z = work->angles.z;
    }
    work->previousPosition.x = work->position.x;
    work->previousPosition.y = work->position.y;
    work->previousPosition.z = work->position.z;
    work->velocity.y = 0.0f;
    work->forwardSpeed = 0.0f;
    if (fldShipExternalVelocityUpdated == 0) {
        lbl_802E1118.externalVelocity.x *= 0.9f;
        lbl_802E1118.externalVelocity.y *= 0.9f;
        lbl_802E1118.externalVelocity.z *= 0.9f;
    }
    fldShipExternalVelocityUpdated = 0;
}

/* NON_MATCHING: fldShipInit - the stat address uses a different addition order after a bounded permuter search and three compiled address-expression probes */
s32 fldShipInit(UnkTask *task)
{
    fldShipMotionState *state = &lbl_802E1118;
    fldShipWork *work = task->unk24;
    fldShipParameters *stats;
    s32 ship;
    lbl_80347444 = 0;
    if (lbl_803473A8 != 1) work->position.x = work->position.y = work->position.z = 3.4028235e38f;
    work->previousPosition.x = work->position.x;
    work->previousPosition.y = work->position.y;
    work->previousPosition.z = work->position.z;
    ship = lbl_80310A1C.shipIndex;
    if ((u32)ship >= 17) {
        debugPrintf((char *)fldShipMissingShipFormat, ship);
        return 0;
    }
    stats = &state->shipParameters[ship];
    if (lbl_803473B8 != 0) {
        work->position.x = lbl_8030A2E8.x;
        work->position.y = lbl_8030A2E8.y;
        work->position.z = lbl_8030A2E8.z;
        lbl_803473B8 = 0;
    }
    work->angles.x = work->angles.z = 0;
    work->angles.y = lbl_8030A794.targetAngles.y;
    cameraCreateTask();
    fldFlightHudCreateForFieldMode((stats->traversalFlags >> 4) & 1);
    work->surfaceContact = collisionContactCreate(0xFFFF, 0xFFFF, 4);
    memCopy(lbl_8030A35C, state->probeData, 0x24);
    work->boxCollider = colliderCreateBox(state->boxVertices);
    work->boxCollider->body.object.mask = 0x8000;
    work->boxCollider->body.object.id = 0x2F;
    work->boxCollider->body.object.context = work->resource->actorId;
    work->boxCollider->position->x = work->position.x;
    work->boxCollider->position->y = work->position.y;
    work->boxCollider->position->z = work->position.z;
    work->boxCollider->angles->x = work->angles.x;
    work->boxCollider->angles->y = work->angles.y;
    work->boxCollider->angles->z = work->angles.z;
    colliderUpdateWorldShapes(work->boxCollider);
    fldPlayerApplyPlacementRequest(work);
    lbl_80347448 = 1;
    lbl_8034740C = 0;
    lbl_8034740E = 0;
    work->pivotOffset.x = work->pivotOffset.y = work->pivotOffset.z = 0.0f;
    work->pivotAngles.x = work->pivotAngles.y = work->pivotAngles.z = 0;
    work->velocity.x = work->velocity.y = work->velocity.z = work->forwardSpeed = 0.0f;
    work->angularVelocity.x = work->angularVelocity.y = work->angularVelocity.z = 0;
    fldShipSurfaceDriftNormal.fields.vector.x = fldShipSurfaceDriftNormal.fields.vector.y = fldShipSurfaceDriftNormal.fields.vector.z = 0.0f;
    fldShipSurfaceEdgeDistance = -1.0f;
    fldShipInitModelParts(work);
    if (work->parts == 0) debugPrintf((char *)fldShipMissingModelMessage);
    work->movementSound = 0;
    lbl_80346D94 = 0;
    work->state = 0;
    lbl_8030A3C8.wallObjectId = -1;
    work->unk1C4 = fn_801E1C7C(0x18);
    work->fogEnabled = 1;
    work->unkC = -1000.0f;
    work->unk10 = -1200.0f;
    scptTskInit(task);
    scptTskSetActorCallback(work, 0, (void *)fldShipIdleActorCallback);
    scptTskSetActorCallback(work, 13, (void *)fldShipRestoreBobPhase);
    return 1;
}

void fldShip(UnkTask *task)
{
    fldShipWork *work = task->unk24;
    lbl_80347454 = task;
    lbl_80347450 = work;
    switch (task->unk19[0]) {
    case 0: case 254:
        fldShipInit(task);
        lbl_80347408 = 1;
        lbl_803473EC = 1;
        task->unk19[0] = 1;
        task->unk20 = -15000.0f;
        break;
    case 1:
        lbl_80347408 = 1;
        lbl_803473EC = 1;
        if (scptTskUpdateActor(work) == 0) fldPlayerApplyPlacementRequest(work);
        if (work->position.x != 3.4028235e38f && work->position.y != 3.4028235e38f && work->position.z != 3.4028235e38f) {
            lbl_803473A8 = 1;
            work->previousPosition.x = work->position.x;
            work->previousPosition.y = work->position.y;
            work->previousPosition.z = work->position.z;
            if (!(lbl_80310B3C.interactionFlags & 0x20000)) {
                fldFlightHudSetAltitudeHidden(0);
                fldFlightHudSetAltitudeMode(0);
                fldFlightHudSetCompassHidden(0);
                fldFlightHudSetCompassMode(2);
            }
            fldFlightHudSetAltitude(work->position.y, work->position.y);
            fldFlightHudSetCompassSteering(0, 0);
            fldFlightHudSetCompassHeading(work->angles.y, work->angles.y);
            task->unk19[0] = 2;
        }
        break;
    case 2:
        if (lbl_80310B3C.interactionFlags & 0x10000) task->unk19[0] = 3;
        fldShipUpdateScriptedTask(task);
        work->drawMode |= 0x1000;
        break;
    case 3:
        fldShipUpdateControlledTask(task);
        break;
    case 255:
        work = task->unk24;
        if (work->movementSound != 0) {
            sndStopHandle(work->movementSound);
            work->movementSound = 0;
        }
        scptTskReleaseActor(task->unk24);
        fldFlightHudRelease();
        cameraRequestTaskStop();
        memFree(work->unk1C4);
        fldShipFreeModelParts(work);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

#pragma dont_inline reset
