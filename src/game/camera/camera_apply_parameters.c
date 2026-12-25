#include "game/camera/camera_apply_parameters.h"
#include "game/camera/camera_follow.h"
#include "game/camera/camera_modes.h"
#include "game/camera/camera_grid_navigation.h"
#ifdef PORT_GUEST
#include "port_first_person.h"
#endif

/* Code and callback-table contents match. MWCC gives .data alignment 8,
 * while this split begins at 802E0044 with alignment 4; retain the assembly
 * link until the lead can reconcile the data boundary. */

__declspec(section ".sdata2") extern const f32 lbl_80348B6C;

typedef void (*CameraInitializer)(CameraState *, CameraParameters *);

/* [V] The exclusive callback table is the 16 relocations at 802E0044-802E0084. */
CameraInitializer cameraModeInitializers[16] = {
    cameraInitRenderMode7, cameraInitFollowMode,
    (CameraInitializer)cameraInitTrackedActorLookAtMode, (CameraInitializer)cameraInitOffsetFollowMode,
    (CameraInitializer)cameraInitCollisionSearchFollowMode, (CameraInitializer)cameraInitFixedEyePlayerLookAtMode,
    (CameraInitializer)cameraInitFixedPivotOrbitMode, (CameraInitializer)cameraInitObjectMotionMode,
    (CameraInitializer)cameraInitCollisionYawFollowMode, (CameraInitializer)cameraInitPlayerBasisFollowMode,
    (CameraInitializer)cameraInitTwoTargetFramingMode, (CameraInitializer)cameraInitPlayerOrbitMode,
    cameraInitFirstPersonMode, (CameraInitializer)cameraInitGridViewMode, cameraInitRenderMode7, 0
};

/* ORIGINAL_BUG: cameraApplyParameters - a null player skips the angle output, then the unwritten local playerAngles.y (original SP+0C) is stored as yaw. */
void cameraApplyParameters(CameraState *camera, CameraParameters *parameters) {
    vecAngles3 playerAngles;
#ifdef PORT_GUEST
    s32 savedKept = portFirstPersonLeave(camera);
#endif

    camera->movement = 0;
    camera->position.x = lbl_80311970.position.x;
    camera->position.y = lbl_80311970.position.y;
    camera->position.z = lbl_80311970.position.z;
    camera->angles.x = (s32) (u16) lbl_80311970.angles.x;
    camera->angles.y = (s32) (u16) lbl_80311970.angles.y;
    camera->angles.z = (s32) (u16) lbl_80311970.angles.z;
    camera->moving.x = lbl_80311970.position.x;
    camera->moving.y = lbl_80311970.position.y;
    camera->moving.z = lbl_80311970.position.z;
    camera->movingAngles.x = (s32) (u16) lbl_80311970.angles.x;
    camera->movingAngles.y = (s32) (u16) lbl_80311970.angles.y;
    camera->movingAngles.z = (s32) (u16) lbl_80311970.angles.z;
    if ((s8) (u8) parameters->mode >= 0xF) {
        camera->mode = 0;
        cameraRestoreSavedState(camera);
        camera->flags |= parameters->flags & 1;
    } else {
#ifdef PORT_GUEST
        if (!savedKept)
#endif
        cameraSaveState(camera);
        camera->mode = (s16) (s8) (u8) parameters->mode;
        camera->desired.x = lbl_80311970.position.x;
        camera->desired.y = lbl_80311970.position.y;
        camera->desired.z = lbl_80311970.position.z;
        camera->desiredAngles.x = (s32) (u16) lbl_80311970.angles.x;
        camera->desiredAngles.y = (s32) (u16) lbl_80311970.angles.y;
        camera->desiredAngles.z = (s32) (u16) lbl_80311970.angles.z;
        if ((CameraActor *) lbl_80347450 != 0) {
            cameraGetActorPose(lbl_80347450, &camera->target, &playerAngles);
        }
        camera->yaw = playerAngles.y;
        camera->offset.z = lbl_80348B58;
        camera->offset.y = lbl_80348B58;
        camera->offset.x = lbl_80348B58;
        camera->flags &= 0xFFFFFFFC;
        camera->flags |= parameters->flags & 3;
        if (parameters->fields & 2) {
            camera->target.x = parameters->target.x;
            camera->target.y = parameters->target.y;
            camera->target.z = parameters->target.z;
        }
        if (parameters->fields & 4) {
            camera->offset.x = parameters->offset.x;
            camera->offset.y = parameters->offset.y;
            camera->offset.z = parameters->offset.z;
        }
        if (parameters->fields & 8) {
            camera->desired.x = parameters->position.x;
            camera->desired.y = parameters->position.y;
            camera->desired.z = parameters->position.z;
        }
        if (parameters->fields & 0x10) {
            camera->displacement.x = parameters->displacement.x;
            camera->displacement.y = parameters->displacement.y;
            camera->displacement.z = parameters->displacement.z;
        } else {
            camera->displacement.x = camera->position.x - camera->target.x;
            camera->displacement.y = camera->position.y - camera->target.y;
            camera->displacement.z = camera->position.z - camera->target.z;
        }
        if (parameters->fields & 0x20) {
            camera->desiredAngles.x = parameters->angles.x;
            camera->desiredAngles.y = parameters->angles.y;
            camera->desiredAngles.z = parameters->angles.z;
        }
        if (parameters->fields & 0x4000) {
            anglesToForwardUpVectors(&camera->forward, &camera->up, &parameters->basis);
        } else {
            if (((s32) lbl_80311AC0.id == 0x1C) && ((s32) lbl_80311AC0.kind == 0x61)) {
                camera->up.y = lbl_80348B6C;
            } else {
                camera->up.y = lbl_80348B80;
            }
            camera->up.z = lbl_80348B58;
            camera->up.x = lbl_80348B58;
            camera->forward.y = lbl_80348B58;
            camera->forward.x = lbl_80348B58;
            camera->forward.z = lbl_80348B80;
        }
    }
    camera->render.mode = 0;
    cameraModeInitializers[camera->mode](camera, parameters);
}
