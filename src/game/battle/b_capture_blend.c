/* UNIT_STATUS: Matching */
#include "game/battle/b_capture_blend.h"

extern bCaptureBlendState lbl_80302B10;
extern void fn_8029D008(u32);
extern void fn_80293310(bCaptureBlendDrawStateView *, void *, f64);

void bAdvanceCaptureBlendPass(void)
{
    if (lbl_80302B10.enabled != 0) lbl_80302B10.passCounter++;
}

s32 bApplyCaptureBlendPass(bCaptureBlendDrawStateView *drawState, s32 *clearDepth)
{
    s32 passIndex = lbl_80302B10.passCounter % 2;
    drawState->sourceBlend = lbl_80302B10.captureBlend[passIndex].sourceBlend;
    drawState->destinationBlend = lbl_80302B10.captureBlend[passIndex].destinationBlend;
    *clearDepth = passIndex == 0;
    return lbl_80302B10.drawPassEnabled[passIndex];
}

void bDrawCaptureBlendObjectMotion(bCaptureBlendDrawStateView *model, void *motion, f64 frame)
{
    fn_8029D008((lbl_80302B10.modelSourceBlend << 11) | (lbl_80302B10.modelDestinationBlend << 8));
    fn_80293310(model, motion, frame);
}

s32 bIsCaptureBlendEnabled(void)
{
    return lbl_80302B10.enabled;
}

void bEnableCaptureBlend(void)
{
    lbl_80302B10.enabled = 1;
}

void bResetCaptureBlend(void)
{
    lbl_80302B10.enabled = 0;
    lbl_80302B10.passCounter = 0;
    lbl_80302B10.drawPassEnabled[0] = 1;
    lbl_80302B10.drawPassEnabled[1] = 1;
    lbl_80302B10.captureBlend[0].sourceBlend = 8;
    lbl_80302B10.captureBlend[0].destinationBlend = 6;
    lbl_80302B10.captureBlend[1].sourceBlend = 8;
    lbl_80302B10.captureBlend[1].destinationBlend = 6;
    lbl_80302B10.modelSourceBlend = 4;
    lbl_80302B10.modelDestinationBlend = 5;
}
