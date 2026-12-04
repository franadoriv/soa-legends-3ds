/* UNIT_STATUS: Matching */
#include "game/camera/camera_grid_view_update.h"
#include "game/camera/camera_control.h"
#include "game/controller.h"

extern u16 lbl_802E0F00[10];
extern cameraGridAngleOffset lbl_802E0F14[];
extern s32 lbl_80346D94;

/* ORIGINAL_BUG: cameraUpdateGridViewMode - a null player makes cameraGetPlayerPose leave playerPosition and playerAngles unwritten; their components, including yaw at original SP+0x0C, are then read. */
void cameraUpdateGridViewMode(cameraGridState *camera)
{
    vec3f followOffset;
    vec3f eyeOffset;
    vec3f playerPosition;
    vecAngles3 playerAngles;
    s32 yawDelta;

    camera->gridIndex = cameraStepGridViewIndex(camera->gridIndex, lbl_80311A60[5]->unk8);
    camera->viewCode = (s8)(u8)lbl_802E0F00[camera->gridIndex];
    lbl_80346D94 = camera->viewCode;
    cameraGetPlayerPose(&playerPosition, &playerAngles);
    followOffset.x = playerPosition.x - camera->position.x;
    followOffset.y = playerPosition.y - camera->position.y;
    followOffset.z = playerPosition.z - camera->position.z;
    yawDelta = angleDiffWrapped16(playerAngles.y, camera->previousYaw);
    if (yawDelta != 0) {
        eyeOffset.x = camera->eye.x - camera->position.x;
        eyeOffset.y = camera->eye.y - camera->position.y;
        eyeOffset.z = camera->eye.z - camera->position.z;
        vecRotateY(&eyeOffset, &eyeOffset, yawDelta);
        camera->eye.x = playerPosition.x + eyeOffset.x;
        camera->eye.y = playerPosition.y + eyeOffset.y;
        camera->eye.z = playerPosition.z + eyeOffset.z;
    } else {
        camera->eye.x += followOffset.x;
        camera->eye.y += followOffset.y;
        camera->eye.z += followOffset.z;
    }
    camera->position.x = playerPosition.x;
    camera->position.y = playerPosition.y;
    camera->position.z = playerPosition.z;
    camera->angles.x = (s32)(0U - (u32)playerAngles.x) / 2;
    camera->angles.y = playerAngles.y;
    camera->angles.z = playerAngles.z;
    camera->previousYaw = playerAngles.y;
    camera->angles.x = (s32)((u32)camera->angles.x + (u32)lbl_802E0F14[camera->viewCode].pitch);
    camera->angles.y = (s32)((u32)camera->angles.y + (u32)lbl_802E0F14[camera->viewCode].yaw);
    camera->target.x = camera->position.x + camera->offset.x;
    camera->target.y = camera->position.y + camera->offset.y;
    camera->target.z = camera->position.z + camera->offset.z;
    vecAnglesFromPointDelta(&camera->currentAngles, &camera->position, &camera->eye);
    camera->currentAngles.x = angleApproachEased(camera->angles.x, camera->currentAngles.x, 0x800, 0x1000);
    camera->currentAngles.y = angleApproachEased(camera->angles.y, camera->currentAngles.y, 0x800, 0x1000);
    calcForwardOffsetFromAngles(&followOffset, &camera->currentAngles, -camera->distance);
    camera->eye.x = camera->position.x + followOffset.x;
    camera->eye.y = camera->position.y + followOffset.y;
    camera->eye.z = camera->position.z + followOffset.z;
}
