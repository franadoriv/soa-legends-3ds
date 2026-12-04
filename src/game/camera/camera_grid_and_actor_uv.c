#include "game/camera/camera_grid_and_actor_uv.h"
#include "game/controller.h"

extern u16 lbl_802E0F00[10];
extern cameraGridAngleOffset lbl_802E0F14[];
extern struct { s32 unk0, area; u8 unk8[0xC]; } lbl_80311AC0;
extern f32 lbl_80346D88;
extern s32 lbl_80346D94;
extern s32 lbl_80347408;
extern cameraGridActor *lbl_80347450;

extern s32 scptTskHasControlledActor(cameraGridActor *actor);
extern void cameraGetPlayerPose(vec3f *position, vecAngles3 *angles);
extern s32 angleDiffWrapped16(s32 target, s32 current);
extern void vecAnglesFromPointDelta(vecAngles3 *out, vec3f *from,
                       vec3f *to);
extern s32 angleApproachEased(s32 target, s32 current, s32 step, s32 limit);
extern void cameraStartTransition(cameraGridState *camera, s32 mode, s32 next);
extern void modelClearTextureClamp(void *model);

#pragma ppc_unroll_factor_limit 1
#pragma opt_unroll_loops off
/* NON_MATCHING: cameraInitGridViewMode - pass 1: two attempts leave CTR iteration and register scheduling different; signed mode scan, no-match index 9 and all setup paths reviewed against the assembly. */
void cameraInitGridViewMode(cameraGridState *camera, cameraGridSetup *setup)
{
    vec3f eyeOffset;
    s32 viewIndex;
    s32 transitionMode;
    u16 *viewEntry;
    u16 packedView;

    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    if (!(camera->flags & 4)) {
        if (!(setup->parameterFlags & 4)) {
            camera->offset.z = 0.0f;
            camera->offset.x = 0.0f;
            camera->offset.y = 4.0f;
        }
        if (setup->parameterFlags & 0x100) {
            camera->distance = setup->distance;
        } else {
            camera->distance = 15.0f;
        }
        if (!(setup->parameterFlags & 0x1000)) {
            camera->gridIndex = 4;
        } else {
            viewEntry = lbl_802E0F00;
            for (viewIndex = 0; viewIndex < 9; viewIndex++, viewEntry++) {
                packedView = *viewEntry;
                if ((u32)(packedView & 0xFF00) != 0xFF00 &&
                    (s8)setup->viewCode == (s8)(u8)packedView) {
                    break;
                }
            }
            camera->gridIndex = viewIndex;
        }
    }
    /* [V] The scan's no-match result indexes the tenth external table entry;
     * all ten entries' signed low bytes are in 0..4 (original data audit). */
    camera->target.x = camera->position.x + camera->offset.x;
    camera->target.y = camera->position.y + camera->offset.y;
    camera->target.z = camera->position.z + camera->offset.z;
    camera->viewCode = (s8)(u8)lbl_802E0F00[camera->gridIndex];
    cameraGetPlayerPose(&camera->position, &camera->angles);
    camera->previousYaw = camera->angles.y;
    camera->angles.x = lbl_802E0F14[camera->viewCode].pitch;
    camera->angles.y = (s32)((u32)camera->angles.y +
                            (u32)lbl_802E0F14[camera->viewCode].yaw);
    camera->currentAngles.x = camera->angles.x;
    camera->currentAngles.y = camera->angles.y;
    camera->currentAngles.z = camera->angles.z;
    calcForwardOffsetFromAngles(&eyeOffset, &camera->currentAngles, -camera->distance);
    transitionMode = 7;
    camera->eye.x = camera->position.x + eyeOffset.x;
    camera->eye.y = camera->position.y + eyeOffset.y;
    camera->eye.z = camera->position.z + eyeOffset.z;
    camera->savedEye.x = camera->eye.x;
    camera->savedEye.y = camera->eye.y;
    camera->savedEye.z = camera->eye.z;
    if (camera->flags & 1) {
        transitionMode = 6;
    }
    cameraStartTransition(camera, transitionMode, 6);
}

void actorSetUvScroll(cameraGridActor *actor, actorUvScrollRequest *scrollRequest)
{
    s16 scrollU;

    if (actor->unk1B0 == 0 && (scrollRequest->scrollU != 0 || scrollRequest->scrollV != 0)) {
        modelClearTextureClamp(actor->model);
        scrollU = scrollRequest->scrollU;
        if (scrollU != 0 && scrollRequest->scrollV != 0) {
            actor->uvScrollKind = 2;
        } else if (scrollU != 0) {
            actor->uvScrollKind = 0;
        } else {
            actor->uvScrollKind = 1;
        }
        actor->uvScrollU = scrollRequest->scrollU;
        actor->uvScrollV = scrollRequest->scrollV;
        actor->flags |= 8;
    }
}
