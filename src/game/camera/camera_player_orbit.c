/* UNIT_STATUS: Matching */
#include "game/camera/camera_player_orbit.h"

/* ORIGINAL_BUG: cameraUpdatePlayerOrbitMode - a null player makes cameraGetPlayerPose leave playerAngles unwritten, then playerAngles.y at original SP+0x18 is read. */
void cameraUpdatePlayerOrbitMode(CameraState *camera)
{
    CameraAngles playerAngles;
    CameraVec orbitOffset;
    f32 centerComponent;
    s32 yawGap;

    if (!(camera->flags & 0x10) && scptTskHasControlledActor(lbl_80347450) == 0) {
        camera->turn = cameraGetTurnInput(1);
    }
    cameraGetPlayerPose(&camera->target, &playerAngles);
    camera->yaw = (s32)((u32)playerAngles.y + 0x8000U);
    centerComponent = camera->target.x;
    camera->lookAt.x = centerComponent;
    camera->center.x = centerComponent;
    centerComponent = camera->target.y + camera->offset.y;
    camera->lookAt.y = centerComponent;
    camera->center.y = centerComponent;
    centerComponent = camera->target.z;
    camera->lookAt.z = centerComponent;
    camera->center.z = centerComponent;
    if (camera->turn != 0) {
        yawGap = angleDiffWrapped16(camera->desiredAngles.y, camera->angles.y);
        if (yawGap < 0) yawGap = (s32)(0U - (u32)yawGap);
        if (yawGap < 0x1000) {
            if (camera->turn == 0x10000) {
                camera->turn = angleDiffWrapped16(camera->yaw, camera->desiredAngles.y);
                if (camera->turn > 0x200) {
                    camera->turn = 0x200;
                } else if (camera->turn < -0x200) {
                    camera->turn = -0x200;
                }
            }
            camera->desiredAngles.y = (s32)((u32)camera->desiredAngles.y + (u32)camera->turn);
        }
        camera->turn = 0;
    }
    calcForwardOffsetFromAngles(&orbitOffset, &camera->desiredAngles, -camera->limit);
    camera->desired.x = camera->center.x + orbitOffset.x;
    camera->desired.y = camera->center.y + orbitOffset.y;
    camera->desired.z = camera->center.z + orbitOffset.z;
    camera->angles.x = angleEaseToward(camera->desiredAngles.x, camera->angles.x, 6.0f);
    camera->angles.y = angleEaseToward(camera->desiredAngles.y, camera->angles.y, 6.0f);
    calcForwardOffsetFromAngles(&orbitOffset, &camera->angles, -camera->limit);
    camera->position.x = camera->center.x + orbitOffset.x;
    camera->position.y = camera->center.y + orbitOffset.y;
    camera->position.z = camera->center.z + orbitOffset.z;
}
