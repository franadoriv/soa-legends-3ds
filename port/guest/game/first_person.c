/* First person on foot, walking (port_first_person.h).
 *
 * The game's own view through the party's eyes (cameraTryEnterFirstPerson, camera mode 12) is entered by Y and holds the
 * party still: it is for looking around and for the Moonfish. Here the same mode goes on while the party walks. The
 * game's movement is already told from where the camera looks, so the main stick needs nothing new; the C stick (or L and
 * R, as they turn the camera in third person) turns the view, and the camera is put at the party's eyes at each frame.
 *
 * The choice stays: a conversation, a ladder or a new scene takes the view away as it always did, and it comes back when
 * the party is free again, until Y is pressed. Where the game allows no first person (cameraTryEnterFirstPerson: scenes
 * with a camera of their own, scripts, cameraSetFirstPersonAllowed) there is none. On the surfaces walked at any angle
 * (the player's states 22 to 25) Y does what it did. While the game aims the view at a Moonfish the party is held as
 * before.
 *
 * The party's direction: what it walks toward (the ground's probes turn with it) and where it looks (what A reaches, the
 * minimap's arrow) are two things here. The game keeps one, so it has the first while the player's state runs and the
 * second the rest of the time. */
#include "game/camera/camera_follow.h"
#include "game/controller.h"
#include "port_first_person.h"

enum { OFF = 0, ON = 1, LEAVING = 2 }; /* lbl_80347440; -1 while a script has the party */
enum { MODE_FIRST_PERSON = 0xC };
enum {
    SETTLED = 4,      /* frames the party is free before the view comes back by itself */
    TURN = 1000,      /* the turn of a frame with the stick pushed fully (65536 a round, 30 frames a second) */
    LOOK = 640,       /* the same, up and down */
    MOST_LOOK = 0x3800 /* nearly straight up or down */
};

extern s32 lbl_80347440, lbl_80347444; /* the first person's phase; the player held */
extern s32 lbl_80346E80;               /* no Y: fldPlayerSetFirstPersonToggleLock */
extern s32 lbl_80347504;

static s32 wanted;           /* the player chose it and has not left it */
static s32 walking;          /* the camera's first person is this one */
static s32 held;             /* the party held by the aim at a Moonfish */
static s32 settled, begins;  /* frames free; none seen in this scene yet */
static s32 bodyYaw, viewYaw; /* the two directions */
static s32 eyeKnown;
static f32 eyeY, turnRate, lookRate;

int portFirstPersonWalks(void) { return walking && lbl_80347440 == ON && !held; }
int portFirstPersonWalked(void) { return walking; }

void portFirstPersonSceneBegins(void)
{
    walking = held = settled = 0;
    begins = 1;
}

static void letGo(void)
{
    if (held) lbl_80347444 = 0;
    held = 0;
}

/* fldPlayerUpdate's button: `pressed` Y, `state` the player's, `yaw` its direction. 0 when the game's own way is to
 * follow. */
int portFirstPersonButton(int pressed, int state, int yaw)
{
    s32 upright = state >= 1 && state <= 4, aimed = lbl_80346E80 != 0 || lbl_80346C38 == -1;

    if (lbl_80347440 == OFF) {
        letGo();
        walking = 0;
        if (!port_first_person()) wanted = 0;
        if (!port_first_person() || !upright) {
            settled = 0;
            return 0;
        }
        if (lbl_80347444 != 0 || lbl_80347504 == 1 || (lbl_80310B3C.flags & 0x80000000)) {
            settled = 0;
            return 1;
        }
        settled++;
        if (aimed || !(pressed || (wanted && settled > SETTLED))) return 1;
        if (cameraTryEnterFirstPerson() != 1) return 1;
        if (!pressed && begins) lbl_802E0084.flags |= 1; /* a new scene: there at once */
        begins = 0;
        wanted = walking = 1;
        lbl_80347440 = ON;
        bodyYaw = viewYaw = yaw;
        eyeKnown = 0;
        turnRate = lookRate = 0.0f;
        return 1;
    }
    if (!walking) return 0;
    if (lbl_80347440 == ON) {
        if (aimed && !held && lbl_80347444 == 0) held = lbl_80347444 = 1;
        else if (!aimed) letGo();
        if ((pressed && !aimed) || !upright || !port_first_person()) {
            if (pressed && !aimed) wanted = 0;
            letGo();
            cameraTryExitFirstPerson();
            lbl_80347440 = LEAVING;
        } else if (lbl_80302F18.mode != MODE_FIRST_PERSON && lbl_802E0084.mode < 0) {
            letGo(); /* the place walked into has a camera of its own */
            lbl_80347440 = LEAVING;
        }
    }
    return 1;
}

/* Around the player's state: the direction it walks in, then the one it looks in. */
void portFirstPersonBefore(int *yaw)
{
    if (!walking || lbl_80347440 != ON) return;
    if (*yaw != viewYaw) bodyYaw = *yaw; /* turned by something else */
    *yaw = bodyYaw;
}

void portFirstPersonAfter(int *yaw)
{
    if (!walking || lbl_80347440 != ON) return;
    bodyYaw = *yaw;
    *yaw = viewYaw;
}

/* A stick's push as a part of the full speed: slow near the middle, for aiming. */
static f32 eased(s32 push)
{
    f32 part = 0.01f * (f32)push;
    return part * (0.3f + 0.7f * (part < 0.0f ? -part : part));
}

static f32 approach(f32 rate, f32 target)
{
    rate += 0.4f * (target - rate);
    return target == 0.0f && rate > -8.0f && rate < 8.0f ? 0.0f : rate;
}

/* cameraUpdateFirstPersonLook's stick: 0 for the game's own (the main stick). */
int portFirstPersonTurn(CameraState *camera)
{
    const CameraInput *input = (const CameraInput *)lbl_80311A60[0];
    s32 across = port_look(0), up = port_look(1), pitch;

    if (!walking) return 0;
    if (lbl_80347440 != ON) across = up = 0;
    else if (across == 0) across = ((s32)input->left - (s32)input->right) * 100 / 255; /* +0x10 is R's, +0x12 L's */
    if (lbl_80310B3C.flags & 0x10000000) across = -across; /* as the main stick's */
    if (lbl_80310B3C.options & 8) up = -up;                /* the options' "Camera: Reverse" */
    turnRate = approach(turnRate, -(f32)TURN * eased(across));
    lookRate = approach(lookRate, (f32)LOOK * eased(up));
    camera->desiredAngles.y += (s32)turnRate;
    pitch = (s32)((u32)(camera->desiredAngles.x + (s32)lookRate + 0x8000) & 0xFFFF) - 0x8000;
    if (pitch > MOST_LOOK) pitch = MOST_LOOK;
    if (pitch < -MOST_LOOK) pitch = -MOST_LOOK;
    camera->desiredAngles.x = pitch;
    return 1;
}

/* After it: the camera at the party's eyes. Steps are taken softly; standing still, it stands still (the Moonfish asks
 * for that). */
void portFirstPersonPlace(CameraState *camera)
{
    f32 y, step;

    if (!walking) return;
    cameraGetPlayerPose(&camera->target, 0);
    y = camera->target.y + camera->up.y * camera->offset.y;
    step = y - eyeY;
    if (!eyeKnown || step > 6.0f || step < -6.0f || (step < 0.05f && step > -0.05f)) eyeY = y;
    else eyeY += 0.5f * step;
    eyeKnown = 1;
    camera->position.x = camera->target.x + camera->up.x * camera->offset.y;
    camera->position.y = eyeY;
    camera->position.z = camera->target.z + camera->up.z * camera->offset.y;
    camera->lookAt.x = camera->position.x;
    camera->lookAt.y = camera->position.y;
    camera->lookAt.z = camera->position.z;
    viewYaw = (camera->angles.y + 0x8000) & 0xFFFF;
}

/* The camera leaves first person for another mode: the one it came from, kept in `saved`, is put behind the party where
 * it stands and looks now, not where it was entered. 1 when `saved` is not to be written over. */
int portFirstPersonLeave(CameraState *camera)
{
    vec3f at, back;

    if (!walking || camera->mode != MODE_FIRST_PERSON) return 0;
    cameraGetPlayerPose(&at, 0);
    camera->saved.angles.y = camera->angles.y;
    calcForwardOffsetFromAngles(&back, &camera->saved.angles, -camera->saved.distance);
    camera->saved.target = at;
    camera->previousTarget = at;
    camera->saved.position.x = at.x + back.x;
    camera->saved.position.y = at.y + camera->saved.offset.y + back.y;
    camera->saved.position.z = at.z + back.z;
    camera->saved.displacement.x = camera->saved.position.x - at.x;
    camera->saved.displacement.y = camera->saved.position.y - at.y;
    camera->saved.displacement.z = camera->saved.position.z - at.z;
    return 1;
}

/* cameraInit with the camera's state kept from the scene before (a battle's): not in first person, whose way back it
 * would lose. The view comes back by itself. */
void portFirstPersonCameraKept(CameraState *camera)
{
    if (camera->mode != MODE_FIRST_PERSON || camera->saved.mode <= 0) return;
    walking = 1;
    portFirstPersonLeave(camera);
    walking = 0;
    cameraRestoreSavedState(camera);
    camera->flags |= 1;
    cameraModeInitializers[camera->mode](camera, &lbl_802E0084);
}
