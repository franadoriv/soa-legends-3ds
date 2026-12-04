#include "game/camera/camera_update.h"
#include "game/math/math3d.h"

extern cameraProjectionParams lbl_803118AC;
extern cameraRequestParams lbl_803118DC;
extern cameraActiveState lbl_80311970;
extern cameraRenderView lbl_803119E0;
extern f32 lbl_80347570;
extern s32 lbl_80347EA8;
extern cameraMatrix34 *lbl_80347EB0, *lbl_80347EB4;
extern const f32 lbl_8034C6C8, lbl_8034C6CC, lbl_8034C6D4;
extern const f32 lbl_8034C6E0, lbl_8034C6E4, lbl_8034C6E8, lbl_8034C6EC;
extern f64 atan2(f64, f64);
extern f64 fn_80291A5C(f64);
extern f32 njTan(s32);
extern void njUnitMatrix(cameraMatrix34 *);
extern void fn_8028BAEC(cameraRenderView *);
extern void fn_80293690(cameraRenderView *, void *, f32);
extern void njSetScreen(cameraProjectionParams *);

/* [V] Each expansion retains the per-case position and angle stores. */
#define PUBLISH_POSE() \
    x = pose.position.x; \
    y = pose.position.y; \
    z = pose.position.z; \
    lbl_80311970.pose.angles.x = pose.angles.x; \
    angles.x = pose.angles.x; \
    lbl_80311970.pose.angles.y = pose.angles.y; \
    angles.y = pose.angles.y; \
    lbl_80311970.pose.angles.z = pose.angles.z; \
    angles.z = pose.angles.z; \
    lbl_80311970.pose.position.x = pose.position.x; \
    lbl_80311970.pose.position.y = pose.position.y; \
    lbl_80311970.pose.position.z = pose.position.z

/* ORIGINAL_BUG: cameraUpdateFromMode - modes 9 and >10 publish unassigned x/y/z (f30/f29/f28) and angles (SP+8..0x10); modes 4-8/10 pass unwritten pose.angles to the camera helpers. */
/* NON_MATCHING: cameraUpdateFromMode - two source forms tried; pose publication scheduling, conversion stack slots and the shared integer-conversion literal relocation differ. */
s32 cameraUpdateFromMode(void)
{
    cameraAngles3 angles;
    cameraPose pose;
    f32 fov;
    f32 x, y, z;
    s32 settled = 1;
    s32 zoomFramesRemaining;

    switch (lbl_80311970.mode) {
    case 0:
    {
        cameraRenderView *camera;
        lbl_80347EA8 = 1;
        camera = (cameraRenderView *)lbl_80311970.target;
        lbl_80347EB4 = lbl_80347EB0;
        njUnitMatrix(0);
        fn_8028BAEC(camera);
        break;
    }
    case 1:
        fn_80293690((cameraRenderView *)lbl_80311970.target,
            lbl_80311970.targetAngles, lbl_80311970.blend);
        break;
    case 2:
        fov = lbl_803118DC.fov;
        lbl_80311970.pose.angles.x = lbl_80311970.targetAngles->x;
        angles.x = lbl_80311970.targetAngles->x;
        lbl_80311970.pose.angles.y = lbl_80311970.targetAngles->y;
        angles.y = lbl_80311970.targetAngles->y;
        lbl_80311970.pose.angles.z = lbl_80311970.targetAngles->z;
        angles.z = lbl_80311970.targetAngles->z;
        lbl_80311970.pose.position.x = lbl_80311970.target->x;
        x = lbl_80311970.pose.position.x;
        lbl_80311970.pose.position.y = lbl_80311970.target->y;
        y = lbl_80311970.pose.position.y;
        z = lbl_80311970.target->z;
        lbl_80311970.pose.position.z = z;
        if (fov != lbl_80347570) {
            lbl_80347570 = fov;
            if (fov <= lbl_8034C6E0) fov = lbl_8034C6E4;
            else if (fov >= lbl_8034C6E8) fov = lbl_8034C6EC;
            lbl_803118AC.distance = (lbl_803118AC.width * lbl_8034C6CC) /
                njTan((s32)(lbl_8034C6C8 * (fov * lbl_8034C6CC)));
            njSetScreen(&lbl_803118AC);
            lbl_803119E0.fov = (s32)(lbl_8034C6C8 * fov);
        }
        break;
    case 3:
        z = (lbl_80311970.target->z + lbl_803118DC.targetOffset.z) - lbl_80311970.pose.position.z;
        x = (lbl_80311970.target->x + lbl_803118DC.targetOffset.x) - lbl_80311970.pose.position.x;
        y = (lbl_80311970.target->y + lbl_803118DC.targetOffset.y) - lbl_80311970.pose.position.y;
        pose.angles.x = (s32)(0x4000U - (u32)(s32)(lbl_8034C6D4 *
            (f32)atan2(fn_80291A5C(x * x + z * z), y)));
        pose.angles.y = (s32)(0xFFFFC000U - (u32)(s32)(lbl_8034C6D4 * (f32)atan2(z, x)));
        pose.angles.z = 0;
        x = lbl_80311970.pose.position.x;
        y = lbl_80311970.pose.position.y;
        z = lbl_80311970.pose.position.z;
        lbl_80311970.pose.angles.x = pose.angles.x;
        angles.x = pose.angles.x;
        lbl_80311970.pose.angles.y = pose.angles.y;
        angles.y = pose.angles.y;
        lbl_80311970.pose.angles.z = 0;
        angles.z = 0;
        settled = 1;
        break;
    case 4:
    case 5:
    case 6:
        settled = cameraStepOrbitFromTargetAngles(&pose, lbl_80311970.target, lbl_80311970.targetAngles, &lbl_803118DC);
        PUBLISH_POSE();
        break;
    case 7:
        settled = cameraStepOrbitFromTargetAngles(&pose, lbl_80311970.target, lbl_80311970.targetAngles, &lbl_803118DC);
        vecPushOutsideHorizontalRadius(&pose.position, lbl_80311970.target, lbl_803118DC.distance);
        PUBLISH_POSE();
        break;
    case 8:
        settled = cameraStepOrbitFromCurrentBearing(&pose, lbl_80311970.target, lbl_80311970.targetAngles, &lbl_803118DC);
        PUBLISH_POSE();
        break;
    case 9:
        break;
    case 10:
        cameraFollowActorDisplacement(&pose, lbl_80311970.target, lbl_80311970.targetAngles, &lbl_803118DC);
        PUBLISH_POSE();
        break;
    }
    if (lbl_80311970.mode >= 2) {
        zoomFramesRemaining = lbl_80311970.zoomFrames;
        if (zoomFramesRemaining >= 0) {
            if (zoomFramesRemaining > 0) {
                lbl_80311970.zoomFrames = zoomFramesRemaining - 1;
                lbl_80311970.zoomCurrent = lbl_80311970.zoomCurrent +
                    (lbl_80311970.zoomTarget - lbl_80311970.zoomCurrent) / (f32)zoomFramesRemaining;
            } else {
                lbl_80311970.zoomCurrent = lbl_80311970.zoomTarget;
            }
            fov = lbl_80311970.zoomCurrent;
            if (fov != lbl_80347570) {
                lbl_80347570 = fov;
                if (fov <= lbl_8034C6E0) fov = lbl_8034C6E4;
                else if (fov >= lbl_8034C6E8) fov = lbl_8034C6EC;
                lbl_803118AC.distance = (lbl_803118AC.width * lbl_8034C6CC) /
                    njTan((s32)(lbl_8034C6C8 * (fov * lbl_8034C6CC)));
                njSetScreen(&lbl_803118AC);
                lbl_803119E0.fov = (s32)(lbl_8034C6C8 * fov);
            }
        }
        lbl_803119E0.position.x = x;
        lbl_803119E0.position.y = y;
        lbl_803119E0.position.z = z;
        cameraApplyShakeOffset(&lbl_803119E0.position, &lbl_80311970, &angles);
        vecForwardFromAngles((vec3f *)&lbl_803119E0.direction, (vecAngles3 *)&angles);
        lbl_80311970.roll = lbl_803118DC.roll;
        lbl_803119E0.roll = lbl_803118DC.roll;
        lbl_80347EB4 = lbl_80347EB0;
        lbl_80347EA8 = 1;
        njUnitMatrix(0);
        fn_8028BAEC(&lbl_803119E0);
        lbl_80311970.blend = lbl_803118DC.fov;
    }
    return settled;
}

#undef PUBLISH_POSE
