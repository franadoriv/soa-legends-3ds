#include "game/battle/b_light_scene_control.h"
#include "game/system/game_util.h"


extern void drawAxisCrossMarker(gameVec3 *, u8, u8);
extern void fn_80287274(s32, s32);
extern void fn_8028B820(s32, s32);
extern void fn_8028708C(s32, f32, f32, f32);
extern void fn_80287124(s32, f32, f32, f32);
extern void fn_802871D8(f32, f32, f32);
extern void fn_8028B63C(s32, f32, f32, f32);
extern void fn_8028B6D4(s32, f32, f32, f32);
extern void fn_8028B784(f32, f32, f32);
extern void fn_8028703C(s32, f32, f32, f32);
extern void fn_80286FEC(s32, f32, f32);

/* [V] The reference performs the three lower comparisons before the
 * three upper comparisons. These ordered comparisons also retain NaNs. */
#define LIMIT_COMPONENTS(a, b, c) \
    do { \
        if ((a) < 0.0f) (a) = 0.0f; \
        if ((b) < 0.0f) (b) = 0.0f; \
        if ((c) < 0.0f) (c) = 0.0f; \
        if ((a) > 1.0f) (a) = 1.0f; \
        if ((b) > 1.0f) (b) = 1.0f; \
        if ((c) > 1.0f) (c) = 1.0f; \
    } while (0)

void bLightApplySceneControl(bSceneControlParams *control)
{
    gameVec3 debugMarkerPosition;
    f32 red, green, blue;
    f32 colorBound;

    switch (control->controlType) {
    case 4:
        if (control->flags & 0x40000000) {
            fn_80287274(control->slotIndex + 1, 1);
            fn_8028B820(control->slotIndex + 1, 1);
            if (control->slotIndex == 0) {
                f32 directionX, directionY, directionZ;

                if (control->flags & 0x20000000) {
                    f32 zeroCoordinate;

                    vecCopy((gameVec3 *)&control->vectorX, &debugMarkerPosition);
                    debugMarkerPosition.y += 30.0f;
                    drawAxisCrossMarker(&debugMarkerPosition, 0, 4);
                    zeroCoordinate = lbl_803489B8;
                    debugMarkerPosition.z = zeroCoordinate;
                    debugMarkerPosition.x = zeroCoordinate;
                    debugMarkerPosition.y = 30.0f;
                    drawAxisCrossMarker(&debugMarkerPosition, 0, 4);
                }
                directionX = control->vectorX;
                directionY = control->vectorY;
                directionZ = control->vectorZ;
                fn_8028708C(1, directionX, directionY, directionZ);

                red = control->diffuseRed;
                blue = control->diffuseBlue;
                green = control->diffuseGreen;
                colorBound = lbl_803489B8;
                if (red < colorBound) red = colorBound;
                colorBound = lbl_803489B8;
                if (green < colorBound) green = colorBound;
                colorBound = lbl_803489B8;
                if (blue < colorBound) blue = colorBound;
                colorBound = lbl_803489BC;
                if (red > colorBound) red = colorBound;
                colorBound = lbl_803489BC;
                if (green > colorBound) green = colorBound;
                colorBound = lbl_803489BC;
                if (blue > colorBound) blue = colorBound;
                fn_80287124(1, red, green, blue);

                red = control->ambientRed;
                blue = control->ambientBlue;
                green = control->ambientGreen;
                colorBound = lbl_803489B8;
                if (red < colorBound) red = colorBound;
                colorBound = lbl_803489B8;
                if (green < colorBound) green = colorBound;
                colorBound = lbl_803489B8;
                if (blue < colorBound) blue = colorBound;
                colorBound = lbl_803489BC;
                if (red > colorBound) red = colorBound;
                colorBound = lbl_803489BC;
                if (green > colorBound) green = colorBound;
                colorBound = lbl_803489BC;
                if (blue > colorBound) blue = colorBound;
                fn_802871D8(red, green, blue);

                fn_8028B63C(1, directionX, directionY, directionZ);

                red = control->diffuseRed;
                blue = control->diffuseBlue;
                green = control->diffuseGreen;
                colorBound = lbl_803489B8;
                if (red < colorBound) red = colorBound;
                colorBound = lbl_803489B8;
                if (green < colorBound) green = colorBound;
                colorBound = lbl_803489B8;
                if (blue < colorBound) blue = colorBound;
                colorBound = lbl_803489BC;
                if (red > colorBound) red = colorBound;
                colorBound = lbl_803489BC;
                if (green > colorBound) green = colorBound;
                colorBound = lbl_803489BC;
                if (blue > colorBound) blue = colorBound;
                fn_8028B6D4(1, red, green, blue);

                red = control->ambientRed;
                blue = control->ambientBlue;
                green = control->ambientGreen;
                colorBound = lbl_803489B8;
                if (red < colorBound) red = colorBound;
                colorBound = lbl_803489B8;
                if (green < colorBound) green = colorBound;
                colorBound = lbl_803489B8;
                if (blue < colorBound) blue = colorBound;
                colorBound = lbl_803489BC;
                if (red > colorBound) red = colorBound;
                colorBound = lbl_803489BC;
                if (green > colorBound) green = colorBound;
                colorBound = lbl_803489BC;
                if (blue > colorBound) blue = colorBound;
                fn_8028B784(red, green, blue);
            } else {
                f32 attenuationDistance;
                s32 lightNumber;

                if (control->flags & 0x20000000) {
                    drawAxisCrossMarker((gameVec3 *)&control->vectorX, 0, 4);
                }
                fn_8028703C(control->slotIndex + 1, control->vectorX,
                            control->vectorY, control->vectorZ);
                attenuationDistance = control->attenuationDistance;
                attenuationDistance = 8.0f * attenuationDistance;
                fn_80286FEC(control->slotIndex + 1, control->unk48, attenuationDistance);

                red = control->diffuseRed;
                lightNumber = control->slotIndex + 1;
                blue = control->diffuseBlue;
                green = control->diffuseGreen;
                colorBound = lbl_803489B8;
                if (red < colorBound) red = colorBound;
                colorBound = lbl_803489B8;
                if (green < colorBound) green = colorBound;
                colorBound = lbl_803489B8;
                if (blue < colorBound) blue = colorBound;
                colorBound = lbl_803489BC;
                if (red > colorBound) red = colorBound;
                colorBound = lbl_803489BC;
                if (green > colorBound) green = colorBound;
                colorBound = lbl_803489BC;
                if (blue > colorBound) blue = colorBound;
                fn_80287124(lightNumber, red, green, blue);
            }
        } else {
            fn_80287274(control->slotIndex + 1, 0);
            fn_8028B820(control->slotIndex + 1, 0);
        }
        break;
    case 3:
        red = control->ambientRed;
        blue = control->ambientBlue;
        green = control->ambientGreen;
        colorBound = lbl_803489B8;
        if (red < colorBound) red = colorBound;
        colorBound = lbl_803489B8;
        if (green < colorBound) green = colorBound;
        colorBound = lbl_803489B8;
        if (blue < colorBound) blue = colorBound;
        colorBound = lbl_803489BC;
        if (red > colorBound) red = colorBound;
        colorBound = lbl_803489BC;
        if (green > colorBound) green = colorBound;
        colorBound = lbl_803489BC;
        if (blue > colorBound) blue = colorBound;
        fn_802871D8(red, green, blue);

        red = control->ambientRed;
        blue = control->ambientBlue;
        green = control->ambientGreen;
        colorBound = lbl_803489B8;
        if (red < colorBound) red = colorBound;
        colorBound = lbl_803489B8;
        if (green < colorBound) green = colorBound;
        colorBound = lbl_803489B8;
        if (blue < colorBound) blue = colorBound;
        colorBound = lbl_803489BC;
        if (red > colorBound) red = colorBound;
        colorBound = lbl_803489BC;
        if (green > colorBound) green = colorBound;
        colorBound = lbl_803489BC;
        if (blue > colorBound) blue = colorBound;
        fn_8028B784(red, green, blue);
        break;
    }
}

#undef LIMIT_COMPONENTS
