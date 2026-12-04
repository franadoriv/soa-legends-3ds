#include "game/battle/b_camera_control.h"
#include "game/controller.h"
#include "game/system/pad_button_repeat.h"

/* [V] Partial unit: 16 exact functions and 13 marked functional definitions.
 * The C-link probe fails the original DOL hash. The .sdata2 bytes are exact;
 * switch destinations and instruction layout still differ. The emitted .sbss
 * alignment is 8 rather than the reference split's 4. Keep assembly fallback. */

/* [V] The two words are private to this unit. MWCC emits tentative definitions
 * in reverse order. Float literals and switch statements own the constant pool
 * and dispatch tables; no strings or detached engine storage are defined here. */
s32 bCameraResetChordLatched;
f32 bCameraInitialOrbitYawDegrees;

typedef struct bCameraGlobalsView {
    u8 unk0[0x40];
    void *overrideCamera;
    u8 unk44[4];
    u32 flags;
    bCameraVector position, target;
    bCameraAngles angles;
    bCameraVector positionOffset, rotationOffsetDegrees;
    u8 unk88[0x38];
    bCameraVector cachedOrbitTarget;
    u8 unkCC[0x44];
    f32 cachedOrbitRadius;
    u8 unk114[0x4C];
    f32 cachedOrbitYawDegrees;
    u8 unk164[0x36];
    s16 cachedFramingMode;
    u8 unk19C[0x68];
    s8 modeHistory[10];
    u8 unk20E[2];
    u32 flagHistory[10];
    u8 actorHistory[10];
} bCameraGlobalsView;

typedef struct bCameraBattleControlView {
    u8 unk0[0x6C];
    u32 flags;
    u8 unk70[0x120];
    void *unk190;
} bCameraBattleControlView;

/* [V] Controller offsets +0x10/+0x12/+0x18/+0x1A are additionally used here.
 * The view supplements the shared header without changing its owned layout. */
typedef struct bCameraInputView {
    u32 buttons;
    u8 unk4[0xC];
    u16 rightTrigger, leftTrigger;
    u8 unk14[4];
    s16 substickX, substickY;
} bCameraInputView;

extern UnkTask *lbl_80309E24[14];
extern bCameraGlobalsView lbl_80309EC8;
extern bCameraBattleControlView lbl_8030A10C;
__declspec(section ".data") extern u16 lbl_80309E5C;
extern s32 lbl_80347324, lbl_8034733C, lbl_8034737C;
extern u32 lbl_80347394, lbl_8034757C;
extern u8 lbl_80347334;

extern UnkTask *bActorFindTaskById(s8);
extern UnkTask *bActorGetTaskByIdOrDefault(s32);
extern void vecCopy(const bCameraVector *, bCameraVector *);
extern void vecAddAssign(const bCameraVector *, bCameraVector *);
extern void vecDisplacement(const bCameraVector *, const bCameraVector *, bCameraVector *);
extern f32 vecDistance3D(const bCameraVector *, const bCameraVector *);
extern void vecAnglesFromPoints(bCameraAngles *, const bCameraVector *, const bCameraVector *);
extern void copyAngles(const bCameraAngles *, bCameraAngles *);
extern void vecBetweenPoints(const bCameraVector *, const bCameraVector *, bCameraVector *);
extern f32 angleToDegrees(s32);
extern void vecCalcRotatedOffset(bCameraVector *, s32, f32, f32, f32);
extern f32 fn_8028FEA4(bCameraVector *, bCameraVector *, bCameraVector *);
extern s32 rand(void);
extern void *memset(void *, s32, u32);
extern s8 bActorModelFileNameToPartyIndex(const char *);
extern void bCameraSetSlot(s32, s32);
extern void bActorSetPartyBusyMask(void);
extern void bActorClearPartyBusyMask(void);
extern void bActorHideAllStatusPanels(void);
extern s32 bActorHasPeriodicStatuses(s32);
extern s32 bActorHasRemovedStatuses(s32);
extern void bActorSnapshotStatusFlags(void);
extern void bSoundQueueAlternatingStvBank(void);
extern void bActorStatusEffectsTask(UnkTask *);
extern u8 *bEffectCreateCountedTask(UnkTaskCallback);
extern void memAllocFilled(void *, s32, s32);
extern void angleChooseRandomOrbitDegrees(f32 *);
extern s32 bStatusPanelExists(s32);
extern void bStatusPanelHide(s32);
extern void bActionGetRequestedActorPair(s16 *, s16 *);
extern s32 battleIsSlotActive(s32);
extern s32 bActorTestStatusFlags(s32, u32);
extern s32 bCameraSampleCharacterOrbit(s32, bCameraVector *, bCameraVector *, f32);
extern void bActorSetStatusPanelDisplayMode(s32, s32);
extern void bActorSetStatusPanelVisibility(s32, s32);
extern void bActorCheckInputModelNodeHide(s32);
extern s16 bActionGetActiveActorPair(s16 *, s16 *);
extern void *bActionClassifySharedMotion(s32, s32);
extern void bCameraStartActionShot(s32, s32);
extern s16 bStdCountActionCommandEntries(void *, s32, s32, s32, s32);
extern void bActorRefreshChangedStatusIcons(void);
extern s32 bAreAllMldFileIdsReleased(void);
extern u8 bActorPickRandomPartyMember(s32);
extern void bTryCleanupReleasedMldResources(void);
extern void bActorStartPartyResultActions(s32);
extern void memFree(void *);
extern s32 bActorIsTaskRegistered(s8);
extern void fn_80290EA8(s32);
extern void fn_80290E98(u32);
extern s32 bFindNextEligibleQueuedActor(void);
extern void bCameraGetActorRadialView(bCameraVector *, bCameraVector *, UnkTask *, f32);
extern s32 bIsPresentationWorkIdle(void);

#define ACTOR_WORK(task) ((bCameraActorWorkView *)(task)->unk24)
#define ACTOR(task) (ACTOR_WORK(task)->actor)

/* [V] Repeated inline bodies retain their original call sites and loop limits. */
#define RESET_ACTORS(includeHiddenActors) do { \
    s8 i = 0; \
    register UnkTask **entry = lbl_80309E24; \
    for (; i < 14; entry++, i++) { \
        if (*entry != 0) { \
            bCameraActorView *actor = ACTOR(*entry); \
            if ((includeHiddenActors) || !(actor->runtimeFlags & 0x80000000)) { \
                actor->alphaDelta = 0.0f; \
                actor->unk1EC |= 0x20000000; \
            } \
        } \
    } \
} while (0)

#define COPY_CAMERA(work) do { \
    vecCopy(&lbl_80309EC8.position, &(work)->position); \
    vecCopy(&lbl_80309EC8.target, &(work)->target); \
    copyAngles(&lbl_80309EC8.angles, &(work)->angles); \
} while (0)

#define STORE_CAMERA(work, state) do { \
    f32 angle = (state)->orbitYawDegrees; \
    lbl_80309EC8.cachedFramingMode = 11; \
    lbl_80309EC8.cachedOrbitRadius = (state)->radiusOrSpeed; \
    vecCopy(&(work)->target, &lbl_80309EC8.cachedOrbitTarget); \
    lbl_80309EC8.cachedOrbitYawDegrees = angle; \
} while (0)

#define ORBIT(pos, target, angles, height, yaw) do { \
    f32 radialHeight = (height); \
    vecCalcRotatedOffset((pos), 0, 0.0f, (yaw), radialHeight); \
    (pos)->x += (target)->x; \
    (pos)->z += (target)->z; \
    (pos)->y = radialHeight; \
    vecAnglesFromPoints((angles), (target), (pos)); \
} while (0)

#pragma dont_inline on
void bCameraClearActorFadeOutsideList(const s8 *retainedActorIds)
{
    s8 i;
    for (i = 0; i < 12; i++) {
        UnkTask *task = bActorFindTaskById(i);
        if (task != 0) {
            s8 j;
            bCameraActorView *actor = ACTOR(task);
            for (j = 0; j < 12; j++) {
                if (actor->slotId == retainedActorIds[j]) {
                    break;
                }
            }
            if (j == 12) {
                actor->alphaDelta = 0.0f;
            }
        }
    }
}

/* NON_MATCHING: bCameraUpdateActorProximityFade - A three-minute permuter search and three manual attempts align loop and floating registers; an extra array-pointer copy remains. Both clamps and conditional stores follow the reference. */
void bCameraUpdateActorProximityFade(s8 excludedActorId, s8 otherExcludedActorId, s8 fadeMode)
{
    bCameraVector eyePosition;
    f32 previousAlphaDelta;
    UnkTask **entry;
    s32 fadeModeValue;
    s8 i;
    vecCopy(&lbl_80309EC8.position, &eyePosition);
    fadeModeValue = fadeMode;
    for (entry = lbl_80309E24, i = 0; i < 13; entry++, i++) {
        if (*entry != 0) {
            bCameraActorWorkView *work = ACTOR_WORK(*entry);
            bCameraActorView *actor = work->actor;
            if (!(actor->runtimeFlags & 0x80000000) && actor->slotId != excludedActorId && actor->slotId != otherExcludedActorId) {
                f32 distanceFromCamera, radius, falloff, negativeFalloff, alphaDelta;
                eyePosition.y = work->position.y;
                distanceFromCamera = vecDistance3D(&eyePosition, &work->position);
                radius = 7.5f;
                if (actor->motionFlags & 0x200000) {
                    radius *= 3.0f;
                } else {
                    radius *= 1.5f;
                }
                distanceFromCamera -= radius;
                if (distanceFromCamera < 0.0f) distanceFromCamera = 0.0f;
                distanceFromCamera /= 7.5f;
                falloff = 1.0f - distanceFromCamera;
                negativeFalloff = -falloff;
                if (negativeFalloff < 0.0f) {
                    f32 fadeLimit = 3.0f * negativeFalloff;
                    previousAlphaDelta = actor->alphaDelta;
                    alphaDelta = previousAlphaDelta;
                    if (alphaDelta > fadeLimit) alphaDelta = fadeLimit;
                    if (alphaDelta < -1.0f) alphaDelta = -1.0f;
                } else {
                    alphaDelta = 0.0f;
                }
                if (fadeModeValue != 1) {
                    actor->alphaDelta = alphaDelta;
                } else if (actor->alphaDelta > alphaDelta) {
                    actor->alphaDelta = alphaDelta;
                }
            }
        }
    }
}

void bCameraApplyActorProximityFade(s8 excludedActorId, s8 otherExcludedActorId)
{
    bCameraUpdateActorProximityFade(excludedActorId, otherExcludedActorId, 0);
}

/* NON_MATCHING: bCameraResetActorFades - Separate, combined and register-qualified loop initialization still emits an extra pointer move; the 14-slot filter and flag writes are unchanged. */
void bCameraResetActorFades(s8 includeHiddenActors)
{
    s8 i = 0;
    UnkTask **entry = lbl_80309E24;
    for (; i < 14; entry++, i++) {
        if (*entry != 0) {
            bCameraActorView *actor = ACTOR(*entry);
            if ((!(actor->runtimeFlags & 0x80000000) && includeHiddenActors == 0) || includeHiddenActors != 0) {
                actor->alphaDelta = 0.0f;
                actor->unk1EC |= 0x20000000;
            }
        }
    }
}

s32 bCameraResetActorFadeById(s16 actorId, s8 includeHiddenActors)
{
    UnkTask *task = bActorFindTaskById((s8)actorId);
    bCameraActorView *actor;
    if (task == 0) return 0;
    actor = ACTOR(task);
    if (actor->flags & 0x40000) return 0;
    if (actor->runtimeFlags & 0x80000000) {
        if (includeHiddenActors != 0) {
            actor->alphaDelta = 0.0f;
            actor->unk1EC |= 0x20000000;
            return 0;
        }
        return 0;
    }
    actor->alphaDelta = 0.0f;
    actor->unk1EC |= 0x20000000;
    return 1;
}

/* NON_MATCHING: bCameraCalcActorGroupBounds - Cached-task, extrema-order and loop-order probes retain different register allocation and branch scheduling; empty-input extrema and both position sources are preserved. */
f32 bCameraCalcActorGroupBounds(bCameraVector *center, f32 *halfWidth, f32 *halfDepth, s8 useStoredPositions)
{
    f32 minZ, maxX, minX, maxZ, height;
    register UnkTask **entry = lbl_80309E24;
    s16 i;
    maxX = -500.0f;
    minX = 500.0f;
    maxZ = maxX;
    minZ = minX;
    height = 0.0f;
    for (i = 0; i < 12; entry++, i++) {
        if (*entry != 0) {
            register UnkTask *task = *entry;
            register bCameraActorView *actor = ACTOR(task);
            bCameraVector position;
            f32 radius, edge;
            if ((actor->motionFlags & 0x100) && bActorModelFileNameToPartyIndex(ACTOR_WORK(task)->modelResource->fileName) < 0) continue;
            if (useStoredPositions == 0) vecCopy(&ACTOR_WORK(task)->position, &position);
            else vecCopy(&actor->storedPosition, &position);
            radius = actor->motionFlags & 0x200000 ? 22.5f : 7.5f;
            edge = position.x + radius;
            if (edge > maxX) maxX = edge;
            edge = position.x - radius;
            if (edge < minX) minX = edge;
            edge = position.z + radius;
            if (edge > maxZ) maxZ = edge;
            edge = position.z - radius;
            if (edge < minZ) minZ = edge;
            if (height < actor->modelHeight) height = actor->modelHeight;
        }
    }
    maxX -= minX;
    if (maxX < 0.0f) maxX = -1.0f * maxX;
    maxZ -= minZ;
    if (maxZ < 0.0f) maxZ = -1.0f * maxZ;
    maxX *= 0.5f;
    maxZ *= 0.5f;
    *halfWidth = maxX;
    *halfDepth = maxZ;
    center->x = minX + maxX;
    center->z = minZ + maxZ;
    center->y = 0.0f;
    return height;
}

/* NON_MATCHING: bCameraScoreActorSightlineClearance - Pointer and loop declaration probes leave different initialization scheduling and selector registers; inclusive height ties and the zero-sum random fallback are retained. */
f32 bCameraScoreActorSightlineClearance(bCameraVector *targetPosition, s16 excludedActorId, bCameraVector *eyePosition, s8 *tallestActorId)
{
    f32 clearanceScore = 0.0f, greatestHeight = clearanceScore;
    register UnkTask **entry = lbl_80309E24;
    s8 i;
    *tallestActorId = -1;
    for (i = 0; i < 12; entry++, i++) {
        if (*entry != 0) {
            bCameraActorWorkView *work = ACTOR_WORK(*entry);
            bCameraActorView *actor = work->actor;
            if (!(actor->runtimeFlags & 0x80000000) && actor->slotId != excludedActorId) {
                f32 distance;
                if (bCameraMeasureSightlineActorDistance(targetPosition, &work->position, &distance, eyePosition)) {
                    f32 radius = 7.5f;
                    if (actor->motionFlags & 0x200000) radius *= 3.0f;
                    distance -= radius;
                    clearanceScore += distance;
                    if (greatestHeight <= actor->modelHeight) {
                        *tallestActorId = actor->slotId;
                        greatestHeight = actor->modelHeight;
                    }
                }
            }
        }
    }
    if (clearanceScore == 0.0f) return 0.000030517578125f * (f32)rand() + 5000.0f;
    return clearanceScore;
}

s32 bCameraMeasureSightlineActorDistance(bCameraVector *targetPosition, bCameraVector *actorPosition, f32 *lineDistance, bCameraVector *eyeOverride)
{
    struct { bCameraVector lineOrigin, direction; } line;
    bCameraVector point, hit, eye, delta;
    bCameraAngles actorAngles, targetAngles;
    f32 perpendicular, actorDistance, difference;
    if (eyeOverride != 0) vecCopy(eyeOverride, &eye);
    else vecCopy(&lbl_80309EC8.position, &eye);
    eye.y = targetPosition->y;
    line.lineOrigin.x = eye.x;
    line.lineOrigin.y = eye.y;
    line.lineOrigin.z = eye.z;
    vecDisplacement(&eye, targetPosition, &delta);
    line.direction.x = delta.x;
    line.direction.y = delta.y;
    line.direction.z = delta.z;
    point.x = actorPosition->x;
    point.y = actorPosition->y;
    point.z = actorPosition->z;
    perpendicular = fn_8028FEA4(&point, &line.lineOrigin, &hit);
    actorDistance = vecDistance3D(&eye, actorPosition);
    if (actorDistance <= vecDistance3D(&eye, targetPosition)) {
        vecAnglesFromPoints(&actorAngles, actorPosition, &eye);
        vecAnglesFromPoints(&targetAngles, targetPosition, &eye);
        difference = angleToDegrees(actorAngles.yaw);
        difference -= angleToDegrees(targetAngles.yaw);
        if (difference < 0.0f) difference = -1.0f * difference;
        if (difference < 45.0f) {
            *lineDistance = perpendicular;
        } else return 0;
    } else return 0;
    return 1;
}

/* [V] The original interpolation uses absolute time / the next key's time,
 * without subtracting the preceding timestamp. Preserve that formula and the
 * original unchecked preceding-key access when the cursor is zero. */
#define ADVANCE_TRACK(track, stream, cursor, out, status) do { \
    bVectorKey *keys = (stream)->keys; \
    while ((stream)->keyCount > (track)->cursor) { \
        bVectorKey *key = &keys[(track)->cursor]; \
        if ((track)->time == (f32)key->frame) { \
            vecCopy(&key->value, &(track)->out); \
            break; \
        } \
        if ((f32)key->frame > (track)->time) { \
            f32 dx = key->value.x - key[-1].value.x; \
            f32 dy = key->value.y - key[-1].value.y; \
            f32 dz = key->value.z - key[-1].value.z; \
            (track)->out.x = key[-1].value.x + dx * (track)->time / (f32)key->frame; \
            (track)->out.y = (&keys[(track)->cursor])[-1].value.y + dy * (track)->time / (f32)keys[(track)->cursor].frame; \
            (track)->out.z = (&keys[(track)->cursor])[-1].value.z + dz * (track)->time / (f32)keys[(track)->cursor].frame; \
            break; \
        } \
        (track)->cursor++; \
        (status) = 2; \
    } \
} while (0)

s32 trackAdvanceVec3Keyframes(bVectorKeyTrack *track)
{
    s32 status = 0;
    u32 keyTime;
    bVectorKeyStream *stream;
    track->duration = track->firstSource->duration;
    track->time += track->speed;
    if (track->time >= (f32)track->duration) return 1;
    stream = track->firstSource->stream;
    {
        bVectorKey *keys = stream->keys;
        while (stream->keyCount > track->firstCursor) {
            bVectorKey *key = &keys[track->firstCursor];
            if (track->time == (f32)key->frame) {
                vecCopy(&keys[track->firstCursor].value, &track->firstValue);
                break;
            }
            if ((f32)keys[track->firstCursor].frame > track->time) {
                f32 dx = keys[track->firstCursor].value.x - (&keys[track->firstCursor])[-1].value.x;
                f32 dy = keys[track->firstCursor].value.y - (&keys[track->firstCursor])[-1].value.y;
                f32 dz = keys[track->firstCursor].value.z - (&keys[track->firstCursor])[-1].value.z;
                track->firstValue.x = (&keys[track->firstCursor])[-1].value.x + dx * track->time / (f32)keys[track->firstCursor].frame;
                track->firstValue.y = (&keys[track->firstCursor])[-1].value.y + dy * track->time / (f32)keys[track->firstCursor].frame;
                keyTime = keys[track->firstCursor].frame;
                track->firstValue.z = (&keys[track->firstCursor])[-1].value.z + dz * track->time / (f32)keyTime;
                break;
            }
            track->firstCursor++;
            status = 2;
        }
    }
    return status;
}

/* NON_MATCHING: bTrackAdvanceVec3Pair - A three-minute permuter search and three manual attempts improve stream and cached-frame allocation; key registers and interpolation load scheduling still differ. Both cursors and the shared status result follow the reference. */
s32 bTrackAdvanceVec3Pair(bVectorKeyTrack *track)
{
    s32 status = 0;
    bVectorKeyStream *streams[2];
    track->duration = track->firstSource->duration;
    track->time += track->speed;
    if (track->time >= (f32)track->duration) return 1;
    streams[1] = track->firstSource->stream;
    streams[0] = track->secondSource->stream;
    {
        bVectorKey *keys = streams[1]->keys;
        while (streams[1]->keyCount > track->firstCursor) {
            bVectorKey *key = &keys[track->firstCursor];
            u32 frame = key->frame;
            if (track->time == (f32)frame) {
                vecCopy(&key->value, &track->firstValue);
                break;
            }
            if ((f32)frame > track->time) {
                f32 x = key->value.x;
                f32 previousX = key[-1].value.x;
                f32 dx = x - previousX;
                f32 dy = key->value.y - key[-1].value.y;
                f32 dz = key->value.z - key[-1].value.z;
                track->firstValue.x = previousX + dx * track->time / (f32)frame;
                track->firstValue.y = (&keys[track->firstCursor])[-1].value.y + dy * track->time / (f32)keys[track->firstCursor].frame;
                track->firstValue.z = (&keys[track->firstCursor])[-1].value.z + dz * track->time / (f32)keys[track->firstCursor].frame;
                break;
            }
            track->firstCursor++;
            status = 2;
        }
    }
    {
        bVectorKey *keys = streams[0]->keys;
        while (streams[0]->keyCount > track->secondCursor) {
            bVectorKey *key = &keys[track->secondCursor];
            u32 frame = key->frame;
            if (track->time == (f32)frame) {
                vecCopy(&key->value, &track->secondValue);
                break;
            }
            if ((f32)frame > track->time) {
                f32 x = key->value.x;
                f32 previousX = key[-1].value.x;
                f32 dx = x - previousX;
                f32 dy = key->value.y - key[-1].value.y;
                f32 dz = key->value.z - key[-1].value.z;
                track->secondValue.x = previousX + dx * track->time / (f32)frame;
                track->secondValue.y = (&keys[track->secondCursor])[-1].value.y + dy * track->time / (f32)keys[track->secondCursor].frame;
                track->secondValue.z = (&keys[track->secondCursor])[-1].value.z + dz * track->time / (f32)keys[track->secondCursor].frame;
                break;
            }
            track->secondCursor++;
            status = 2;
        }
    }
    return status;
}

s32 bCameraCalcBoundaryFade(bCameraVector *boundaryPosition, f32 *fadeLimit, u8 axis)
{
    bCameraVector eye, cameraTarget, target;
    bCameraAngles cameraAngles;
    f32 boundaryDistance, alphaDelta;
    vecCopy(&lbl_80309EC8.position, &eye);
    copyAngles(&lbl_80309EC8.angles, &cameraAngles);
    vecCopy(&lbl_80309EC8.target, &cameraTarget);
    vecCopy(boundaryPosition, &target);
    switch (axis) {
    case 0:
        target.z = eye.z;
        if (boundaryPosition->x < 0.0f && eye.x <= boundaryPosition->x) { *fadeLimit = -1.0f; return 1; }
        if (boundaryPosition->x > 0.0f && eye.x >= boundaryPosition->x) { *fadeLimit = -1.0f; return 1; }
        break;
    case 1:
        target.x = eye.x;
        if (boundaryPosition->z < 0.0f && eye.z <= boundaryPosition->z) { *fadeLimit = -1.0f; return 1; }
        if (boundaryPosition->z > 0.0f && eye.z >= boundaryPosition->z) { *fadeLimit = -1.0f; return 1; }
        break;
    }
    target.y = eye.y;
    boundaryDistance = vecDistance3D(&eye, &target) - 7.5f;
    if (boundaryDistance < 0.0f) boundaryDistance = 0.0001f;
    boundaryDistance /= 7.5f;
    alphaDelta = 1.0f - boundaryDistance;
    alphaDelta = -alphaDelta;
    if (alphaDelta < 0.0001f) {
        *fadeLimit = 3.0f * alphaDelta;
        return 1;
    }
    return 0;
}

/* [V] These literals precede the inlined bounds helper's 2.0f in the original
 * pool. Explicit section storage prevents a duplicate automatic literal. */
__declspec(section ".sdata2") f32 bCameraAmbientOrbitPitchDegrees = 0.1f;
__declspec(section ".sdata2") f32 bCameraAmbientOrbitRadius = 110.0f;
__declspec(section ".sdata2") f32 bCameraAmbientOrbitHeight = 80.0f;

void bCameraSetNonzeroRotationOffsets(const bCameraVector *value)
{
    f32 component;
    component = value->x;
    if (component) lbl_80309EC8.rotationOffsetDegrees.x = component;
    component = value->y;
    if (component) lbl_80309EC8.rotationOffsetDegrees.y = component;
    component = value->z;
    if (component) lbl_80309EC8.rotationOffsetDegrees.z = component;
}

void bCameraSetNonzeroPositionOffsets(const bCameraVector *value)
{
    f32 component;
    component = value->x;
    if (component) lbl_80309EC8.positionOffset.x = component;
    component = value->y;
    if (component) lbl_80309EC8.positionOffset.y = component;
    component = value->z;
    if (component) lbl_80309EC8.positionOffset.z = component;
}

void bCameraGetAngles(bCameraAngles *angles) { copyAngles(&lbl_80309EC8.angles, angles); }
void bCameraGetTarget(bCameraVector *target) { vecCopy(&lbl_80309EC8.target, target); }
void bCameraGetPosition(bCameraVector *position) { vecCopy(&lbl_80309EC8.position, position); }

/* [V] This switch is also expanded in bCameraDefaultTask in the reference. */
#define GET_MODE(result) do { \
    if (lbl_80347394 != 0) { (result) = -1; } \
    else { \
        switch (lbl_8034733C) { \
        case 1: (result) = 1; break; \
        case 4: (result) = 2; break; \
        case 7: (result) = 5; break; \
        case 8: (result) = 4; break; \
        case 5: (result) = 7; break; \
        case 3: (result) = 8; break; \
        case 6: (result) = 9; break; \
        default: (result) = -1; break; \
        } \
    } \
} while (0)

s8 bCameraGetBattlePhaseMode(void)
{
    s8 result;
    GET_MODE(result);
    return result;
}

#define SET_BOUNDS(target, radius, mode) do { \
    bCameraVector center; \
    f32 depth, width; \
    bCameraCalcActorGroupBounds(&center, &width, &depth, (mode)); \
    if (width > depth) *(radius) = width; \
    else *(radius) = depth; \
    *(radius) = 2.0f * *(radius); \
    center.y = 0.0f; \
    vecCopy(&center, (target)); \
} while (0)

#define REUSE_ANGLE(work, state) do { \
    s32 reused; \
    f32 radius = (state)->radiusOrSpeed; \
    switch (lbl_80309EC8.cachedFramingMode) { \
    case 10: case 11: \
    if (lbl_80309EC8.cachedOrbitRadius == radius && \
        lbl_80309EC8.cachedOrbitTarget.x == (work)->target.x && \
        lbl_80309EC8.cachedOrbitTarget.y == (work)->target.y && \
        lbl_80309EC8.cachedOrbitTarget.z == (work)->target.z) { \
        (state)->orbitYawDegrees = lbl_80309EC8.cachedOrbitYawDegrees; \
        reused = 1; \
    } else reused = 0; \
    break; \
    default: reused = 0; break; \
    } \
    if (!reused) angleChooseRandomOrbitDegrees(&(state)->orbitYawDegrees); \
} while (0)

/* NON_MATCHING: bCameraUpdateTurnEndStatusPhase - Range-switch, early-return and inline-body probes retain camera-load and actor-loop scheduling differences; all eight states and early exits were reviewed. */
void bCameraUpdateTurnEndStatusPhase(UnkTask *task)
{
    bCameraDefaultWork *work = task->unk24;
    bCameraModeState *state = work->modeState;
    switch (state->step) {
    case 0:
        if (lbl_8030A10C.flags & 0x20000) return;
        bCameraSetSlot(2, 0);
        SET_BOUNDS(&work->target, &state->radiusOrSpeed, 0);
        REUSE_ANGLE(work, state);
        state->step = 1;
        break;
    case 1:
        bActorSetPartyBusyMask();
        bActorHideAllStatusPanels();
        if (bActorHasPeriodicStatuses(2) != 0 || bActorHasRemovedStatuses(2) != 0) state->step = 4;
        else { bActorSnapshotStatusFlags(); state->step = 6; }
        break;
    case 2: RESET_ACTORS(0); break;
    case 3: bCameraUpdateActorProximityFade(-1, -1, 0); break;
    case 4:
        if (lbl_8030A10C.flags & 0x80000000) break;
        if (lbl_8030A10C.flags & 0x200) return;
        bSoundQueueAlternatingStvBank();
        state->step = 5;
        break;
    case 5:
        if (lbl_8030A10C.flags & 0x80000000) break;
        memAllocFilled(bEffectCreateCountedTask(bActorStatusEffectsTask) + 0x24, 8, 0);
        state->step = 2;
        break;
    case 6:
        if (lbl_8030A10C.flags & 0x80000000) break;
        bSoundQueueAlternatingStvBank();
        state->step = 7;
        break;
    case 7:
        if (lbl_8030A10C.flags & 0x80000000) break;
        bActorClearPartyBusyMask();
        state->step = 3;
        break;
    }
    RESET_ACTORS(1);
    switch (state->step) {
    case 3: case 6: case 7: return;
    }
    STORE_CAMERA(work, state);
    ORBIT(&work->position, &work->target, &work->angles, state->radiusOrSpeed, state->orbitYawDegrees);
    state->orbitYawDegrees += 1.0f;
}

#define VALID_ACTOR(result, value) do { \
    s8 id = (s8)(value); \
    if (id >= 12) (result) = 0; \
    else if (battleIsSlotActive(id) == 0) (result) = 0; \
    else if (bActorTestStatusFlags(id, 0x800) != 0) (result) = 0; \
    else if (bActorTestStatusFlags(id, 0x4000) != 0) (result) = 0; \
    else if (bActorTestStatusFlags(id, 0x400) != 0) (result) = 0; \
    else (result) = 1; \
} while (0)

__declspec(section ".sdata2") f32 bCameraActorBlendFrames = 10.0f;
__declspec(section ".sdata2") f32 bCameraSubstickScale = 44.0f;

/* NON_MATCHING: bCameraUpdateRequestedActor - Scalar conversion, loop-order and inline probes retain different code from the original quantized controller loads; startup at 801DC65C-801DC688 sets zero-scale u16/s16 GQR3/GQR5, so the C casts preserve their values. */
void bCameraUpdateRequestedActor(UnkTask *task)
{
    bCameraDefaultWork *work = task->unk24;
    bCameraModeState *state = work->modeState;
    bCameraInputView *input = (bCameraInputView *)lbl_80311A60[0];
    f32 inputAngle = 0.0f;
    s16 primaryActorId, secondaryActorId;
    s32 actorValid;
    if (bStatusPanelExists(state->secondaryActorId) == 1) bStatusPanelHide(state->secondaryActorId);
    bActionGetRequestedActorPair(&primaryActorId, &secondaryActorId);
    switch (state->step) {
    case 0:
        bCameraResetChordLatched = 0;
        bActorHideAllStatusPanels();
        VALID_ACTOR(actorValid, primaryActorId);
        if (!actorValid) return;
        bCameraSetSlot(2, 0);
        /* fall through */
    case 1:
        VALID_ACTOR(actorValid, primaryActorId);
        if (!actorValid) {
            state->step = 6;
            break;
        }
        if (lbl_80347324 != 0) {
            bCameraAngles angles;
            angleChooseRandomOrbitDegrees(&state->orbitYawDegrees);
            state->heightOffset = 0.0f;
            bCameraInitialOrbitYawDegrees = state->orbitYawDegrees;
            SET_BOUNDS(&work->blendTarget, &state->radiusOrSpeed, 0);
            ORBIT(&work->blendPosition, &work->blendTarget, &angles, state->radiusOrSpeed, state->orbitYawDegrees);
            work->blendPosition.y += state->heightOffset;
            state->step = 3;
        } else {
            state->orbitYawDegrees = 0.0f;
            bCameraSampleCharacterOrbit((s8)primaryActorId, &work->blendPosition, &work->blendTarget, state->orbitYawDegrees);
            state->step = 2;
        }
        vecBetweenPoints(&work->position, &work->blendPosition, &state->eyeStep);
        vecBetweenPoints(&work->target, &work->blendTarget, &state->targetStep);
        state->eyeStep.x /= bCameraActorBlendFrames;
        state->eyeStep.y /= bCameraActorBlendFrames;
        state->eyeStep.z /= bCameraActorBlendFrames;
        state->targetStep.x /= bCameraActorBlendFrames;
        state->targetStep.y /= bCameraActorBlendFrames;
        state->targetStep.z /= bCameraActorBlendFrames;
        state->frameCounter = 10;
        /* fall through */
    case 2:
    case 3:
        RESET_ACTORS(0);
        if (state->frameCounter != 0) {
            vecAddAssign(&state->eyeStep, &work->position);
            vecAddAssign(&state->targetStep, &work->target);
            vecAnglesFromPoints(&work->angles, &work->target, &work->position);
            state->frameCounter--;
            if (padButtonRepeatStates[lbl_8034757C].pressedButtons & 0x100) {
                vecCopy(&work->blendTarget, &work->target);
                vecCopy(&work->blendPosition, &work->position);
                vecAnglesFromPoints(&work->angles, &work->target, &work->position);
                state->frameCounter = 0;
            }
            break;
        }
        switch (state->step) {
        case 3: state->step = 5; break;
        case 2: state->step = 4; break;
        }
        /* fall through */
    case 4:
    case 5:
        if (state->step == 5) {
            ORBIT(&work->position, &work->target, &work->angles, state->radiusOrSpeed, state->orbitYawDegrees);
            if (lbl_80347324 == 0) {
                state->orbitYawDegrees = 0.0f;
                state->step = 4;
            }
            bActorSetStatusPanelDisplayMode((s8)secondaryActorId, 2);
            bActorSetStatusPanelVisibility((s8)secondaryActorId, 1);
            if (bCameraResetChordLatched != 0) {
                if (input->leftTrigger == 0 && input->rightTrigger == 0) bCameraResetChordLatched = 0;
            } else if ((input->buttons & 0x40) && (input->buttons & 0x20)) {
                state->orbitYawDegrees = bCameraInitialOrbitYawDegrees;
                state->heightOffset = 0.0f;
                bCameraResetChordLatched = 1;
            } else {
                s32 stickUsed = 0;
                if (input->substickX != 0) {
                    f32 axis = (f32)input->substickX / bCameraSubstickScale;
                    state->orbitYawDegrees += -5.0f * axis;
                    stickUsed = 1;
                }
                if (input->substickY != 0) {
                    f32 step = 5.0f * ((f32)input->substickY / bCameraSubstickScale);
                    if ((f32)input->substickY < 0.0f) {
                        state->heightOffset += step;
                        if (state->heightOffset + work->position.y < 20.0f) state->heightOffset -= step;
                    } else if (state->heightOffset < 20.0f) {
                        state->heightOffset += step;
                    }
                    stickUsed = 1;
                }
                if (!stickUsed) {
                    if (input->buttons & 0x400) {
                        if (input->leftTrigger != 0) {
                            f32 step = 5.0f * ((f32)input->leftTrigger / 150.0f);
                            if (state->heightOffset < 20.0f) state->heightOffset += step;
                        } else if (input->rightTrigger != 0) {
                            f32 step = -5.0f * ((f32)input->rightTrigger / 150.0f);
                            state->heightOffset += step;
                            if (state->heightOffset + work->position.y < 20.0f) state->heightOffset -= step;
                        }
                    } else {
                        f32 step = 0.0f;
                        if (input->leftTrigger != 0) step = 5.0f * ((f32)input->leftTrigger / 150.0f);
                        else if (input->rightTrigger != 0) step = -5.0f * ((f32)input->rightTrigger / 150.0f);
                        if (step != 0.0f) state->orbitYawDegrees += step;
                    }
                }
            }
            work->position.y += state->heightOffset;
            vecAnglesFromPoints(&work->angles, &work->target, &work->position);
        } else {
            bCameraSampleCharacterOrbit((s8)primaryActorId, &work->position, &work->target, state->orbitYawDegrees);
            vecAnglesFromPoints(&work->angles, &work->target, &work->position);
            if (state->primaryActorId != primaryActorId) {
                state->orbitYawDegrees = 0.0f;
                RESET_ACTORS(0);
            }
            bCameraUpdateActorProximityFade((s8)primaryActorId, -1, 0);
            if (lbl_80347324 != 0) state->step = 1;
            if (bCameraResetChordLatched != 0) {
                if (input->leftTrigger == 0 && input->rightTrigger == 0) bCameraResetChordLatched = 0;
            } else if ((input->buttons & 0x40) && (input->buttons & 0x20)) {
                state->orbitYawDegrees = 0.0f;
                bCameraResetChordLatched = 1;
            } else {
                if (input->substickX != 0) inputAngle = -1.0f * ((f32)input->substickX / bCameraSubstickScale);
                else if (input->leftTrigger != 0) inputAngle = (f32)input->leftTrigger / 150.0f;
                else if (input->rightTrigger != 0) inputAngle = -1.0f * ((f32)input->rightTrigger / 150.0f);
                state->orbitYawDegrees += 3.0f * inputAngle;
            }
            if (state->orbitYawDegrees < 0.0f) state->orbitYawDegrees = 360.0f + state->orbitYawDegrees;
            if (state->orbitYawDegrees >= 360.0f) state->orbitYawDegrees -= 360.0f;
            bActorCheckInputModelNodeHide((s8)primaryActorId);
        }
        break;
    case 6:
        if (state->primaryActorId != primaryActorId) state->step = 1;
        break;
    }
    state->primaryActorId = primaryActorId;
    state->secondaryActorId = secondaryActorId;
}

s32 bActorHasLargeFootprint(s8 actorId)
{
    return (ACTOR(bActorGetTaskByIdOrDefault(actorId))->motionFlags >> 21) & 1;
}

/* NON_MATCHING: bCameraUpdateActiveAction - A bounded permuter search and declaration-order probes leave an extra reset-loop pointer copy; category dispatch, fallthrough and callback arguments were reviewed against the original instructions. */
void bCameraUpdateActiveAction(UnkTask *task)
{
    bCameraDefaultWork *work = task->unk24;
    bCameraModeState *state = work->modeState;
    UnkTask *actorTask;
    bCameraActorView *actor;
    s16 primaryActorId, secondaryActorId;
    s16 actorChanged = bActionGetActiveActorPair(&primaryActorId, &secondaryActorId);
    s8 actionType;
    s8 cameraCategory;
    if (primaryActorId != state->primaryActorId) {
        if (actorChanged != 0) state->step = 2;
        else state->step = 0;
    }
    actorTask = bActorGetTaskByIdOrDefault((s8)primaryActorId);
    actor = ACTOR(actorTask);
    switch (actor->actionKind) {
    case 6: actionType = 0; break;
    case 4: case 8: case 9: actionType = 2; break;
    case 5: case 10: actionType = 3; break;
    case 2: case 7: case 12: actionType = 4; break;
    case 29:
        if (bActionClassifySharedMotion(29, actor->actionSubtype) != 0) actionType = 1;
        else actionType = 5;
        break;
    default: actionType = 1; break;
    }
    if (actionType != state->actionCategory) {
        switch (actor->actionKind) {
        case 30:
            switch (actor->actionSubtype) {
            case 36: case 37:
                if (state->primaryActorId != primaryActorId) state->step = 0;
                break;
            }
            break;
        case 2: case 7: case 11:
            if (state->primaryActorId != primaryActorId) state->step = 0;
            break;
        default: state->step = 0; break;
        }
    }
    switch (state->step) {
    case 0:
        state->actionCategory = actionType;
        bActorHideAllStatusPanels();
        RESET_ACTORS(0);
        bActorSetStatusPanelDisplayMode((s8)primaryActorId, 1);
        bActorSetStatusPanelDisplayMode((s8)secondaryActorId, 1);
        if (state->primaryActorId != primaryActorId) bCameraStartActionShot((s8)primaryActorId, 1);
        state->step = 1;
        /* fall through */
    case 1:
        if (!(actor->runtimeFlags & 0x2000000)) state->step = 2;
        break;
    }
    cameraCategory = state->actionCategory;
    state->primaryActorId = primaryActorId;
    state->secondaryActorId = secondaryActorId;
    switch (cameraCategory) {
    case 0:
    case 4:
        switch (state->step) {
        case 2:
            bCameraStartActionShot((s8)primaryActorId, 0);
            state->step = 3;
            break;
        case 3: COPY_CAMERA(work); break;
        }
        break;
    case 1:
        switch (state->step) {
        case 2:
            state->step = 3;
            bActorSetStatusPanelVisibility((s8)primaryActorId, 0);
            break;
        case 3: COPY_CAMERA(work); break;
        }
        break;
    case 2:
        switch (state->step) {
        case 2:
            if (bStdCountActionCommandEntries(ACTOR_WORK(actorTask)->modelResource->commandData, 4, -1, 42, 3) == 0) bCameraStartActionShot((s8)primaryActorId, 0);
            state->step = 3;
            break;
        case 3: COPY_CAMERA(work); break;
        }
        bActorSetStatusPanelVisibility((s8)primaryActorId, 1);
        break;
    case 3:
        switch (state->step) {
        case 2:
            if (bStdCountActionCommandEntries(ACTOR_WORK(actorTask)->modelResource->commandData, 5, -1, 42, 3) == 0) bCameraStartActionShot((s8)primaryActorId, 0);
            state->step = 3;
            break;
        case 3: COPY_CAMERA(work); break;
        }
        break;
    case 5:
        switch (state->step) {
        case 2:
            if (bStdCountActionCommandEntries(ACTOR_WORK(actorTask)->modelResource->commandData, actor->actionKind, actor->actionSubtype, 46, 3) != 0) {
                state->step = 4;
                break;
            }
            state->step = 3;
            /* fall through */
        case 3: bActorSetStatusPanelVisibility((s8)primaryActorId, 0);
            /* fall through */
        case 4: COPY_CAMERA(work); break;
        }
        break;
    }
}

void bCameraPlaceElevatedOrbit(bCameraVector *position, bCameraVector *target, bCameraAngles *angles, f32 orbitDistance, f32 yaw)
{
    ORBIT(position, target, angles, orbitDistance, yaw);
}

f32 bCameraGetStoredActorGroupFraming(bCameraVector *groupCenter, f32 *orbitDistance)
{
    bCameraVector center;
    f32 halfDepth, halfWidth;
    f32 height = bCameraCalcActorGroupBounds(&center, &halfWidth, &halfDepth, 1);
    if (halfWidth > halfDepth) *orbitDistance = halfWidth;
    else *orbitDistance = halfDepth;
    *orbitDistance = 2.0f * *orbitDistance;
    center.y = 0.0f;
    vecCopy(&center, groupCenter);
    return height;
}

f32 bCameraGetActorGroupFraming(bCameraVector *groupCenter, f32 *orbitDistance)
{
    bCameraVector center;
    f32 halfDepth, halfWidth;
    f32 height = bCameraCalcActorGroupBounds(&center, &halfWidth, &halfDepth, 0);
    if (halfWidth > halfDepth) *orbitDistance = halfWidth;
    else *orbitDistance = halfDepth;
    *orbitDistance = 2.0f * *orbitDistance;
    center.y = 0.0f;
    vecCopy(&center, groupCenter);
    return height;
}

/* NON_MATCHING: bCameraDefaultTask - Temporary mode results and explicit inline-body probes retain different outer dispatch, stack layout and controller-loop allocation; initialization, all modes and teardown are implemented. */
void bCameraDefaultTask(UnkTask *task)
{
    bCameraDefaultWork *work = task->unk24;
    bCameraModeState *state = work->modeState;
    switch (task->unk19[0]) {
    case 0: {
        s8 i;
        padButtonRepeatState *input = padButtonRepeatStates;
        task->unk19[0] = 1;
        for (i = 0; i < 4; i++, input++) {
            u32 *flags = (u32 *)input->unk20;
            *flags &= ~0x80000000;
            if (i == 2) *flags |= 0x80000000;
        }
        break;
    }
    case 1:
        if (lbl_80309EC8.flags & 0x10000000) {
            state->mode = 11;
            lbl_80309EC8.flags &= ~0x10000000;
            lbl_80309EC8.flags |= 0x8000000;
        } else {
            s32 mode;
            GET_MODE(mode);
            state->mode = mode;
        }
        if (lbl_80309EC8.flags & 0x20000000) state->mode = 10;
        if (state->previousMode != state->mode) {
            bCameraUpdateModeHistory(state->mode, 1);
            state->previousMode = state->mode;
            state->step = 0;
        }
        switch (state->mode) {
        case 11: bCameraFocusNextQueuedActor(task); break;
        case 10: {
            bCameraDefaultWork *modeWork = task->unk24;
            bCameraModeState *modeState = modeWork->modeState;
            switch (modeState->step) {
            case 0:
                SET_BOUNDS(&modeWork->target, &modeState->radiusOrSpeed, 0);
                angleChooseRandomOrbitDegrees(&modeState->orbitYawDegrees);
                ORBIT(&modeWork->position, &modeWork->target, &modeWork->angles, modeState->radiusOrSpeed, modeState->orbitYawDegrees);
                bCameraSetSlot(2, 0);
                modeState->step = 1;
                break;
            case 1: bCameraUpdateActorProximityFade(-1, -1, 0); break;
            }
            STORE_CAMERA(modeWork, modeState);
            break;
        }
        case 1: bCameraUpdateRequestedActor(task); break;
        case 8:
            state->primaryActorId = -1;
            bActorHideAllStatusPanels();
            bCameraUpdateGroupFraming(task);
            RESET_ACTORS(0);
            bCameraUpdateActorProximityFade(-1, -1, 0);
            break;
        case 7:
            if (!(lbl_80309EC8.flags & 0x8000000)) { COPY_CAMERA(work); }
            RESET_ACTORS(0);
            bCameraUpdateActorProximityFade(-1, -1, 1);
            bActorRefreshChangedStatusIcons();
            break;
        case 2:
            bCameraUpdateActiveAction(task);
            if (lbl_80309EC8.overrideCamera == 0) bCameraUpdateActorProximityFade(-1, -1, 0);
            break;
        case 5: {
            bCameraModeState *modeState;
            bActorHideAllStatusPanels();
            modeState = ((bCameraDefaultWork *)task->unk24)->modeState;
            switch (modeState->step) {
            case 0:
                if (bAreAllMldFileIdsReleased() == 0) break;
                modeState->step = 1;
                /* fall through */
            case 1:
                modeState->resultActorId = bActorPickRandomPartyMember(1);
                bTryCleanupReleasedMldResources();
                bActorStartPartyResultActions((u8)modeState->resultActorId);
                modeState->step = 2;
                RESET_ACTORS(1);
                /* fall through */
            case 2: bCameraUpdateActorProximityFade(modeState->resultActorId, -1, 1); break;
            }
            COPY_CAMERA(work);
            break;
        }
        case 4: {
            bCameraModeState *modeState = ((bCameraDefaultWork *)task->unk24)->modeState;
            if (modeState->step == 0) { bActorHideAllStatusPanels(); modeState->step = 1; }
            bCameraUpdateActorProximityFade(-1, -1, 0);
            break;
        }
        case 9: bCameraUpdateTurnEndStatusPhase(task); break;
        default:
            if (lbl_8034737C == 5) {
                COPY_CAMERA(work);
                bCameraUpdateActorProximityFade(-1, -1, 0);
                bActorHideAllStatusPanels();
            } else bCameraUpdateAmbientOrbit(task);
            break;
        }
        if (work->flags & 0x20000000) task->unk19[0] = 2;
        break;
    case 2:
        memFree(state);
        task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: bCameraUpdateModeHistory - Signed/unsigned argument and comparison probes leave lbz r0 followed by extsb r3,r0 instead of reusing r3; the ten-entry shift and previous-entry flag logic match structurally. */
void bCameraUpdateModeHistory(s8 mode, s8 record)
{
    s8 i, historyIndex;
    if (record != 0) {
        for (i = 0; i < 10; i++) {
            if (lbl_80309EC8.modeHistory[i] == 0) { historyIndex = i; break; }
        }
        if (i == 10) {
            for (i = 0; i < 9; i++) {
                lbl_80309EC8.modeHistory[i] = lbl_80309EC8.modeHistory[i + 1];
                lbl_80309EC8.flagHistory[i] = lbl_80309EC8.flagHistory[i + 1];
                lbl_80309EC8.actorHistory[i] = lbl_80309EC8.actorHistory[i + 1];
            }
            historyIndex = i;
        }
        lbl_80309EC8.modeHistory[historyIndex] = mode;
        lbl_80309EC8.flagHistory[historyIndex] = lbl_80309EC8.flags;
        lbl_80309EC8.actorHistory[historyIndex] = lbl_80347334;
        if (historyIndex != 0 && mode == 7) {
            if (battleIsSlotActive(lbl_80309EC8.actorHistory[historyIndex]) == 0 ||
                bActorIsTaskRegistered(lbl_80309EC8.actorHistory[historyIndex]) == 0) {
                if (lbl_80309EC8.modeHistory[historyIndex - 1] == 8 &&
                    (lbl_80309EC8.flagHistory[historyIndex - 1] & 0x8000000)) {
                    lbl_80309EC8.flags |= 0x8000000;
                    lbl_80309EC8.flagHistory[historyIndex] |= 0x4000000;
                }
            }
        }
    } else {
        fn_80290EA8(8);
        for (i = 0; i < 10; i++) {
            if (lbl_80309EC8.modeHistory[i] > 11 || lbl_80309EC8.modeHistory[i] < 0) lbl_80309EC8.modeHistory[i] = 12;
            switch ((u8)lbl_80309EC8.modeHistory[i]) {
            case 11: fn_80290E98(0x8080FFFF); break;
            default:
                if (lbl_80309EC8.flagHistory[i] & 0x4000000) fn_80290E98(0xFF80FFFF);
                else fn_80290E98(0xFFFFFFFF);
                break;
            }
        }
    }
}

__declspec(section ".sdata2") f32 bCameraAmbientTargetHeightOffset = 60.0f;

/* NON_MATCHING: bCameraUpdateAmbientOrbit - Cached float operands improve strict matching after a bounded permuter run and three manual probes; FP register allocation and counter-load scheduling still differ. */
void bCameraUpdateAmbientOrbit(UnkTask *task)
{
    bCameraDefaultWork *work = task->unk24;
    bCameraModeState *state = work->modeState;
    f32 targetHeight, maxRadius;
    if (state->step != 0) {
        if (lbl_80309EC8.flags & 0x80000000) {
            lbl_80309EC8.flags &= ~0x80000000;
            state->step = 6;
        }
        if (lbl_80309EC8.flags & 0x40000000) state->step = 7;
    }
    switch (state->step) {
    case 0:
        switch (lbl_80309E5C) {
        default:
            if (rand() % 2 != 0) state->step = 1;
            else state->step = 3;
            break;
        case 1: case 3: state->step = 1; break;
        case 2: state->step = 3; break;
        }
        if (lbl_8030A10C.unk190 != 0) state->radiusOrSpeed = 1.25f;
        else state->radiusOrSpeed = 1.0f;
        break;
    case 1:
        vecCalcRotatedOffset(&work->position, 0, bCameraAmbientOrbitPitchDegrees, state->orbitYawDegrees, bCameraAmbientOrbitRadius);
        work->position.y = bCameraAmbientOrbitHeight;
        targetHeight = bCameraAmbientTargetHeightOffset;
        work->target.x = 0.0f;
        work->target.y = targetHeight + work->position.y;
        work->target.z = 0.0f;
        state->step = 2;
        state->orbitFlags = 0;
        if (rand() % 2 != 0) state->orbitFlags |= 1;
        break;
    case 2:
        if (state->orbitFlags & 1) state->orbitYawDegrees += 1.5f * state->radiusOrSpeed;
        else state->orbitYawDegrees -= 1.5f * state->radiusOrSpeed;
        vecCalcRotatedOffset(&work->position, 0, bCameraAmbientOrbitPitchDegrees, state->orbitYawDegrees, bCameraAmbientOrbitRadius);
        work->position.y = bCameraAmbientOrbitHeight;
        work->target.y -= state->radiusOrSpeed;
        if (work->target.y < 0.0f) work->target.y = 0.0f;
        break;
    case 3:
        state->frameCounter = 0;
        vecCalcRotatedOffset(&work->position, 0, bCameraAmbientOrbitPitchDegrees, state->orbitYawDegrees, (f32)state->frameCounter);
        work->position.y = bCameraAmbientOrbitHeight;
        memset(&work->target, 0, 12);
        state->step = 4;
        state->orbitFlags = 0;
        if (rand() % 2 != 0) state->orbitFlags |= 1;
        break;
    case 4:
        if (state->orbitFlags & 1) state->orbitYawDegrees += 1.5f * state->radiusOrSpeed;
        else state->orbitYawDegrees -= 1.5f * state->radiusOrSpeed;
        vecCalcRotatedOffset(&work->position, 0, bCameraAmbientOrbitPitchDegrees, state->orbitYawDegrees, (f32)state->frameCounter * state->radiusOrSpeed);
        work->position.y = bCameraAmbientOrbitHeight;
        maxRadius = bCameraAmbientOrbitRadius;
        state->frameCounter++;
        if ((f32)state->frameCounter * state->radiusOrSpeed > maxRadius) state->frameCounter--;
        break;
    case 7: COPY_CAMERA(work); break;
    }
    vecAnglesFromPoints(&work->angles, &work->target, &work->position);
    bActorHideAllStatusPanels();
}

void bCameraFocusNextQueuedActor(UnkTask *task)
{
    bCameraDefaultWork *work = task->unk24;
    bCameraModeState *state = work->modeState;
    switch (state->step) {
    case 0: {
        UnkTask *actorTask;
        s32 actorId = bFindNextEligibleQueuedActor();
        if (actorId < 0) actorId = 0;
        bCameraSetSlot(2, 0);
        actorTask = bActorGetTaskByIdOrDefault((s8)actorId);
        bActorHideAllStatusPanels();
        bCameraResetActorFadeById((s16)actorId, 1);
        bCameraGetActorRadialView(&work->position, &work->target, actorTask, 0.0f);
        vecAnglesFromPoints(&work->angles, &work->target, &work->position);
        state->step = 1;
        /* fall through */
    }
    case 1: bCameraUpdateActorProximityFade(-1, -1, 0); break;
    }
}

/* NON_MATCHING: bCameraUpdateGroupFraming - Range-switch, local-order and inline probes retain camera-load and reset-loop scheduling differences; state-zero early exits and the distinct state-one/state-two updates are preserved. */
void bCameraUpdateGroupFraming(UnkTask *task)
{
    bCameraDefaultWork *work = task->unk24;
    bCameraModeState *state = work->modeState;
    switch (state->step) {
    case 0:
        if (lbl_80309EC8.flags & 0x8000000) {
            lbl_80309EC8.flags &= ~0x8000000;
            state->step = 2;
            break;
        }
        if (bIsPresentationWorkIdle() != 0) {
            SET_BOUNDS(&work->target, &state->radiusOrSpeed, 0);
            REUSE_ANGLE(work, state);
            ORBIT(&work->position, &work->target, &work->angles, state->radiusOrSpeed, state->orbitYawDegrees);
            bCameraSetSlot(2, 0);
            state->step = 1;
        } else {
            COPY_CAMERA(work);
            break;
        }
        /* fall through */
    case 1:
        RESET_ACTORS(1);
        bCameraUpdateActorProximityFade(-1, -1, 0);
        STORE_CAMERA(work, state);
        break;
    case 2:
        RESET_ACTORS(1);
        bCameraUpdateActorProximityFade(-1, -1, 0);
        break;
    }
}
