/* A match's guns (docs/naval-battles.md, "The guns"). The story's gun is laid on the place where the rival is when it fires,
 * and one that cannot turn that far fires all the same, so its shell may leave the barrel sideways. In a match every gun is
 * laid on the place where its shell and the rival will meet, and only the guns that bear fire: at least the one that bears
 * best. Nothing here decides whether a shot hits. */
#include "naval.h"
#include "game/ship_battle/sb_ship_actors.h"

typedef sbActorVector Vec;
typedef struct Course { Vec position; s32 angles[3]; } Course; /* a place on a ship's course: sb_trajectory.c's Sample */
typedef struct Face { f32 up, down, one, other; } Face;
typedef struct Bounds { f32 fore, aft, right, left, middle; Face faces[4]; } Bounds; /* sb_points.c */

extern sbShipActorRoot *lbl_80346FC8[2];
extern void sbSampleShipTrackPathPose(Course *, s32 side, f64 frame), sbSampleShipTrackPose(Course *, s32 side, f32 frame);
extern void sbGetShipHitBounds(s32 side, Bounds *);
extern u8 sbGetTargetHitPoint(s32 side);
extern void sbVectorToFacingAngles(sbActorAngles *, Vec *);
extern void vecAnglesFromDirection(s32 *, Vec *);
extern void sbBuildAttachedActorMatrix(void *, sbShipActorWork *, Vec *, sbActorAngles *, void *);
extern void njUnitMatrix(void *), njTranslate(void *, f32, f32, f32), njRotateZXY(void *, s32, s32, s32);
extern void njCalcPoint(void *, Vec *, Vec *), njUnitTransPortion(void *), njGetTranslation(void *, Vec *), njSetMatrix(void *, void *);
extern f32 njScalor(Vec *);

#define DEGREES(n) ((s32)((n) * 65536 / 360))

enum {
    TO_FIRE = 68,             /* frames from the order to the volley, as the game counts them */
    HOLDS = 50,               /* frames a gun stays laid after its last shot */
    SWIVEL = DEGREES(35),     /* what a gun without a turret may turn */
    FAR_SWIVEL = DEGREES(110), /* the same, when no other gun of its battery bears better */
    PITCH = DEGREES(25),
    BEARS = DEGREES(8),       /* so far off, a shell still seems to leave by the barrel */
    TURNS = DEGREES(4),       /* the most a frame */
    NONE = 0x7FFF
};
#define SPREAD 0.55f /* of a ship's side, where the shells strike */

static struct { s32 off, holds, alone, yaw, pitch; } guns[2][100]; /* by side and number */
static s32 best[2][2];                                             /* by side and battery */

static s32 wrapped(s32 angle)
{
    angle &= 0xFFFF;
    return angle >= 0x8000 ? angle - 0x10000 : angle;
}

static s32 within(s32 value, s32 least, s32 most) { return value < least ? least : value > most ? most : value; }

/* The middle of the side of a ship that is hit, from the ship. */
static void struckSide(s32 side, Vec *at)
{
    Bounds b;
    s32 face = sbGetTargetHitPoint(side) & 3;

    sbGetShipHitBounds(side, &b);
    at->x = (b.right - b.left) * 0.5f;
    at->y = b.middle;
    at->z = (b.fore - b.aft) * 0.5f;
    if (face == 0) at->x = b.right;
    else if (face == 1) at->x = -b.left;
    else if (face == 2) at->z = b.fore;
    else at->z = -b.aft;
}

static void carried(const Course *ship, Vec *offset, Vec *out)
{
    f32 matrix[16];

    njUnitMatrix(matrix);
    njTranslate(matrix, ship->position.x, ship->position.y, ship->position.z);
    njRotateZXY(matrix, ship->angles[0], ship->angles[1], ship->angles[2]);
    njCalcPoint(matrix, offset, out);
}

/* `way` as a place whose axes are `base`'s sees it. */
static void seenFrom(f32 *base, const Vec *way, f32 *along)
{
    static const Vec axes[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    f32 turn[16];
    s32 i;

    njSetMatrix(turn, base);
    njUnitTransPortion(turn);
    for (i = 0; i < 3; i++) {
        Vec from = axes[i], axis;
        njCalcPoint(turn, &from, &axis);
        along[i] = axis.x * way->x + axis.y * way->y + axis.z * way->z;
    }
}

/* Which way a gun whose mount is `base` must turn for a shell fired `wait` frames from now (sbTama00InitFlight). */
static void sight(f32 *base, s32 side, s32 wait, s32 *yaw, s32 *pitch)
{
    f32 along[3];
    Course rival;
    Vec mount, offset, meets, way;
    sbActorAngles angles;
    s32 frames;

    njGetTranslation(base, &mount);
    sbSampleShipTrackPose(&rival, side ^ 1, (f32)wait);
    way.x = rival.position.x - mount.x;
    way.y = rival.position.y - mount.y;
    way.z = rival.position.z - mount.z;
    frames = (s32)(0.1f * njScalor(&way) + 1.0f);
    if (frames > 50) frames = 50;
    sbSampleShipTrackPathPose(&rival, side ^ 1, (f64)(wait + frames));
    struckSide(side ^ 1, &offset);
    carried(&rival, &offset, &meets);
    way.x = meets.x - mount.x;
    way.y = meets.y - mount.y;
    way.z = meets.z - mount.z;
    seenFrom(base, &way, along);
    way.x = -along[0];
    way.y = -along[1];
    way.z = -along[2];
    sbVectorToFacingAngles(&angles, &way);
    *yaw = wrapped(angles.components[1]);
    *pitch = wrapped(angles.components[0]);
}

static s32 numbered(const sbShipActorWork *work) { return work->objectId % 100; }

static s32 turned(const sbGunActorState *gun, s32 yaw, s32 alone)
{
    s32 swivel = alone ? FAR_SWIVEL : SWIVEL;

    if (!gun->aimEnabled) return within(yaw, -swivel, swivel);
    return alone ? yaw : within(yaw, gun->minAimYaw, gun->maxAimYaw);
}

/* A phase begins. */
void navalReadyGun(sbGunActorState *gun)
{
    if (gun->weaponSlot < 2) best[gun->side][gun->weaponSlot] = NONE;
}

/* Its battery is to fire: how far from the shell's way will the barrel be? */
void navalMeasureGun(sbGunActorState *gun, sbShipActorWork *work)
{
    const sbActorResource *mount = work->resource;
    f32 base[16];
    Course own;
    s32 yaw, pitch, off, i = numbered(work);

    sbSampleShipTrackPose(&own, gun->side, (f32)TO_FIRE);
    njUnitMatrix(base);
    njTranslate(base, own.position.x, own.position.y, own.position.z);
    njRotateZXY(base, own.angles[0], own.angles[1], own.angles[2]);
    njTranslate(base, mount->position.x, mount->position.y, mount->position.z);
    njRotateZXY(base, (s32)(182.04445f * mount->rotationDegrees.x), (s32)(182.04445f * mount->rotationDegrees.y),
                (s32)(182.04445f * mount->rotationDegrees.z));
    sight(base, gun->side, TO_FIRE, &yaw, &pitch);
    off = wrapped(yaw - turned(gun, yaw, 0));
    if (off < 0) off = -off;
    guns[gun->side][i].off = off;
    if (off < best[gun->side][gun->weaponSlot]) best[gun->side][gun->weaponSlot] = off;
}

/* The frame after, when all have been measured. */
s32 navalGunBears(sbGunActorState *gun, sbShipActorWork *work)
{
    s32 i = numbered(work), off = guns[gun->side][i].off;

    guns[gun->side][i].alone = off > BEARS;
    return off <= BEARS || off <= best[gun->side][gun->weaponSlot] + DEGREES(2);
}

/* Once a frame, before the gun is drawn and before its shell leaves. */
void navalTurnGun(sbGunActorState *gun, sbShipActorWork *work, s32 lays)
{
    s32 *angles = gun->aimAngles.components;
    s32 i = numbered(work), side = gun->side, yaw = 0, pitch = 0, step;
    f32 base[16];

    if (lays) {
        sbBuildAttachedActorMatrix(lbl_80346FC8[side]->worldMatrix, work, 0, 0, base);
        sight(base, side, 0, &yaw, &pitch);
        yaw = turned(gun, yaw, guns[side][i].alone);
        pitch = within(pitch, -PITCH, PITCH);
        if (guns[side][i].holds == HOLDS) { /* the ships go on while it turns */
            angles[1] = wrapped(angles[1] + wrapped(yaw - guns[side][i].yaw));
            angles[0] = wrapped(angles[0] + wrapped(pitch - guns[side][i].pitch));
        }
        guns[side][i].yaw = yaw;
        guns[side][i].pitch = pitch;
        guns[side][i].holds = HOLDS;
    } else if (guns[side][i].holds > 0) {
        guns[side][i].holds--;
        return;
    }
    step = wrapped(yaw - angles[1]);
    if (gun->aimEnabled) step = yaw - angles[1]; /* a turret goes round the way its stops allow */
    angles[1] = wrapped(angles[1] + (step > -6 && step < 6 ? step : within(step / 6, -TURNS, TURNS)));
    step = wrapped(pitch - angles[0]);
    angles[0] = wrapped(angles[0] + (step > -6 && step < 6 ? step : within(step / 6, -TURNS, TURNS)));
}

static f32 kept(f32 value, f32 middle, f32 less, f32 more)
{
    return value < middle - less * SPREAD ? middle - less * SPREAD : value > middle + more * SPREAD ? middle + more * SPREAD : value;
}

/* Two great ships side by side: a barrel cannot follow a place so near, so the shell strikes the place of that side that
 * is nearest to where the barrel looks. */
static void whereItLooks(s32 target, const Course *ship, const s32 *barrel, const f32 *start, const Vec *middle, f32 *offset, const f32 *end)
{
    f32 matrix[16], along[3], far, straight;
    Vec way, looks, ahead = {0.0f, 0.0f, 0.0f};
    s32 face = sbGetTargetHitPoint(target) & 3;
    Bounds b;

    way.x = end[0] - start[0];
    way.y = end[1] - start[1];
    way.z = end[2] - start[2];
    far = njScalor(&way);
    if (far < 1.0f) return;
    ahead.z = far;
    njUnitMatrix(matrix);
    njRotateZXY(matrix, barrel[0], barrel[1], barrel[2]);
    njCalcPoint(matrix, &ahead, &looks);
    straight = (way.x * looks.x + way.y * looks.y + way.z * looks.z) / (far * far);
    if (straight > 0.99f) return; /* 8 degrees */
    looks.x += start[0] - ship->position.x;
    looks.y += start[1] - ship->position.y;
    looks.z += start[2] - ship->position.z;
    njUnitMatrix(matrix);
    njRotateZXY(matrix, ship->angles[0], ship->angles[1], ship->angles[2]);
    seenFrom(matrix, &looks, along);
    sbGetShipHitBounds(target, &b);
    offset[1] = kept(along[1], middle->y, b.faces[face].down, b.faces[face].up);
    if (face < 2) offset[2] = kept(along[2], middle->z, b.faces[face].one, b.faces[face].other);
    else offset[0] = kept(along[0], middle->x, b.faces[face].one, b.faces[face].other);
}

/* A shell has been given its way: on the hull, not on a corner of the box around it, and pointing where it flies. */
void navalPlaceShell(s32 target, s32 frames, s32 hits, const s32 *barrel, f32 *start, f32 *offset, f32 *end, s32 *rotation)
{
    Course ship;
    Vec middle, way;

    if (hits) {
        struckSide(target, &middle);
        offset[0] = middle.x + (offset[0] - middle.x) * SPREAD;
        offset[1] = middle.y + (offset[1] - middle.y) * SPREAD;
        offset[2] = middle.z + (offset[2] - middle.z) * SPREAD;
        sbSampleShipTrackPathPose(&ship, target, (f64)frames);
        carried(&ship, (Vec *)offset, (Vec *)end);
        whereItLooks(target, &ship, barrel, start, &middle, offset, end);
        carried(&ship, (Vec *)offset, (Vec *)end);
    }
    way.x = end[0] - start[0];
    way.y = end[1] - start[1];
    way.z = end[2] - start[2];
    vecAnglesFromDirection(rotation, &way);
}
