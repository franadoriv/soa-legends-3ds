/* The end of a match's battle: the ship that lost burns and falls out of the sky while the other sails on. The story's
 * scripts end their battles with pieces of the ships they were written for; a match may have any two, so its end is made
 * here from what every ship has: its place, the battle's explosions and the camera. */
#include "naval.h"
#include "game/camera/camera_request.h"
#include "game/model/mld_group.h"

extern cameraRequestParams lbl_802F92F0; /* a held view's: before every other camera */

extern s32 cameraSubmitRequest(cameraVec3 *, void *, cameraRequestParams *);
extern UnkTask *effCopyTask(u16, u16);
extern s32 sbAllocateEffectIdRange(void);
extern s32 scptRequestTaskOn(u32);
extern void sbHudResultsSetHidden(s8), sbStatusPanelHide(s16), sbDisableCameraMotion(void), sbPauseSceneClock(void);
extern void fadeStartOut(f32), fadeStartIn(f32);
extern void mapRequestExitToTitle(void);
extern void vecCalcPitchYawBetweenPoints(f32 *target, f32 *position, s32 *angles);

enum {
    DARK = 6, LIGHT = 12, FALLS = 46, LAST = 190, /* frames */
    FIRES = 6, BLASTS = 2, /* copies of the battle's own explosions: of a hit, and the great one */
    FIRE = 30200, BLAST = 30500
};

static struct {
    s32 frame, loser; /* 0 none; the side: 0 this captain's ship */
    f32 reach, eye[3];
    s32 angles[3];
    u16 fire[FIRES + BLASTS]; /* the blasts last */
} e;

static const struct { s16 frame, fire; f32 along, up, near, size; } bursts[] = { /* of the ship's reach; near the view */
    {12, 0, 0.45f, 0.05f, 0.2f, 1.2f}, {20, 1, -0.4f, 0.0f, 0.2f, 1.5f}, {28, 2, 0.1f, 0.12f, 0.2f, 1.3f},
    {36, 3, 0.7f, 0.05f, 0.15f, 1.6f}, {44, FIRES, 0.0f, 0.05f, 0.0f, 1.0f}, {58, 4, -0.6f, 0.1f, 0.2f, 1.8f},
    {66, 5, 0.3f, 0.1f, 0.2f, 1.6f}, {74, 0, -0.1f, 0.15f, 0.2f, 2.0f}, {84, 1, 0.6f, 0.1f, 0.15f, 1.8f},
    {94, 2, -0.5f, 0.1f, 0.2f, 2.0f}, {104, FIRES + 1, 0.2f, 0.0f, 0.0f, 1.3f}, {118, 3, -0.3f, 0.1f, 0.2f, 2.2f},
    {126, 4, 0.4f, 0.1f, 0.2f, 2.2f}, {136, FIRES, -0.2f, 0.0f, 0.0f, 1.6f},
};

#define BLAST_REACH 16.0f /* the reach of a ship these explosions suit as they are */

static f32 fallen(s32 frame)
{
    f32 since = frame > FALLS ? (f32)(frame - FALLS) : 0.0f;
    return since * since * e.reach * 0.00022f;
}

/* sb_ship00, once a frame for each ship, with the place its course gives it. */
void navalPoseShip(int side, float *at, int *angles)
{
    s32 frame = e.frame - DARK;

    if (frame < 0) return;
    if (side == e.loser) {
        f32 down = fallen(frame);
        s32 since = frame > FALLS ? frame - FALLS : 0;
        at[0] = (f32)frame * e.reach * 0.002f;
        at[1] = -down;
        at[2] = 0.0f;
        angles[0] = since * 40;
        angles[1] = 0x4000;
        angles[2] = since * 70;
    } else {
        at[0] = e.reach * (-5.2f + (f32)frame * 0.022f);
        at[1] = e.reach * 0.8f;
        at[2] = -e.reach * 6.0f;
        angles[0] = 0;
        angles[1] = 0x4000;
        angles[2] = 0;
    }
}

static void fires(s32 frame)
{
    u32 i;

    for (i = 0; i < sizeof bursts / sizeof bursts[0]; i++) {
        UnkTask *task;
        mldActorWork *work;
        f32 at[3];
        s32 angles[3];
        u16 id = e.fire[bursts[i].fire];
        if (bursts[i].frame != frame || id == 0) continue;
        task = mldLookupTaskById(id);
        if (task == 0) continue;
        navalPoseShip(e.loser, at, angles);
        work = task->unk24;
        work->position.x = at[0] + bursts[i].along * e.reach; /* the hull lies along x here */
        work->position.y = at[1] + bursts[i].up * e.reach;
        work->position.z = at[2] + bursts[i].near * e.reach;
        work->scale.x = work->scale.y = work->scale.z = bursts[i].size * e.reach / BLAST_REACH;
        scptRequestTaskOn(id);
    }
}

static void look(s32 frame)
{
    f32 target[3];

    e.eye[0] = e.reach * (1.5f - (f32)frame * 0.0022f);
    e.eye[1] = e.reach * 0.45f;
    e.eye[2] = e.reach * 2.5f;
    target[0] = e.reach * 0.1f;
    target[1] = -fallen(frame) * 0.45f;
    target[2] = 0.0f;
    vecCalcPitchYawBetweenPoints(target, e.eye, e.angles);
    lbl_802F92F0.roll = 0;
    lbl_802F92F0.fov = 60.0f;
    cameraSubmitRequest((cameraVec3 *)e.eye, e.angles, &lbl_802F92F0);
}

/* Once a frame from the shot that sank a ship: `loser` 0 this captain's ship, 1 the other's. */
void navalSink(s32 loser)
{
    s32 i;

    if (e.frame++ == 0) {
        e.loser = loser;
        e.reach = navalShipReach(loser == 0);
        fadeStartOut((f32)(DARK - 1));
        for (i = 0; i < FIRES + BLASTS; i++) {
            s32 source = i < FIRES ? FIRE : BLAST;
            e.fire[i] = 0;
            if (mldLookupTaskById(source) == 0) continue;
            e.fire[i] = (u16)sbAllocateEffectIdRange();
            if (effCopyTask((u16)source, e.fire[i]) == 0) e.fire[i] = 0;
        }
    }
    if (e.frame == DARK) {
        sbPauseSceneClock();
        sbDisableCameraMotion();
        sbHudResultsSetHidden(1);
        sbStatusPanelHide(0);
        sbStatusPanelHide(1);
    }
    if (e.frame < DARK) return;
    if (e.frame == DARK + 3) fadeStartIn((f32)LIGHT);
    look(e.frame - DARK);
    fires(e.frame - DARK);
    if (e.frame == LAST - 20) fadeStartOut(18.0f);
    if (e.frame == LAST) mapRequestExitToTitle();
}

s32 navalSinking(void) { return e.frame; }

void navalForgetEnding(void) { e.frame = 0; }
