#include "game/field/fld_pause_menu.h"
#include "game/graphics/text_font.h"

typedef struct fldPauseMenuUvRect { s32 textureIndex; f32 u0, v0, u1, v1; } fldPauseMenuUvRect;
typedef struct fldPauseMenuVertexColor { u32 argb, unk4; } fldPauseMenuVertexColor;
typedef struct fldPauseMenuQuad {
    s32 uvIndex;
    f32 x0, y0, x1, y1;
    fldPauseMenuVertexColor vertexColors[4];
} fldPauseMenuQuad;
typedef struct fldPauseMenuSpriteImage {
    fldPauseMenuUvRect *uvRects;
    fldPauseMenuQuad *quads;
    s32 quadCount;
    f32 unkC, unk10, x, y;
} fldPauseMenuSpriteImage;
typedef struct fldPauseMenuLabelPosition { s16 x, y; } fldPauseMenuLabelPosition;
typedef struct fldPauseMenuSpriteTableSet {
    fldPauseMenuSpriteImage savePanel;
    fldPauseMenuSpriteImage *optionSprites[3][2];
    fldPauseMenuLabelPosition labelPositions[3];
    const u8 *labels[3];
    u32 unk4C;
} fldPauseMenuSpriteTableSet;
typedef struct fldPauseMenuShipStateView { u8 unk0[6]; s8 shipIndex; u8 unk7[0xA]; s8 menuMode; u8 unk12[0x10E]; } fldPauseMenuShipStateView;
typedef struct fldPauseMenuInputView { u32 unk0, unk4, pressedButtons; } fldPauseMenuInputView;
typedef struct fldPauseMenuButtonHoldView { u8 unk0[2]; s8 downHoldFrames, upHoldFrames; u8 unk4[8]; } fldPauseMenuButtonHoldView;
typedef struct fldPauseMenuGameFlagsView { u8 unk0[0x84]; u32 unk84; } fldPauseMenuGameFlagsView;
typedef union fldPauseMenuTextColor { u32 word; u8 bytes[4]; } fldPauseMenuTextColor;

#ifdef __MWERKS__
typedef char fldPauseMenuUvRectSize[sizeof(fldPauseMenuUvRect) == 0x14 ? 1 : -1];
typedef char fldPauseMenuQuadSize[sizeof(fldPauseMenuQuad) == 0x34 ? 1 : -1];
typedef char fldPauseMenuSpriteImageSize[sizeof(fldPauseMenuSpriteImage) == 0x1C ? 1 : -1];
typedef char fldPauseMenuSpriteTableSetSize[sizeof(fldPauseMenuSpriteTableSet) == 0x50 ? 1 : -1];
#endif

extern fldPauseMenuShipStateView lbl_80310A1C;
extern fldPauseMenuInputView *lbl_80311A60[];
extern fldPauseMenuButtonHoldView lbl_80311A14[];
extern struct { u32 confirmMask, cancelMask, unk8, unkC, unk10; } lbl_80311A00;
extern fldPauseMenuGameFlagsView lbl_80310B3C;
extern u32 lbl_8034757C;
extern s32 lbl_803475D8, lbl_80347508, worldMapActive, lbl_803473B4;
extern s32 lbl_803473E8, lbl_80347444, lbl_803473DC, lbl_803473E4;
extern UnkTask *lbl_803475A0;
extern void spriteDrawImageQuadsWithStateDefaultTexture(fldPauseMenuSpriteImage *sprite, f32 depth, f32 angle, f32 brightness, f32 alpha, s32 flags, s32 mode, s32 blend);
extern void sndPlaySequence(s32 priority, s32 bank, s32 sequence);
extern s32 fldShipHasBridge(void);
extern void debugPrintf(const char *format, ...);
extern void gfxCaptureFrameToTexture(void);
extern void texDrawScreenCapture(f32 depth, f32 alpha);
extern void taskSetPriorityLimit(s32 priority);
extern void sndScaleAllSequenceVolumes(s32 flags);
extern void fadeStartOut(f32 frames);
extern void fadeStartIn(f32 frames);
extern void worldMapCreateTask(void);
extern void fldShipEnterBridge(void);
extern void mapRequestSaveMenuFromPause(void);
extern void sndApplyStoredSeqVolumes(void);
extern void cameraRequestHoldCurrentPose(void);
extern void *texFindTextureById(s32 id);
extern s32 mapTryScheduleCallback(void (*callback)(void), s32 value);
#ifdef PORT_GUEST
extern s32 port_bottom_on_sky(void);
#endif

const char fldPauseMenuBridgeLabel[10] = "To Bridge";
const char fldPauseMenuNoBridgeFormat[15] = "NoBridge %d %d";
const char fldPauseMenuInvalidModeFormat[15] = "NoPauseMenu %d";
__declspec(section ".sdata2") const char fldPauseMenuMapLabel[4] = "Map";
__declspec(section ".sdata2") const char fldPauseMenuSaveLabel[5] = "Save";
__declspec(section ".sdata2") const f32 fldPauseMenuUnitValue[1] = {1.0f};
extern const f32 fldPauseMenuFadeConstants[2];
s32 fldPauseMenuOpenMode[2];

/* [V] Typed atlas rectangles and drawing descriptors are the code's parameter
 * tables, checked against their strides and table consumers. No texture data. */
#define EMPTY_ATLAS {-1, 0.0f, 0.0f, 0.0f, 0.0f}
#define MARK_ATLAS {0, 0.956f, 0.189f, 0.981f, 0.203f}
#define WINDOW_ATLAS \
    {0, .791f, .609f, .838f, .703f}, {0, .768f, .609f, .791f, .703f}, \
    {0, .768f, .594f, .791f, .609f}, {0, .791f, .594f, .838f, .609f}, \
    {0, .768f, .703f, .791f, .719f}, {0, .791f, .703f, .838f, .719f}, \
    {0, .791f, .609f, .838f, .703f}, {0, .791f, .594f, .838f, .609f}, \
    {0, .791f, .703f, .838f, .719f}, {0, .838f, .609f, .861f, .703f}, \
    {0, .838f, .594f, .861f, .609f}, {0, .838f, .703f, .861f, .719f}, \
    {0, .791f, .609f, .838f, .703f}, {0, .791f, .594f, .838f, .609f}, \
    {0, .791f, .703f, .838f, .719f}
#define STRIP_ATLAS \
    {0, .631f, .924f, .693f, .932f}, {0, .631f, .936f, .693f, .943f}, \
    {0, .631f, .924f, .693f, .932f}, {0, .631f, .936f, .693f, .943f}, \
    {0, .631f, .924f, .693f, .932f}, {0, .631f, .936f, .693f, .943f}
fldPauseMenuUvRect fldPauseMenuUvRects[75] = {
    MARK_ATLAS, MARK_ATLAS, EMPTY_ATLAS, EMPTY_ATLAS, WINDOW_ATLAS, EMPTY_ATLAS, STRIP_ATLAS,
    EMPTY_ATLAS, EMPTY_ATLAS, WINDOW_ATLAS, EMPTY_ATLAS, STRIP_ATLAS,
    MARK_ATLAS, EMPTY_ATLAS, EMPTY_ATLAS, WINDOW_ATLAS, EMPTY_ATLAS, STRIP_ATLAS,
};

#define DESC(id, x0, y0, x1, y1, color) {(id), (x0), (y0), (x1), (y1), {{(color), 0}, {(color), 0}, {(color), 0}, {(color), 0}}}
#define WINDOW_DESCS(base) \
    DESC((base), 24, 8, 72, 32, -1), DESC((base)+1, 0, 8, 24, 32, -1), \
    DESC((base)+2, 0, 0, 24, 8, -1), DESC((base)+3, 24, 0, 72, 8, -1), \
    DESC((base)+4, 0, 32, 24, 40, -1), DESC((base)+5, 24, 32, 72, 40, -1), \
    DESC((base)+6, 72, 8, 120, 32, -1), DESC((base)+7, 72, 0, 120, 8, -1), \
    DESC((base)+8, 72, 32, 120, 40, -1), DESC((base)+9, 168, 8, 192, 32, -1), \
    DESC((base)+10, 168, 0, 192, 8, -1), DESC((base)+11, 168, 32, 192, 40, -1), \
    DESC((base)+12, 120, 8, 168, 32, -1), DESC((base)+13, 120, 0, 168, 8, -1), \
    DESC((base)+14, 120, 32, 168, 40, -1), \
    DESC((base)+16, 0, 34, 64, 38, 0xB4C8DCFF), DESC((base)+17, 0, 2, 64, 6, 0xB4C8DCFF), \
    DESC((base)+18, 64, 34, 128, 38, 0xB4C8DCFF), DESC((base)+19, 64, 2, 128, 6, 0xB4C8DCFF), \
    DESC((base)+20, 128, 34, 192, 38, 0xB4C8DCFF), DESC((base)+21, 128, 2, 192, 6, 0xB4C8DCFF)

fldPauseMenuQuad fldPauseMenuMapShadowQuad = DESC(0, 0, 0, 204, 50, 0xB4000000);
fldPauseMenuSpriteImage fldPauseMenuMapShadow = {fldPauseMenuUvRects, &fldPauseMenuMapShadowQuad, 1, 204, 50, 224, 125};
fldPauseMenuQuad fldPauseMenuBridgeShadowQuad = DESC(1, 0, 0, 204, 50, 0xB4000000);
fldPauseMenuSpriteImage fldPauseMenuBridgeShadow = {fldPauseMenuUvRects, &fldPauseMenuBridgeShadowQuad, 1, 204, 50, 224, 196};
fldPauseMenuQuad fldPauseMenuMapPanelQuads[21] = {WINDOW_DESCS(4)};
fldPauseMenuSpriteImage fldPauseMenuMapPanel = {fldPauseMenuUvRects, fldPauseMenuMapPanelQuads, 21, 192, 40, 224, 125};
fldPauseMenuQuad fldPauseMenuBridgePanelQuads[21] = {WINDOW_DESCS(28)};
fldPauseMenuSpriteImage fldPauseMenuBridgePanel = {fldPauseMenuUvRects, fldPauseMenuBridgePanelQuads, 21, 192, 40, 224, 196};
fldPauseMenuQuad fldPauseMenuSaveShadowQuad = DESC(50, 0, 0, 204, 50, 0xB4000000);
fldPauseMenuSpriteImage fldPauseMenuSaveShadow = {fldPauseMenuUvRects, &fldPauseMenuSaveShadowQuad, 1, 204, 50, 224, 267};
fldPauseMenuQuad fldPauseMenuSavePanelQuads[21] = {WINDOW_DESCS(53)};
fldPauseMenuSpriteTableSet fldPauseMenuSpriteTables = {
    {fldPauseMenuUvRects, fldPauseMenuSavePanelQuads, 21, 192, 40, 224, 267},
    {{&fldPauseMenuMapPanel, &fldPauseMenuMapShadow}, {&fldPauseMenuBridgePanel, &fldPauseMenuBridgeShadow}, {&fldPauseMenuSpriteTables.savePanel, &fldPauseMenuSaveShadow}},
    {{259, 133}, {259, 204}, {259, 275}},
    {(const u8 *)fldPauseMenuMapLabel, (const u8 *)fldPauseMenuBridgeLabel, (const u8 *)fldPauseMenuSaveLabel}, 0,
};

#pragma dont_inline on

/* NON_MATCHING: fldPauseMenuDraw - Separate typed table bases and scratch registers differ after indexed/iterator, scale-staging and alpha-cache probes. */
void fldPauseMenuDraw(fldPauseMenuWork *work)
{
    textDrawState savedTextState;
    fldPauseMenuTextColor color;
    fldPauseMenuSpriteImage *sprite;
    fldPauseMenuSpriteImage *(*optionSprites)[2];
    const u8 **labels;
    fldPauseMenuLabelPosition *labelPositions;
    s32 optionIndex;
    f32 savedX, savedY, brightness, alpha;
    textCopyDrawState(&savedTextState);
    color.word = 0xFF100800;
    color.bytes[0] = (s32)(255.0f * work->alpha);
    textSetColor(color.word);
    textSetPriority(-1.02f);
    textSetSpacingScale(fldPauseMenuUnitValue[0], fldPauseMenuUnitValue[0]);
    labels = fldPauseMenuSpriteTables.labels;
    labelPositions = fldPauseMenuSpriteTables.labelPositions;
    for (optionIndex = 0; optionIndex < 3; optionIndex++, labels++, labelPositions++) {
        if (work->optionEnabled[optionIndex] != 0) textQueueString((s32)work->panelOffsets[optionIndex].x + labelPositions->x,
            (s32)work->panelOffsets[optionIndex].y + labelPositions->y, *labels);
    }
    textSetColor(savedTextState.colorArgb);
    textSetSpacingScale(savedTextState.layout.spaceScale, savedTextState.layout.lineScale);
    textSetPriority(savedTextState.layout.priority);
    optionSprites = fldPauseMenuSpriteTables.optionSprites;
    for (optionIndex = 0; optionIndex < 3; optionIndex++, optionSprites++) {
        if (work->optionEnabled[optionIndex] != 0) {
            brightness = 0.5f * (work->panelOffsets[optionIndex].x / -3.0f);
            brightness += 0.5f;
            sprite = (*optionSprites)[1];
            savedX = sprite->x; savedY = sprite->y;
            alpha = work->alpha;
            sprite->x += work->shadowOffsets[optionIndex].x;
            sprite->y += work->shadowOffsets[optionIndex].y;
            spriteDrawImageQuadsWithStateDefaultTexture(sprite, -2.82f, fldPauseMenuUnitValue[0], brightness, alpha, 1, 0, 1);
            sprite->x = savedX; sprite->y = savedY;
            sprite = (*optionSprites)[0];
            savedX = sprite->x; savedY = sprite->y;
            alpha = work->alpha;
            sprite->x += work->panelOffsets[optionIndex].x;
            sprite->y += work->panelOffsets[optionIndex].y;
            spriteDrawImageQuadsWithStateDefaultTexture(sprite, -2.72f, fldPauseMenuUnitValue[0], brightness, alpha, 0, 0, 1);
            sprite->x = savedX; sprite->y = savedY;
        }
    }
}

/* NON_MATCHING: fldPauseMenuAnimateSelection - CTR loop lowering and floating temporaries differ after indexed/pointer loops, termination and declaration probes. */
void fldPauseMenuAnimateSelection(fldPauseMenuWork *work)
{
    s32 optionIndex, enabledSelection = work->selectionIndex;
    f32 targetX, targetY, targetShadowX, targetShadowY, divisor, previousX;
    if (fldPauseMenuUnitValue[0] > work->alpha) {
        work->alpha += 0.33333334f;
        if (fldPauseMenuUnitValue[0] < work->alpha) work->alpha = fldPauseMenuUnitValue[0];
    }
    for (optionIndex = 0; optionIndex < 3; optionIndex++) {
        if (work->optionEnabled[optionIndex] != 0) {
            if (enabledSelection == 0) {
                divisor = 2.0f; targetX = -3.0f; targetY = -6.0f;
                targetShadowX = fldPauseMenuUnitValue[0]; targetShadowY = 2.0f;
            } else {
                divisor = -2.0f;
                targetX = targetY = targetShadowX = targetShadowY = 0.0f;
            }
            if (targetX != work->panelOffsets[optionIndex].x) {
                previousX = work->panelOffsets[optionIndex].x;
                work->panelOffsets[optionIndex].x += -3.0f / divisor;
                if (0.0f < (previousX - targetX) * (work->panelOffsets[optionIndex].x - targetX)) {
                    work->panelOffsets[optionIndex].y += -6.0f / divisor;
                    work->shadowOffsets[optionIndex].x += fldPauseMenuUnitValue[0] / divisor;
                    work->shadowOffsets[optionIndex].y += 2.0f / divisor;
                } else {
                    work->panelOffsets[optionIndex].x = targetX; work->panelOffsets[optionIndex].y = targetY;
                    work->shadowOffsets[optionIndex].x = targetShadowX; work->shadowOffsets[optionIndex].y = targetShadowY;
                }
            }
            enabledSelection--;
        }
    }
}

/* NON_MATCHING: fldPauseMenuUpdateInput - Confirmation-loop unrolling, result lifetime and input registers differ after iterator, loop-form and single-return probes. */
s32 fldPauseMenuUpdateInput(fldPauseMenuWork *work)
{
    u32 buttons;
    s16 previousSelection;
    s32 optionIndex, enabledSelection;
    s32 result;
    s16 *enabled;
    if (work->enabledOptionCount > 1) {
        previousSelection = work->selectionIndex;
        buttons = lbl_80311A60[lbl_8034757C]->pressedButtons;
        if ((buttons & 8) || lbl_80311A14[lbl_8034757C].upHoldFrames > 30) work->selectionIndex--;
        else if ((buttons & 4) || lbl_80311A14[lbl_8034757C].downHoldFrames > 30) work->selectionIndex++;
        if (work->selectionIndex < 0) work->selectionIndex = work->enabledOptionCount - 1;
        else if (work->enabledOptionCount <= work->selectionIndex) work->selectionIndex = 0;
        if (previousSelection != work->selectionIndex) sndPlaySequence(1, 1, 0);
    }
    buttons = lbl_80311A60[lbl_8034757C]->pressedButtons;
    if ((lbl_80311A00.cancelMask & buttons) || (buttons & 0x1000)) result = -1;
    else if (lbl_80311A00.confirmMask & buttons) {
        enabledSelection = work->selectionIndex;
        for (enabled = work->optionEnabled, optionIndex = 0; optionIndex != 3; optionIndex++, enabled++) {
            if (*enabled != 0) {
                if (enabledSelection == 0) work->chosenOption = optionIndex;
                enabledSelection--;
            }
        }
        result = 1;
        sndPlaySequence(1, 1, 2);
    } else result = 0;
    return result;
}

/* NON_MATCHING: fldPauseMenuInit - Position-loop pointers and branch form differ after indexed, iterator and not-equal termination probes. */
void fldPauseMenuInit(fldPauseMenuWork *work)
{
    s32 menuMode = lbl_80310A1C.menuMode;
    s32 optionIndex, selectionInitialized;
    s16 *enabled;
    fldPauseMenuOffset *panelOffset;
    fldPauseMenuOffset *shadowOffset;
    switch (menuMode) {
    case 0:
        if (fldShipHasBridge() == 0) debugPrintf(fldPauseMenuNoBridgeFormat, (s32)lbl_80310A1C.shipIndex, menuMode);
        work->optionEnabled[0] = work->optionEnabled[1] = work->optionEnabled[2] = 1;
        work->enabledOptionCount = 3;
        break;
    case 1:
        work->optionEnabled[0] = 1; work->optionEnabled[1] = 0; work->optionEnabled[2] = 1;
        work->enabledOptionCount = 2;
        break;
    case 2:
        if (fldShipHasBridge() == 0) debugPrintf(fldPauseMenuNoBridgeFormat, (s32)lbl_80310A1C.shipIndex, menuMode);
        work->optionEnabled[0] = 0; work->optionEnabled[1] = 1; work->optionEnabled[2] = 0;
        work->enabledOptionCount = 1;
        break;
    default: debugPrintf(fldPauseMenuInvalidModeFormat, menuMode); break;
    }
#ifdef PORT_GUEST
    /* Draw and input already walk enabled slots. Keep Bridge and Save at 1 and 2. */
    if (work->optionEnabled[0] && port_bottom_on_sky()) {
        work->optionEnabled[0] = 0;
        work->enabledOptionCount--;
    }
#endif
    work->selectionIndex = 0;
    work->chosenOption = 0;
    selectionInitialized = 0;
    enabled = work->optionEnabled;
    panelOffset = work->panelOffsets;
    shadowOffset = work->shadowOffsets;
    for (optionIndex = 0; optionIndex != 3; optionIndex++, enabled++, panelOffset++, shadowOffset++) {
        if (selectionInitialized == 0 && *enabled != 0) {
            panelOffset->x = -3.0f; panelOffset->y = -6.0f;
            shadowOffset->x = fldPauseMenuUnitValue[0]; shadowOffset->y = 2.0f;
            selectionInitialized++;
        } else panelOffset->x = panelOffset->y = shadowOffset->x = shadowOffset->y = 0.0f;
    }
    lbl_80311A14[lbl_8034757C].downHoldFrames = lbl_80311A14[lbl_8034757C].upHoldFrames = 0;
    work->alpha = 0.0f;
}

void fldPauseMenuCaptureBackground(void)
{
    gfxCaptureFrameToTexture();
    texDrawScreenCapture(-2.92f, fldPauseMenuUnitValue[0]);
}

void fldPauseMenuUpdateTask(UnkTask *task)
{
    fldPauseMenuWork *work = task->unk24;
    s32 drawBackground = 1, drawOptions = 1;
    s32 result;
    if (lbl_803475D8 != 0) task->unk19[0] = 9;
    switch (task->unk19[0]) {
    case 0: case 254:
        taskSetPriorityLimit(task->unk14);
        fldPauseMenuInit(task->unk24);
        sndScaleAllSequenceVolumes(-31);
        if (fldPauseMenuOpenMode[0] != 0) { work->chosenOption = 0; task->unk19[0] = 2; break; }
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        fldPauseMenuAnimateSelection(work);
        result = fldPauseMenuUpdateInput(work);
        if (result != 0) task->unk19[0] = result < 0 ? 6 : 2;
        break;
    case 2:
        fadeStartOut(fldPauseMenuFadeConstants[0]);
        task->unk19[0] = 3;
        break;
    case 3:
        if (lbl_80347508 != 0) break;
        drawBackground = 0; drawOptions = 0;
        if (work->chosenOption == 0) { worldMapCreateTask(); task->unk19[0] = 4; }
        else if (work->chosenOption == 1) { fldShipEnterBridge(); task->unk19[0] = 9; }
        else { task->unk19[0] = 8; mapRequestSaveMenuFromPause(); }
        break;
    case 4:
        drawBackground = 0; drawOptions = 0;
        if (worldMapActive == 0) {
            fadeStartIn(fldPauseMenuFadeConstants[0]);
            work->alpha = 0.0f;
            task->unk19[0] = 5;
        }
        break;
    case 5:
        drawOptions = 0;
        if (lbl_80347508 == 0) task->unk19[0] = 9;
        break;
    case 6:
        task->unk19[0] = 7;
        /* fall through */
    case 7:
        work->alpha -= 0.33333334f;
        if (0.0f >= work->alpha) task->unk19[0] = 9;
        break;
    case 8:
        if (lbl_803473B4 != 0) { drawOptions = 0; drawBackground = 0; break; }
        /* fall through */
    default:
        taskSetPriorityLimit(0x7FFFFFFF);
        lbl_803473E8 = 1; lbl_80347444 = 0;
        sndApplyStoredSeqVolumes();
        task->unk18 |= 0x40;
        return;
    }
    if (drawBackground != 0) texDrawScreenCapture(-2.92f, 0.5f * (fldPauseMenuUnitValue[0] - work->alpha) + 0.5f);
    if (drawOptions != 0) fldPauseMenuDraw(work);
    cameraRequestHoldCurrentPose();
}

BOOL fldPauseMenuTryOpen(s32 openMapDirectly)
{
    BOOL result = 0;
    UnkTask *task;
#ifdef PORT_GUEST
    if (openMapDirectly && port_bottom_on_sky()) return 0;
#endif
    if (lbl_803473DC == 0 && !(lbl_80310B3C.unk84 & 0x80000000) &&
        lbl_803473E4 == 0 && lbl_80347444 == 0 && texFindTextureById(0x1869E) != 0 &&
        mapTryScheduleCallback(fldPauseMenuCaptureBackground, 0) != 0) {
        task = taskCreateAfterParentWithWork(lbl_803475A0, fldPauseMenuUpdateTask, 0x44);
        if (task != 0) {
            task->unk24 = task->unk28;
            lbl_803473E8 = 0;
            lbl_80347444 = 1;
            fldPauseMenuOpenMode[0] = openMapDirectly;
            result = 1;
        }
    }
    return result;
}

__declspec(section ".sdata2") const f32 fldPauseMenuFadeConstants[2] = {15.0f, 0.0f};

#pragma dont_inline reset
