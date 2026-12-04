#include "game/field/fld_rain.h"
#include "game/field/fld_screen_transition.h"

extern const char lbl_802B31A8[], lbl_802B31B8[];
extern fldRainPlayerView *lbl_80347450;
extern void *mldRequestGroupLoad(const char *name, u16 id);
extern void debugPrintf(const char *format, ...);
extern f32 priorityToDepth(f32 depth);
extern void drawStateInitDefault(drawStateParams *state);
extern s32 drawStatePush(drawStateParams *state);
extern s32 drawStatePop(drawStateParams *state);
extern void fn_80290ED4(fldRainVertex *vertices, s32 count, s32 flags);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern s32 rand(void);
extern void sndPlaySequence(s32 channel, s32 kind, s32 value);

fldRainVertex fldRainOverlayVertices[4];

void *mldRequestPlayerGroupLoad(void)
{
    return mldRequestGroupLoad(lbl_802B31A8, 0x7FFF);
}

/* NON_MATCHING: fldRain - pass 1: typed state machine and defined unsigned word arithmetic change scheduling; ordered region tests and all reachable phase transitions reviewed. */
void fldRain(UnkTask *task)
{
    drawStateParams drawState;
    fldRainWork *rainWork = task->unk24;
    fldRainOptions *options = rainWork->record->options;
    f32 deltaX, deltaZ, wrappedDeltaX, wrappedDeltaZ, nearestDelta, distanceX, distanceZ, overlayDepth, playerHeight;
    u32 overlayColor, nextAlpha;

    if (lbl_80347450 == 0) return;
    deltaX = options->centerX - lbl_80347450->x;
    wrappedDeltaX = 16800.0f - deltaX;
    deltaZ = options->centerZ - lbl_80347450->z;
    nearestDelta = deltaX < wrappedDeltaX ? deltaX : wrappedDeltaX;
    if (nearestDelta < 0.0f) {
        if (deltaX < wrappedDeltaX) wrappedDeltaX = deltaX;
        distanceX = -wrappedDeltaX;
    } else {
        if (deltaX < wrappedDeltaX) wrappedDeltaX = deltaX;
        distanceX = wrappedDeltaX;
    }
    wrappedDeltaZ = 14400.0f - deltaZ;
    nearestDelta = deltaZ < wrappedDeltaZ ? deltaZ : wrappedDeltaZ;
    if (nearestDelta < 0.0f) {
        if (deltaZ < wrappedDeltaZ) wrappedDeltaZ = deltaZ;
        distanceZ = -wrappedDeltaZ;
    } else {
        if (deltaZ < wrappedDeltaZ) wrappedDeltaZ = deltaZ;
        distanceZ = wrappedDeltaZ;
    }
    switch (task->unk19[0]) {
    case 0:
        if (options->optionCount < 10U) debugPrintf(lbl_802B31B8, lbl_80347450);
        fldRainOverlayVertices[0].x = 0.0f;
        fldRainOverlayVertices[0].y = 0.0f;
        fldRainOverlayVertices[1].x = 0.0f;
        fldRainOverlayVertices[1].y = 480.0f;
        fldRainOverlayVertices[2].x = 640.0f;
        fldRainOverlayVertices[2].y = 0.0f;
        fldRainOverlayVertices[3].x = 640.0f;
        fldRainOverlayVertices[3].y = 480.0f;
        overlayDepth = priorityToDepth(-2.0f);
        fldRainOverlayVertices[3].z = overlayDepth;
        fldRainOverlayVertices[2].z = overlayDepth;
        fldRainOverlayVertices[1].z = overlayDepth;
        fldRainOverlayVertices[0].z = overlayDepth;
        fldRainOverlayVertices[3].color = 0xFFFFFFFF;
        fldRainOverlayVertices[2].color = 0xFFFFFFFF;
        fldRainOverlayVertices[1].color = 0xFFFFFFFF;
        fldRainOverlayVertices[0].color = 0xFFFFFFFF;
        task->unk20 = -15.0f;
        task->unk19[0]++;
        return;
    case 1:
        if (distanceX < options->halfExtent && distanceZ < options->halfExtent) {
            playerHeight = lbl_80347450->y;
            if (playerHeight < options->maximumHeight && playerHeight > options->minimumHeight) task->unk19[0] = 2;
        }
        return;
    case 2:
        playerHeight = lbl_80347450->y;
        if (distanceX > options->halfExtent || distanceZ > options->halfExtent ||
            playerHeight > options->maximumHeight || playerHeight < options->minimumHeight) task->unk19[0] = 3;
        if (rainWork->flashActive != 0) {
            rainWork->overlayAlpha -= options->alphaStep;
            if ((s32)rainWork->overlayAlpha < 0) {
                rainWork->overlayAlpha = 0;
                rainWork->flashActive = 0;
            }
            overlayColor = (rainWork->overlayAlpha << 24) | 0xFFFFFF;
        } else {
            nextAlpha = rainWork->overlayAlpha + options->alphaStep;
            if (nextAlpha < options->shadeAlphaMaximum) rainWork->overlayAlpha = nextAlpha;
            else {
                rainWork->overlayAlpha = options->shadeAlphaMaximum;
                task->unk19[0] = 4;
            }
            overlayColor = (rainWork->overlayAlpha << 24) | 0x202020;
        }
        break;
    case 3:
        if (distanceX < options->halfExtent && distanceZ < options->halfExtent) {
            playerHeight = lbl_80347450->y;
            if (playerHeight < options->maximumHeight && playerHeight > options->minimumHeight) task->unk19[0] = 2;
        }
        if (rainWork->flashActive != 0) {
            rainWork->overlayAlpha -= options->alphaStep;
            if ((s32)rainWork->overlayAlpha < 0) {
                rainWork->overlayAlpha = 0;
                rainWork->flashActive = 0;
                task->unk19[0] = 1;
            }
            overlayColor = (rainWork->overlayAlpha << 24) | 0xFFFFFF;
        } else {
            nextAlpha = rainWork->overlayAlpha - options->alphaStep;
            if ((s32)nextAlpha > 0) rainWork->overlayAlpha = nextAlpha;
            else {
                rainWork->overlayAlpha = 0;
                task->unk19[0] = 1;
            }
            overlayColor = (rainWork->overlayAlpha << 24) | 0x202020;
        }
        break;
    case 4:
        playerHeight = lbl_80347450->y;
        if (distanceX > options->halfExtent || distanceZ > options->halfExtent ||
            playerHeight > options->maximumHeight || playerHeight < options->minimumHeight) task->unk19[0] = 3;
        /* [V] Task factories zero this work, including lightningPhase. This callback
         * never installs script writers. Its only lightningPhase stores are 0, 1, 2;
         * the default of the original lightningPhase switch is unreachable. */
        if (rainWork->lightningPhase == 0) {
            if (rainWork->overlayAlpha < options->shadeAlphaMaximum) rainWork->overlayAlpha += options->alphaStep;
            if ((0.000030517578125f * (f32)rand()) < options->lightningProbability) {
                sndPlaySequence(8, 5, 12);
                rainWork->lightningPhase = 1;
            }
            overlayColor = (rainWork->overlayAlpha << 24) | 0x202020;
        } else if (rainWork->lightningPhase == 1) {
            rainWork->flashActive = 1;
            overlayColor = 0;
            rainWork->overlayAlpha = options->flashAlphaMaximum;
            rainWork->lightningPhase = 2;
        } else {
            rainWork->overlayAlpha -= options->alphaStep;
            if ((s32)rainWork->overlayAlpha < 0) {
                rainWork->overlayAlpha = 0;
                rainWork->flashActive = 0;
                rainWork->lightningPhase = 0;
            }
            overlayColor = (rainWork->overlayAlpha << 24) | 0xFFFFFF;
        }
        break;
    case 0xFF:
        mapReleaseTaskRecordAndCollider(task);
        return;
    default:
        return;
    }
    fldRainOverlayVertices[3].color = overlayColor;
    fldRainOverlayVertices[2].color = overlayColor;
    fldRainOverlayVertices[1].color = overlayColor;
    fldRainOverlayVertices[0].color = overlayColor;
    drawStateInitDefault(&drawState);
    drawStatePush(&drawState);
    if (rainWork->flashActive != 0) {
        /* [V] Original writes follow CAC7C's copy; retain this order. */
        drawState.sourceBlend = 8;
        drawState.destinationBlend = 10;
    }
    fn_80290ED4(fldRainOverlayVertices, 4, 1);
    drawStatePop(0);
}
