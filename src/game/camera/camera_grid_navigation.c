#include "game/camera/camera_grid_navigation.h"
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

/* NON_MATCHING: cameraStepGridViewIndex - pass 1: exhausted archived forms; private numeric literals now belong to the separated unit. */
s32 cameraStepGridViewIndex(s32 gridIndex, u32 buttons)
{
    f32 playerHeight;
    s32 gridStep;
    u32 surfaceKind;
    s32 directionRule;
    s32 adjacentViewCode;
    cameraGridGroundContact *groundContact;

    if (lbl_80347450 != 0) {
        groundContact = lbl_80347450->groundContact;
        if (groundContact != 0) {
            playerHeight = lbl_80347450->position.y;
            /* [V] Each bare ble takes its skip path on unordered comparisons. */
            if (16.0f > playerHeight - lbl_80346D88) {
                surfaceKind = groundContact->surfaceFlags & 0xFF00;
                if (surfaceKind == 0x8B00 || surfaceKind == 0x8C00) {
                    return 4;
                }
            }
            if (-234.0f > playerHeight && lbl_80311AC0.area == 99) {
                return 4;
            }
        }
    }
    if (lbl_80347408 == 0 && scptTskHasControlledActor(lbl_80347450) == 0) {
        directionRule = lbl_802E0F00[gridIndex];
        if (buttons & 0xC) {
            if (buttons & 4) {
                directionRule = (directionRule >> 12) & 3;
                gridStep = 3;
            } else {
                directionRule = (directionRule >> 10) & 3;
                gridStep = -3;
            }
        } else if (buttons & 3) {
            if (buttons & 1) {
                directionRule = (directionRule >> 14) & 3;
                gridStep = -1;
            } else {
                directionRule = (directionRule >> 8) & 3;
                gridStep = 1;
            }
        } else {
            gridStep = 0;
        }
        if (gridStep != 0 && directionRule != 3) {
            if (directionRule != 0) {
                adjacentViewCode = (u8)lbl_802E0F00[gridIndex + gridStep];
                if (directionRule == 1) {
                    gridIndex += adjacentViewCode;
                } else {
                    gridIndex -= adjacentViewCode;
                }
            } else {
                gridIndex += gridStep;
            }
        }
    }
    return gridIndex;
}

