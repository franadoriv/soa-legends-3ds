#ifndef GAME_CAMERA_CAMERA_GRID_NAVIGATION_H
#define GAME_CAMERA_CAMERA_GRID_NAVIGATION_H

#include "types.h"
#include "game/math/math3d.h"

/* [V] Widths and offsets checked against all four GEAE8P handlers.
 * [I] Names describe their uses here; unlisted fields remain unknown. */
typedef struct cameraGridCollider {
    u8 unk0[0x14];
    s16 flags;
} cameraGridCollider;

typedef struct cameraGridState {
    s16 cameraMode;
    s16 flags;
    s16 transitionMode;
    s16 nextTransitionMode;
    s16 viewCode;
    u8 unkA[2];
    vec3f position;          /* 0x00C */
    u8 unk18[0xC];
    vec3f target;            /* 0x024 */
    vec3f offset;            /* 0x030 */
    s32 previousYaw;                 /* 0x03C */
    vecAngles3 angles;        /* 0x040 */
    vec3f eye;               /* 0x04C */
    u8 unk58[0xC];
    vec3f savedEye;          /* 0x064 */
    vecAngles3 currentAngles; /* 0x070 */
    u8 unk7C[0x50];
    f32 distance;                    /* 0x0CC */
    u8 unkD0[0x16];
    s16 gridIndex;                   /* 0x0E6 */
    u8 unkE8[0x20];
    cameraGridCollider *collider;        /* 0x108 */
} cameraGridState;

typedef struct cameraGridSetup {
    s16 unk0;
    s16 parameterFlags;
    u8 unk4[0x50];
    f32 distance;                    /* 0x54 */
    u8 unk58[8];
    u16 viewCode;                        /* 0x60, low byte used as signed */
} cameraGridSetup;

typedef struct cameraGridGroundContact {
    u8 unk0[0x24];
    u16 surfaceFlags;
} cameraGridGroundContact;

typedef struct cameraGridActor {
    u8 unk0[0x38];
    vec3f position;
    u8 unk44[0xA0];
    void *model;                     /* 0x0E4 */
    u8 unkE8[0xA0];
    u32 flags;                       /* 0x188 */
    u8 unk18C[0x24];
    void *unk1B0;
    u8 unk1B4[4];
    cameraGridGroundContact *groundContact;      /* 0x1B8 */
    u8 unk1BC[0x48];
    s16 uvScrollKind;                 /* 0x204 */
    s16 uvScrollU;
    s16 uvScrollV;
} cameraGridActor;

typedef struct actorUvScrollRequest {
    s16 scrollU;
    s16 scrollV;
} actorUvScrollRequest;

typedef struct cameraGridAngleOffset {
    s32 pitch;
    s32 yaw;
} cameraGridAngleOffset;

/* [V] C8 is read with lfs, not lfd: its first word is float 15.0.
 * Its complete eight-byte object is double 16777216.0 on big-endian GEAE8P. */
typedef union F64SinglesLiteral {
    f64 value;
    struct {
        f32 first;
        f32 second;
    } singles;
} F64SinglesLiteral;

s32 cameraStepGridViewIndex(s32 gridIndex, u32 buttons);
void cameraUpdateGridViewMode(cameraGridState *camera);
void cameraInitGridViewMode(cameraGridState *camera, cameraGridSetup *setup);
void actorSetUvScroll(cameraGridActor *actor, actorUvScrollRequest *request);

#endif
