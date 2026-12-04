#include "game/ship_battle/sb_command_ring.h"
#include "game/ship_battle/sb_hud.h"
#include "game/memory.h"

extern void *lbl_80346F04;
extern UnkTask *lbl_803475A8;
extern sbCommandRingImage *spriteImageArchiveGetImage(void *resource, s32 selectionIndex);
extern void spriteImageFree(sbCommandRingImage *image);
extern sbCommandRingImage *spriteImageClone(sbCommandRingImage *image);
extern void njUnitMatrix(f32 *matrix);
extern void njRotate(f32 *matrix, f32 *axis, s32 angle);
extern void njCalcPoint(f32 *matrix, f32 *point, f32 *result);

sbCommandRingTaskData *sbCommandRingTaskSlots[2];

#define TASK (sbCommandRingTaskSlots[0])
#define WORK (TASK->work)
#define MODELS (TASK->images->images)
#define GET(selectionIndex) spriteImageArchiveGetImage(lbl_80346F04, (selectionIndex))
#define SET(slot, selectionIndex) (MODELS[(slot)] = GET(selectionIndex))
#define COPY(slot, selectionIndex) (MODELS[(slot)] = spriteImageClone(GET(selectionIndex)))
#define FREE(slot) spriteImageFree(MODELS[(slot)])

void sbCommandRingSetSelectionFlash(u8 enabled)
{
    if ((s32)WORK->selectionFlash != 1) {
        WORK->selectionAlpha[0] = 1.0f;
        WORK->selectionAlpha[1] = 0.0f;
    }
    WORK->selectionFlash = enabled;
    WORK->flashFrame = 0;
}

s32 sbCommandRingGetShipVariant(void) { return WORK->shipVariant; }

static inline sbCommandRingImage *variant_model(void)
{
    sbCommandRingImage *image;
    if (WORK->shipVariant == 0) image = GET(0x8C);
    else image = GET(0x8D);
    return image;
}

void sbCommandRingSetShipVariant(s8 shipVariant)
{
    WORK->shipVariant = shipVariant;
    MODELS[6] = variant_model();
}

void sbCommandRingSetSlot6Visible(u8 visible) { WORK->slot6Visible = visible; }
void sbCommandRingSetSlot7Visible(u8 visible) { WORK->slot7Visible = visible; }

void sbCommandRingSetEnabledMask(s8 enabledMask)
{
    s8 slot;
    WORK->enabledMask = enabledMask;
    for (slot = 0; slot < 8; slot++) {
        if (enabledMask & (1 << slot)) WORK->iconBrightness[slot] = 1.0f;
        else WORK->iconBrightness[slot] = 0.5f;
    }
}

static inline void set_step(s8 step)
{
    if (TASK != 0) WORK->selectionStep = step;
}

void sbCommandRingResetSelection(void)
{
    sbCommandRingLayoutIcons();
    set_step(-1);
    WORK->selectionAlpha[0] = 1.0f;
    WORK->selectionAlpha[1] = 0.0f;
    WORK->selectionIndices[0] = 3;
    WORK->selectionIndices[1] = 3;
    WORK->animationFrame = 0;
    SET(12, 0x14);
    SET(13, 0x14);
    SET(14, 0x2D);
    SET(15, 0x2D);
    WORK->rotationDegrees = 0.0f;
}

s32 sbCommandRingIsAnimating(void) { return WORK->animationState != 0; }
void sbCommandRingSetSelectionStep(s8 step) { set_step(step); }
void sbCommandRingSetAnimationState(s8 state)
{
    if (TASK != 0) {
        if (state != 9 || (s32)(u8)WORK->animationState == 8) WORK->animationState = state;
    }
}
void sbCommandRingSetHidden(s8 hidden) { if (TASK != 0) WORK->hidden = hidden; }
void sbCommandRingRequestDestroy(void) { TASK->unk19[0] = 2; }

void sbCommandRingCreateTask(void)
{
    TASK = (sbCommandRingTaskData *)taskCreateAfterCurrent(lbl_803475A8, sbCommandRingTask);
    WORK = fn_801E1C7C(sizeof(*WORK));
    sbCommandRingSetHidden(1);
    sbCommandRingSetAnimationState(0);
    sbCommandRingSetSelectionStep(-1);
    WORK->selectionAlpha[0] = 1.0f;
    WORK->selectionAlpha[1] = 0.0f;
    WORK->selectionIndices[0] = 3;
    WORK->selectionIndices[1] = 3;
    WORK->animationFrame = 0;
}

#pragma dont_inline on
void sbCommandRingTask(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0: case 254:
        sbCommandRingInitImages();
        sbCommandRingLayoutIcons();
        task->unk19[0] = 1;
        break;
    case 1:
        if (sbCommandRingUpdate() == 0) task->unk19[0] = 2;
        break;
    case 2:
        task->unk19[0] = 255;
        break;
    case 255:
        task->unk18 |= 0x40;
        break;
    }
}
#pragma dont_inline reset

s32 sbCommandRingUpdate(void)
{
    switch (WORK->animationState) {
    case 0:
        WORK->animationFrame = 0;
        break;
    case 3:
        sbCommandRingPrepareSelectionFade((u8)WORK->selectionStep);
        sbCommandRingSetAnimationState(4);
        /* fall through */
    case 4:
        WORK->animationFrame++;
        sbCommandRingRotateStep(WORK->selectionStep);
        WORK->selectionAlpha[0] -= 0.33333334f;
        WORK->selectionAlpha[1] += 0.33333334f;
        if (WORK->animationFrame >= 3) {
            MODELS[12] = MODELS[13];
            MODELS[14] = MODELS[15];
            WORK->selectionAlpha[0] = 1.0f;
            WORK->selectionAlpha[1] = 0.0f;
            WORK->selectionIndices[0] = WORK->selectionIndices[1];
            sbCommandRingSetAnimationState(0);
            WORK->animationFrame = 0;
        }
        break;
    case 5:
        sbCommandRingSetAnimationState(6);
        break;
    case 6:
        sbCommandRingAnimateIconsIn();
        WORK->animationFrame++;
        if (WORK->animationFrame >= 3) {
            sbCommandRingSetAnimationState(0);
            WORK->animationFrame = 0;
        }
        break;
    case 7:
        sbCommandRingSetAnimationState(8);
        break;
    case 8:
        sbCommandRingAnimateMarkedIconsOut();
        WORK->animationFrame++;
        if (WORK->animationFrame >= 3) {
            sbCommandRingSetAnimationState(0);
            WORK->animationFrame = 0;
        }
        break;
    case 9:
        sbCommandRingRestoreMarkedIcons();
        sbCommandRingSetAnimationState(0);
        WORK->animationFrame = 0;
        break;
    }
    if (WORK->hidden == 0) sbCommandRingDraw();
    return 1;
}

static inline s32 mask_contains(s8 mask, s8 bit)
{
    return (mask & (1 << bit)) != 0;
}

/* NON_MATCHING: sbCommandRingDraw - draw-record scheduling and mask/color temporaries differ after signedness, Boolean-helper and expression-grouping probes. */
void sbCommandRingDraw(void)
{
    sbHudDrawParams draw;
    s32 slot, color;
    u32 selectionIndex;
    for (slot = 0; slot < 18; slot++) {
        if (slot >= 0 && slot < 8) {
            draw.image = (s32)MODELS[slot];
            draw.depth = 0.0001f * slot + -1.3f;
            draw.angle = WORK->iconAngles[slot];
            draw.drawFlags = 0;
            draw.blendMode = 0;
            draw.brightness = WORK->iconBrightness[slot];
            draw.alpha = 1.0f;
            if (slot == 6 && (s32)WORK->slot6Visible != 1) draw.alpha = 0.0f;
            if (slot == 7 && (s32)WORK->slot7Visible != 1) draw.alpha = 0.0f;
        } else if (slot >= 8 && slot < 12) {
            draw.image = (s32)MODELS[slot];
            draw.depth = 0.0001f * slot + -1.3f;
            if (slot == 8) draw.angle = WORK->backgroundAngle;
            else draw.angle = 0.0f;
            draw.drawFlags = 0;
            draw.blendMode = 0;
            draw.brightness = 1.0f;
            draw.alpha = 1.0f;
        } else if (slot >= 12 && slot < 14) {
            if ((s32)WORK->selectionOverlayVisible == 1) {
                selectionIndex = slot != 12;
                draw.image = (s32)MODELS[slot];
                draw.depth = 0.0001f * slot + -1.2989999f;
                draw.angle = 1.0f;
                draw.drawFlags = 0;
                draw.blendMode = 0;
                draw.alpha = WORK->selectionAlpha[selectionIndex];
                if (mask_contains(WORK->enabledMask, WORK->selectionIndices[selectionIndex])) draw.brightness = 1.0f;
                else draw.brightness = 0.5f;
                sbHudDrawCommandImage(&draw);
            }
        } else if (slot >= 14 && slot < 16) {
            selectionIndex = slot != 14;
            draw.image = (s32)MODELS[slot];
            draw.depth = 0.0001f * slot + -1.2989999f;
            draw.angle = 0.0f;
            draw.drawFlags = 0;
            draw.blendMode = 0;
            draw.alpha = WORK->selectionAlpha[selectionIndex];
            draw.brightness = 1.0f;
            if ((s32)WORK->selectionFlash == 1) {
                if (WORK->flashFrame >= 0 && WORK->flashFrame < 3) {
                    color = 0xC0 + (3 - (u8)WORK->flashFrame) * 21;
                    ((sbCommandRingImage *)draw.image)->quads->color =
                        (((u8)color << 16) - 0x1000000 + 0xC0) + ((u8)color << 8);
                } else {
                    ((sbCommandRingImage *)draw.image)->quads->color = 0xFFC8C8C8;
                    WORK->flashFrame = 4;
                    WORK->selectionFlash = 0;
                }
                WORK->flashFrame++;
            } else {
                ((sbCommandRingImage *)draw.image)->quads->color = 0xFFC8C8C8;
            }
        } else {
            draw.image = (s32)MODELS[slot];
            draw.depth = 0.0001f * slot + -1.2989999f;
            draw.angle = 0.0f;
            draw.drawFlags = 0;
            draw.blendMode = 0;
            draw.brightness = 1.0f;
            draw.alpha = 1.0f;
        }
        if (slot < 12 || slot >= 14) sbHudDrawCommandImage(&draw);
    }
}

void sbCommandRingRestoreMarkedIcons(void)
{
    s32 slot;
    sbCommandRingImage *image;
    for (slot = 0; slot < 8; slot++) {
        if (WORK->markedIcons[slot] == 1) {
            FREE(slot);
            switch (slot) {
            case 0: image = GET(0x10); break;
            case 1: image = GET(0xE); break;
            case 2: image = GET(0xC); break;
            case 3: image = GET(0xB); break;
            case 4: image = GET(0xF); break;
            case 5: image = GET(0xD); break;
            case 6: image = variant_model(); break;
            case 7: image = GET(0x11); break;
            default: image = GET(0x11); break;
            }
            MODELS[slot] = image;
            sbCommandRingLayoutIcons();
        }
    }
    WORK->selectionOverlayVisible = 1;
}

void sbCommandRingAnimateMarkedIconsOut(void)
{
    s32 slot;
    for (slot = 0; slot < 8; slot++) {
        if (WORK->markedIcons[slot] == 1) {
            switch (WORK->animationFrame) {
            case 0:
                WORK->selectionOverlayVisible = 0;
                COPY(slot, 0x12);
                sbCommandRingLayoutIcons();
                break;
            case 1:
                FREE(slot);
                COPY(slot, 0x13);
                sbCommandRingLayoutIcons();
                break;
            case 2:
                FREE(slot);
                COPY(slot, 8);
                sbCommandRingLayoutIcons();
                break;
            }
        }
    }
    if (WORK->animationFrame == 2) WORK->animationFrame = -1;
}

void sbCommandRingAnimateIconsIn(void)
{
    switch (WORK->animationFrame) {
    case 0:
        WORK->selectionOverlayVisible = 0;
        COPY(0, 8); COPY(1, 8); COPY(2, 8); COPY(3, 8);
        COPY(4, 8); COPY(5, 8); COPY(6, 8); COPY(7, 8);
        sbCommandRingLayoutIcons();
        break;
    case 1:
        FREE(0); FREE(1); FREE(2); FREE(3); FREE(4); FREE(5); FREE(6); FREE(7);
        COPY(0, 0x12); COPY(1, 0x12); COPY(2, 0x12); COPY(3, 0x12);
        COPY(4, 0x12); COPY(5, 0x12); COPY(6, 0x12); COPY(7, 0x12);
        sbCommandRingLayoutIcons();
        break;
    case 2:
        FREE(0); FREE(1); FREE(2); FREE(3); FREE(4); FREE(5); FREE(6); FREE(7);
        SET(0, 0x10); SET(1, 0xE); SET(2, 0xC); SET(3, 0xB);
        SET(4, 0xF); SET(5, 0xD);
        MODELS[6] = variant_model();
        SET(7, 0x11);
        sbCommandRingLayoutIcons();
        WORK->selectionOverlayVisible = 1;
        break;
    }
}

#define SET_PAIR(a, b) SET(13, a); SET(15, b)
void sbCommandRingPrepareSelectionFade(u8 step)
{
    s8 selectionIndex;
    WORK->selectionIndices[1] = selectionIndex = WORK->selectionIndices[0] - step;
    switch (selectionIndex) {
    case 0: SET_PAIR(0x19, 0x32); break;
    case 1: SET_PAIR(0x17, 0x30); break;
    case 2: SET_PAIR(0x15, 0x2E); break;
    case 3: SET_PAIR(0x14, 0x2D); break;
    case 4: SET_PAIR(0x18, 0x31); break;
    case 5: SET_PAIR(0x16, 0x2F); break;
    case 6:
        if (WORK->shipVariant == 0) { SET_PAIR(0x8E, 0x90); }
        else { SET_PAIR(0x8F, 0x90); }
        break;
    case 7: SET_PAIR(0x1A, 0x33); break;
    }
    WORK->selectionAlpha[0] = 1.0f;
    WORK->selectionAlpha[1] = 0.0f;
}

#define SET_ANGLE(slot, degrees) (WORK->iconAngles[slot] = (f32)(s32)(182.04445f * (turnRate * WORK->rotationDegrees + (degrees))))
/* NON_MATCHING: sbCommandRingRotateStep - FP register allocation and angle literal order differ after cached constants, local-order and staged-expression probes. */
void sbCommandRingRotateStep(s8 step)
{
    f32 matrix[16], point[3], result[3], axis[3];
    s32 angle, slot;
    sbCommandRingImage *image;
    f32 delta = (30.0f * step) / 3.0f;
    f32 zero = 0.0f, centerY = 381.0f, centerX = 102.0f, offset = 19.0f;
    f32 turnRate;
    angle = (s32)(182.04445f * delta);
    WORK->rotationDegrees += delta;
    axis[0] = zero;
    axis[1] = zero;
    axis[2] = 1.0f;
    for (slot = 0; slot < 8; slot++) {
        image = MODELS[slot];
        point[0] = offset + image->x - centerX;
        point[1] = offset + image->y - centerY;
        point[2] = zero;
        njUnitMatrix(matrix);
        njRotate(matrix, axis, angle);
        njCalcPoint(matrix, point, result);
        image->x = centerX + (result[0] - offset);
        image->y = centerY + (result[1] - offset);
    }
    turnRate = -6.0f;
    SET_ANGLE(0, 180.0f);
    SET_ANGLE(1, 360.0f);
    SET_ANGLE(2, 540.0f);
    SET_ANGLE(3, 720.0f);
    SET_ANGLE(4, 900.0f);
    SET_ANGLE(5, 1080.0f);
    SET_ANGLE(6, 1260.0f);
    SET_ANGLE(7, 1440.0f);
    WORK->backgroundAngle = (f32)(s32)(182.04445f * (-1.0f * (WORK->rotationDegrees / 3.0f)));
}

__declspec(section ".sdata2") extern const f32 sbCommandRingIconAngle1;
__declspec(section ".sdata2") extern const f32 sbCommandRingIconAngle2;
__declspec(section ".sdata2") extern const f32 sbCommandRingIconAngle3;
__declspec(section ".sdata2") extern const f32 sbCommandRingIconAngle4;
__declspec(section ".sdata2") extern const f32 sbCommandRingIconAngle5;
__declspec(section ".sdata2") extern const f32 sbCommandRingIconAngle6;
__declspec(section ".sdata2") extern const f32 sbCommandRingIconAngle7;
__declspec(section ".sdata2") extern const f32 sbCommandRingLayoutStepAngle;
__declspec(section ".sdata2") extern const f32 sbCommandRingIconAngle8;

/* NON_MATCHING: sbCommandRingLayoutIcons - cached float/integer conversion spills and registers differ after scalar/constant, cast-scope and store-order probes. */
void sbCommandRingLayoutIcons(void)
{
    f32 matrix[16], point[3], result[3], axis[3];
    s32 slot, layoutAngle, layoutStep;
    s32 iconAngle0, iconAngle1, iconAngle2, iconAngle3, iconAngle4, iconAngle5, iconAngle6, iconAngle7;
    sbCommandRingImage *image;
    f32 zero;
    axis[0] = 0.0f;
    axis[1] = 0.0f;
    axis[2] = 1.0f;
    for (slot = 0; slot < 8; slot++) {
        image = MODELS[slot];
        point[0] = 69.0f;
        point[1] = -45.0f;
        point[2] = 0.0f;
        njUnitMatrix(matrix);
        njRotate(matrix, axis, (s32)(182.04445f * (30.0f * slot)));
        njCalcPoint(matrix, point, result);
        image->x = 151.0f + (result[0] - point[0]);
        image->y = 316.0f + (result[1] - point[1]);
    }
    zero = 0.0f;
    iconAngle0 = (s32)zero;
    WORK->iconAngles[0] = (f32)iconAngle0;
    iconAngle1 = (s32)sbCommandRingIconAngle1;
    WORK->iconAngles[1] = (f32)iconAngle1;
    iconAngle2 = (s32)sbCommandRingIconAngle2;
    WORK->iconAngles[2] = (f32)iconAngle2;
    iconAngle3 = (s32)sbCommandRingIconAngle3;
    WORK->iconAngles[3] = (f32)iconAngle3;
    iconAngle4 = (s32)sbCommandRingIconAngle4;
    WORK->iconAngles[4] = (f32)iconAngle4;
    iconAngle5 = (s32)sbCommandRingIconAngle5;
    WORK->iconAngles[5] = (f32)iconAngle5;
    iconAngle6 = (s32)sbCommandRingIconAngle6;
    WORK->iconAngles[6] = (f32)iconAngle6;
    iconAngle7 = (s32)sbCommandRingIconAngle7;
    WORK->iconAngles[7] = (f32)iconAngle7;
    layoutAngle = -(s32)sbCommandRingLayoutStepAngle;
    for (layoutStep = 0; layoutStep < 3; layoutStep++) {
        s32 wrapAngle;
        axis[0] = zero;
        axis[1] = zero;
        axis[2] = 1.0f;
        for (slot = 0; slot < 8; slot++) {
            image = MODELS[slot];
            point[0] = 19.0f + image->x - 102.0f;
            point[1] = 19.0f + image->y - 381.0f;
            point[2] = zero;
            njUnitMatrix(matrix);
            njRotate(matrix, axis, layoutAngle);
            njCalcPoint(matrix, point, result);
            image->x = 102.0f + (result[0] - 19.0f);
            image->y = 381.0f + (result[1] - 19.0f);
        }
        wrapAngle = (s32)sbCommandRingIconAngle8;
        /* [V] This shifted angle sequence is rewritten after each rotation
         * (8012DE90-8012DF78). */
        WORK->iconAngles[0] = (f32)iconAngle1;
        WORK->iconAngles[1] = (f32)iconAngle2;
        WORK->iconAngles[2] = (f32)iconAngle3;
        WORK->iconAngles[3] = (f32)iconAngle4;
        WORK->iconAngles[4] = (f32)iconAngle5;
        WORK->iconAngles[5] = (f32)iconAngle6;
        WORK->iconAngles[6] = (f32)iconAngle7;
        WORK->iconAngles[7] = (f32)wrapAngle;
    }
}

void sbCommandRingInitImages(void)
{
    TASK->images = fn_801E1C7C(sizeof(*TASK->images));
    SET(0, 0x10); SET(1, 0xE); SET(2, 0xC); SET(3, 0xB);
    SET(4, 0xF); SET(5, 0xD);
    MODELS[6] = variant_model();
    SET(7, 0x11); SET(8, 9); SET(9, 0xA); SET(10, 0x1B); SET(11, 0x1C);
    SET(12, 0x14); SET(13, 0x14); SET(14, 0x2D); SET(15, 0x2D);
    SET(16, 0x1D); SET(17, 0x1E);
    WORK->iconAngles[0] = 0.0f; WORK->iconBrightness[0] = 1.0f;
    WORK->iconAngles[1] = 0.0f; WORK->iconBrightness[1] = 1.0f;
    WORK->iconAngles[2] = 0.0f; WORK->iconBrightness[2] = 1.0f;
    WORK->iconAngles[3] = 0.0f; WORK->iconBrightness[3] = 1.0f;
    WORK->iconAngles[4] = 0.0f; WORK->iconBrightness[4] = 1.0f;
    WORK->iconAngles[5] = 0.0f; WORK->iconBrightness[5] = 1.0f;
    WORK->iconAngles[6] = 0.0f; WORK->iconBrightness[6] = 1.0f;
    WORK->iconAngles[7] = 0.0f; WORK->iconBrightness[7] = 1.0f;
    WORK->rotationDegrees = 0.0f;
    sbCommandRingSetEnabledMask(15);
    sbCommandRingSetSlot6Visible(0);
    sbCommandRingSetShipVariant(0);
    sbCommandRingSetSlot7Visible(0);
    WORK->markedIcons[0] = 0; WORK->markedIcons[1] = 0;
    WORK->markedIcons[2] = 0; WORK->markedIcons[3] = 0;
    WORK->markedIcons[4] = 0; WORK->markedIcons[5] = 0;
    WORK->markedIcons[6] = 0; WORK->markedIcons[7] = 0;
    WORK->markedIcons[0] = 1;
    WORK->selectionOverlayVisible = 1;
}

__declspec(section ".sdata2") const f32 sbCommandRingIconAngle1 = -32768.0f;
__declspec(section ".sdata2") const f32 sbCommandRingIconAngle2 = -65536.0f;
__declspec(section ".sdata2") const f32 sbCommandRingIconAngle3 = -98304.0f;
__declspec(section ".sdata2") const f32 sbCommandRingIconAngle4 = -131072.0f;
__declspec(section ".sdata2") const f32 sbCommandRingIconAngle5 = -163840.0f;
__declspec(section ".sdata2") const f32 sbCommandRingIconAngle6 = -196608.0f;
__declspec(section ".sdata2") const f32 sbCommandRingIconAngle7 = -229376.0f;
__declspec(section ".sdata2") const f32 sbCommandRingLayoutStepAngle = 5461.3335f;
__declspec(section ".sdata2") const f32 sbCommandRingIconAngle8 = -262144.0f;
