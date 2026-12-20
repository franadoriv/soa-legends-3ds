#include "game/field/minimap.h"

#pragma dont_inline on

/* [V] Full bodies and owned metadata checked in 800E1A24-800E3594.
 * [I] Typed views and repeated helper boundaries are reconstructed. */
extern struct { u32 unk0, unk4, pressedButtons; } *lbl_80311A60[];
extern u32 lbl_80310B3C[];
extern s32 lbl_803473A4;
extern mapMinimapWork *lbl_80347450;
extern void debugPrintf(const char *, ...);
extern void texLoadTexList(mapMinimapTextureList *);
extern void texListRelease(mapMinimapTextureList *, s32);
extern void fn_80299040(mapMinimapTextureList *);
extern void fn_80297864(s32, void *);
extern void fn_80297CC0(s32, void *, s32, s32);
extern void *fn_801E1C7C(u32);
extern void *fn_801E1A74(s32, u32);
extern void memFree(void *);
extern void memCopy(void *, void *, u32);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern s32 msgWindowIsActive(void);
extern UnkTask *mldFindTaskById(s32);
extern f32 fldPlayerGetEyeHeight(void);
extern s32 fldPlayerGetStateCategory(void);
extern void actorDrawMotion(mapMinimapWork *);
extern void drawSolidColorRect2D(u32, s32, s32, s32, s32, f32);
typedef struct mapMinimapMatrix { f32 elements[4][4]; } mapMinimapMatrix;
extern void njUnitMatrix(mapMinimapMatrix *);
extern void njRotateXYZ(mapMinimapMatrix *, s32, s32, s32);
extern void njCalcVector(mapMinimapMatrix *, mapMinimapVector *, mapMinimapVector *);
extern f32 priorityToDepth(f32);
extern void spriteDrawTile(mapMinimapSpriteDraw *, s32, s32, f32);
extern void actorPushDrawState(mapMinimapWork *);
extern void fn_80291428(s32);
extern void fn_802913E8(s32, s32);
extern void fn_802911CC(mapMinimapTexturedRect *, f32);
extern void fn_80291424(void);
extern void drawStatePop(void *);

#ifdef PORT_GUEST
/* The port shows the minimap on the 3DS's bottom screen instead (port/host/bottom_minimap.c): the game tells it what
 * it would draw and draws nothing of it on the top screen. */
extern s32 port_minimap_below(void);
extern void port_minimap_shown(mapMinimapWork *work, f32 arrowX, f32 arrowY, s32 arrowAngle, f32 markerX, f32 markerY);
extern void port_minimap_held(void);
extern void port_minimap_dot(f32 x, f32 y, u32 color);
/* When it stays on the top screen (the bottom map off), the minimap goes to the right edge of the port's wider picture,
 * as far in from it as the console put it from its own (port/host/gfx_fifo.c port_hud_anchor). */
extern void port_hud_anchor(s32 percent);
static void minimapArrowPlace(mapMinimapWork *work, f32 *outX, f32 *outY, s32 *outAngle);
#endif

const char mapMinimapRegistryFullMessage[] = "kmap is too many !!";
const char mapMinimapRegistryMissingMessage[] = "kmap is not found !!";
const char mapMinimapSelectionErrorMessage[] = "Chgkmap Error %d";
mapMinimapSpriteTile mapMinimapPlayerArrowTile = {{16, 16, 8, 4, 0, 0, 255, 255, 2, 0, 0, 0}};
mapMinimapWork *mapMinimapRevealMaps[10];
struct { mapMinimapVector position; u32 unkC; } mapMinimapMarker;
s32 mapMinimapRevealMapCount;
u32 mapMinimapMarkerColor;
s32 mapMinimapMarkerSetFlag;
UnkTask *mapMinimapActiveTask;
struct { u16 mapId; u8 unk2[6]; } mapMinimapSelection;

#define parameter(work, index) ((work)->resource->parameters->count > (index) ? (work)->resource->parameters->values[index] : 0)

void mapPollMinimapToggle(void)
{
    if (mapMinimapRevealMapCount != 0 && (lbl_80311A60[0]->pressedButtons & 0x1000)) lbl_803473A4 = ~lbl_803473A4;
}

#define tile_index(x, y, width) (((x) / 4) * 16 + ((width) * 4) * ((y) / 4) + ((y) % 4) * 4 + (x) % 4)

/* NON_MATCHING: mapRevealMarkedCells - Seven bit/local/coordinate/cursor forms preserve the full 16x16 gated tiled copy. Defined word arithmetic removes signed overflow while retaining signed coordinate division/remainders; the direct bit test, index grouping and eightfold copy register/scheduling remain different. */
void mapRevealMarkedCells(mapMinimapWork *work)
{
    mapMinimapTextureBody *texture = work->textureBody;
    register u32 bit = parameter(work, 15);
    s32 cellPixels = texture->width >> 4;
    s32 row, col, y, x;
    for (row = 0; row < 16; row++) {
        for (col = 0; col < 16; col++, bit++) {
            u8 revealed = (lbl_80310B3C[bit >> 5] & (1U << (bit & 31))) != 0;
            if (revealed) {
                for (y = 0; y < cellPixels; y++) {
                    for (x = 0; x < cellPixels; x++) {
                        /* [V] Reference coordinates and addresses use wrapping words,
                         * but divide/remainder interpret each coordinate as signed. */
                        s32 pixelX = (s32)((u32)x + (u32)col * (u32)cellPixels);
                        s32 pixelY = (s32)((u32)y + (u32)row * (u32)cellPixels);
                        u32 index = (u32)(pixelX / 4) * 16U +
                                    texture->width * 4U * (u32)(pixelY / 4) +
                                    (u32)(pixelY % 4) * 4U + (u32)(pixelX % 4);
                        work->revealedPixels[index] = work->sourcePixels[index];
                    }
                }
            }
        }
    }
}

#define mark_cell(work, inputX, inputY) do { \
    s32 x = (inputX), y = (inputY); u32 word, bit; \
    if (x < 0) x = 0; else if (x > 15) x = 15; \
    if (y < 0) y = 0; else if (y > 15) y = 15; \
    word = x + y * 16 + parameter(work, 15); \
    bit = x + y * 16 + parameter(work, 15); \
    lbl_80310B3C[word >> 5] |= 1U << (bit & 31); \
} while (0)

/* [V] Repeated projection/rotation sequence in 800E1E9C and 800E3058. */
#define PROJECT_POSITION(work, local, rotated, matrix, centerX, centerY) \
    mapProjectWorldToMapPos(parameter(work, 13), work, &(local).x, &(local).z, \
        lbl_80347450->position.x, lbl_80347450->position.y, lbl_80347450->position.z); \
    centerX = 64.0f + (f32)parameter(work, 10); \
    centerY = 64.0f + (f32)parameter(work, 11); \
    (local).x -= centerX; (local).y = 0.0f; (local).z -= centerY; \
    { u32 angle = parameter(work, 14); \
      njUnitMatrix(&(matrix)); \
      njRotateXYZ(&(matrix), 0, (s32)(182.04445f * (f32)angle), 0); } \
    njCalcVector(&(matrix), &(local), &(rotated))

/* NON_MATCHING: mapRevealMinimapNearPlayer - projected float temporaries and repeated clamped-cell bit updates allocate differently. */
s32 mapRevealMinimapNearPlayer(mapMinimapWork *work)
{
    mapMinimapMatrix matrix;
    mapMinimapVector rotated, local;
    f32 centerX, centerY, x, y;
    s32 right, bottom, left, top;
    PROJECT_POSITION(work, local, rotated, matrix, centerX, centerY);
    x = rotated.x + centerX; y = rotated.z + centerY;
    x -= (f32)parameter(work, 10); y -= (f32)parameter(work, 11);
    right = (s32)(1.0f + x) / 8; bottom = (s32)(1.0f + y) / 8;
    mark_cell(work, right, bottom);
    top = (s32)(y - 5.0f) / 8; mark_cell(work, right, top);
    left = (s32)(x - 5.0f) / 8; mark_cell(work, left, bottom);
    mark_cell(work, left, top);
    mapRevealMarkedCells(work);
    return 1;
}

#define upload_map(work) do { \
    fn_80299040((work)->resource->textures); \
    fn_80297CC0(1, (work)->revealedPixels, (work)->textureOffsetOrHistoryCount, (work)->textureBytesOrHistoryCursor); \
} while (0)

/* NON_MATCHING: kmap - repeated fill loop, registration scans and saved temporaries schedule differently. */
void kmap(UnkTask *task)
{
    mapMinimapWork *work = task->unk24;
    switch (task->unk19[0]) {
    case 0: case 254:
        task->unk20 = -1.0799999f;
        if (work->resource->textures != 0) {
            u32 textureBytes;
            texLoadTexList(work->resource->textures);
            work->textureBody = &((mapMinimapTextureStorage *)work->resource->textures->entries->baseTextureReference->storage)->body;
            textureBytes = ((mapMinimapTextureSizeView *)work->resource->textures->entries->revealTextureReference->storage)->byteSize;
            if (work->resource->textures->count > 2) {
                if (textureBytes < work->textureBody->width * work->textureBody->height * 2) work->revealedPixels = 0;
                else {
                    s32 blockCount;
                    u32 fillWord0, fillWord1, *fillCursor;
                    work->revealedPixels = fn_801E1C7C(textureBytes);
                    fn_80299040(work->resource->textures);
                    fn_80297864(1, work->revealedPixels);
                    work->textureBytesOrHistoryCursor = textureBytes;
                    work->sourcePixels = fn_801E1C7C(textureBytes);
                    memCopy(work->sourcePixels, work->revealedPixels, textureBytes);
                    blockCount = (s32)textureBytes / 8;
                    fillCursor = (u32 *)work->revealedPixels; fillWord0 = fillCursor[0]; fillWord1 = fillCursor[1];
                    while (blockCount-- > 0) { fillCursor[0] = fillWord0; fillCursor[1] = fillWord1; fillCursor += 2; }
                    mapRevealMarkedCells(work); upload_map(work);
                }
                {
                    s32 slot;
                    for (slot = 0; slot < 10; slot++) {
                        if (mapMinimapRevealMaps[slot] == 0) { mapMinimapRevealMaps[slot] = work; mapMinimapRevealMapCount++; break; }
                    }
                    if (slot == 10) debugPrintf(mapMinimapRegistryFullMessage);
                }
            } else work->historyBuffer = 0;
        } else { work->historyBuffer = 0; work->sourcePixels = 0; }
        task->unk19[0] = 1; break;
    case 1:
        if (mapMinimapSelection.mapId != work->objectId || lbl_80347450 == 0) break;
        task->unk19[0] = 2;
    case 2:
        if (lbl_80347450 != 0 && !(lbl_80310B3C[0x22] & 0x40) && msgWindowIsActive() != 1 &&
            mapMinimapSelection.mapId == work->objectId) {
            f32 layer;
#ifdef PORT_GUEST
            s32 below = port_minimap_below();
            if (!below) port_hud_anchor(100);
#else
            const s32 below = 0;
#endif
            for (layer = 0.0f; layer < 2.0f; layer += 1.0f) {
                if (layer == 1.0f && work->sourcePixels != 0 && work->revealedPixels != 0 && mapRevealMinimapNearPlayer(work) == 1)
                    upload_map(work);
                if (lbl_803473A4 == 0 && !below) mapDrawMinimapLayer(work, (s32)layer, layer / 100.0f);
            }
            mapMinimapActiveTask = task;
            if (lbl_803473A4 == 0) {
                f32 x, y;
                if (!below) mapDrawMinimapPlayerArrow(work, 0.02f);
                mapProjectWorldToMapPos(parameter(work, 13), mapMinimapActiveTask->unk24, &x, &y,
                    mapMinimapMarker.position.x, mapMinimapMarker.position.y, mapMinimapMarker.position.z);
#ifdef PORT_GUEST
                if (below) {
                    f32 arrowX, arrowY;
                    s32 arrowAngle;
                    minimapArrowPlace(work, &arrowX, &arrowY, &arrowAngle);
                    port_minimap_shown(work, arrowX, arrowY, arrowAngle, x, y);
                } else
#endif
                drawSolidColorRect2D(mapMinimapMarkerColor, (s32)(x - 2.0f), (s32)(y - 2.0f),
                    (s32)(2.0f + x), (s32)(2.0f + y), 0.55f);
            }
#ifdef PORT_GUEST
            if (!below) port_hud_anchor(0);
#endif
        } else {
#ifdef PORT_GUEST
            /* while a dialogue or an event hides the map, the bottom screen keeps it */
            if (lbl_80347450 != 0 && mapMinimapSelection.mapId == work->objectId && lbl_803473A4 == 0 &&
                port_minimap_below())
                port_minimap_held();
#endif
            if (mapMinimapActiveTask == task) mapMinimapActiveTask = 0;
        }
        break;
    case 255:
        if (work->resource->textures != 0) texListRelease(work->resource->textures, 0);
        /* [V] The original then dereferences this resource unconditionally. */
        if (work->resource->textures->count > 2 && work->revealedPixels != 0) {
            s32 slot;
            for (slot = 0; slot < 10; slot++) {
                if (mapMinimapRevealMaps[slot] == work) { mapMinimapRevealMaps[slot] = 0; mapMinimapRevealMapCount--; break; }
            }
            if (slot == 10) debugPrintf(mapMinimapRegistryMissingMessage);
        }
        if (work->revealedPixels != 0) memFree(work->revealedPixels);
        if (work->sourcePixels != 0) memFree(work->sourcePixels);
        mapReleaseTaskRecordAndCollider(task); break;
    }
}

void mapSetMinimapMarker(mapMinimapVector *position, mapMinimapColorComponents *color)
{
    u32 packedColor;
    mapMinimapMarker.position.x = position->x; mapMinimapMarker.position.y = position->y; mapMinimapMarker.position.z = position->z;
    packedColor = 0xFF000000 | ((color->red & 255) << 16) | ((color->green & 255) << 8) | (color->blue & 0xFF0000);
    mapMinimapMarkerSetFlag = 1;
    mapMinimapMarkerColor = packedColor;
}

void mapSelectMinimap(s32 mapId)
{
    UnkTask *task = mldFindTaskById(mapId);
    mapMinimapWork *work;
    if (task == 0) debugPrintf(mapMinimapSelectionErrorMessage, mapId);
    /* [V] The original continues after this diagnostic without a null guard. */
    work = task->unk24;
    if (work->resource->textures->count > 2 && work->revealedPixels != 0) { mapRevealMarkedCells(work); upload_map(work); }
    mapMinimapSelection.mapId = mapId; mapMinimapMarkerSetFlag = 0;
}

/* NON_MATCHING: kmodel - history loop and alpha/rectangle conversion temporaries allocate differently. */
void kmodel(UnkTask *task)
{
    mapMinimapWork *work = task->unk24;
    switch (task->unk19[0]) {
    case 0: case 254:
        if (work->resource->textures != 0) texLoadTexList(work->resource->textures);
        work->textureOffsetOrHistoryCount = 0; work->textureBytesOrHistoryCursor = 0; work->historyBuffer = fn_801E1A74(1, 0x24);
        work->trailAlpha = 1.0f; work->trailAlphaStep = -0.05f; task->unk19[0] = 1;
    case 1:
        if (lbl_80347450 != 0 && mapMinimapActiveTask != 0 && !(lbl_80310B3C[0x22] & 0x40) && msgWindowIsActive() != 1) {
            mapMinimapVector *positions = work->historyBuffer;
            f32 height = fldPlayerGetEyeHeight();
            s32 slot;
            if ((lbl_80311A60[0]->pressedButtons & 0x200) && fldPlayerGetStateCategory() == 0) {
                mapMinimapVector *history = positions;
                history[work->textureBytesOrHistoryCursor].x = lbl_80347450->position.x;
                history[work->textureBytesOrHistoryCursor].y = lbl_80347450->position.y;
                history[work->textureBytesOrHistoryCursor].z = lbl_80347450->position.z;
                if (++work->textureBytesOrHistoryCursor >= 3) work->textureBytesOrHistoryCursor = 0;
                if (++work->textureOffsetOrHistoryCount > 3) work->textureOffsetOrHistoryCount = 3;
            }
            for (slot = 0; slot < work->textureOffsetOrHistoryCount; slot++, positions++) {
                f32 x, y;
                work->position.x = positions->x; work->position.y = 2.0f + (height + positions->y); work->position.z = positions->z;
                actorDrawMotion(work);
                mapProjectWorldToMapPos(parameter(work, 13), mapMinimapActiveTask->unk24, &x, &y,
                    work->position.x, work->position.y, work->position.z);
#ifdef PORT_GUEST
                if (port_minimap_below()) port_minimap_dot(x, y, ((u32)(255.0f * work->trailAlpha) << 24) | 0xFFFFFF);
                else {
                    port_hud_anchor(100);
                    drawSolidColorRect2D(((u32)(255.0f * work->trailAlpha) << 24) | 0xFFFFFF,
                        (s32)(x - 2.0f), (s32)(y - 2.0f), (s32)(2.0f + x), (s32)(2.0f + y), 0.55f);
                    port_hud_anchor(0);
                }
#else
                drawSolidColorRect2D(((u32)(255.0f * work->trailAlpha) << 24) | 0xFFFFFF,
                    (s32)(x - 2.0f), (s32)(y - 2.0f), (s32)(2.0f + x), (s32)(2.0f + y), 0.55f);
#endif
            }
            work->trailAlpha += work->trailAlphaStep;
            if (work->trailAlpha < 0.3f) { work->trailAlpha = 0.3f; work->trailAlphaStep = -work->trailAlphaStep; }
            else if (work->trailAlpha > 1.0f) { work->trailAlpha = 1.0f; work->trailAlphaStep = -work->trailAlphaStep; }
        }
        break;
    case 255:
        memFree(work->historyBuffer);
        if (work->resource->textures != 0) texListRelease(work->resource->textures, 0);
        mapReleaseTaskRecordAndCollider(task); break;
    }
}

void mapProjectWorldToMapPos(s32 mode, mapMinimapWork *work, f32 *outX, f32 *outY, f32 x, f32 y, f32 z)
{
    f32 originX = (s32)(parameter(work, 10) + parameter(work, 8));
    f32 originY = (s32)(parameter(work, 11) + parameter(work, 9));
    if (mode == 0) { *outX = originX + x / (f32)parameter(work, 12); *outY = originY + z / (f32)parameter(work, 12); }
    else if (mode == 1) { *outX = originX + x / (f32)parameter(work, 12); *outY = originY - y / (f32)parameter(work, 12); }
    else if (mode == 2) { *outX = originX + z / (f32)parameter(work, 12); *outY = originY - y / (f32)parameter(work, 12); }
    else if (mode == 3) { *outX = originX - z / (f32)parameter(work, 12); *outY = originY - y / (f32)parameter(work, 12); }
    else if (mode == 4) { *outX = originX - z / (f32)parameter(work, 12); *outY = originY - y / (f32)parameter(work, 12); }
}

/* NON_MATCHING: mapDrawMinimapPlayerArrow - rotated-coordinate and descriptor temporaries schedule differently. */
void mapDrawMinimapPlayerArrow(mapMinimapWork *work, f32 depth)
{
    mapMinimapMatrix matrix;
    mapMinimapSpriteDraw draw;
    mapMinimapVector rotated, local;
    f32 centerX, centerY, x, y;
    PROJECT_POSITION(work, local, rotated, matrix, centerX, centerY);
    x = rotated.x + centerX; y = rotated.z + centerY;
    draw.angle = 0x8000 - (u16)lbl_80347450->yaw;
    draw.angle -= (s32)(182.04445f * (f32)parameter(work, 14));
    draw.angle &= 0xFFFF;
    if (parameter(work, 13) == 1) draw.angle = draw.angle < 0x8000 ? 0x4000 : -0x4000;
    else if (parameter(work, 13) == 2) draw.angle = draw.angle >= 0x4000 && draw.angle <= 0xC000 ? 0x4000 : -0x4000;
    else if (parameter(work, 13) == 3) draw.angle = draw.angle < 0x8000 ? -0x4000 : 0x4000;
    else if (parameter(work, 13) == 4) draw.angle = draw.angle >= 0x4000 && draw.angle <= 0xC000 ? -0x4000 : 0x4000;
    draw.textureList = work->resource->textures; draw.sprite = &mapMinimapPlayerArrowTile;
    draw.scaleX = 1.0f; draw.scaleY = 1.0f; draw.x = x; draw.y = y;
    spriteDrawTile(&draw, 0, 0x21, priorityToDepth(-1.0799999f + depth));
}

#ifdef PORT_GUEST
/* mapDrawMinimapPlayerArrow's place and angle, the same arithmetic, for the port's bottom screen. */
static void minimapArrowPlace(mapMinimapWork *work, f32 *outX, f32 *outY, s32 *outAngle)
{
    mapMinimapMatrix matrix;
    mapMinimapVector rotated, local;
    f32 centerX, centerY;
    s32 angle;
    PROJECT_POSITION(work, local, rotated, matrix, centerX, centerY);
    *outX = rotated.x + centerX; *outY = rotated.z + centerY;
    angle = 0x8000 - (u16)lbl_80347450->yaw;
    angle -= (s32)(182.04445f * (f32)parameter(work, 14));
    angle &= 0xFFFF;
    if (parameter(work, 13) == 1) angle = angle < 0x8000 ? 0x4000 : -0x4000;
    else if (parameter(work, 13) == 2) angle = angle >= 0x4000 && angle <= 0xC000 ? 0x4000 : -0x4000;
    else if (parameter(work, 13) == 3) angle = angle < 0x8000 ? -0x4000 : 0x4000;
    else if (parameter(work, 13) == 4) angle = angle >= 0x4000 && angle <= 0xC000 ? -0x4000 : 0x4000;
    *outAngle = angle;
}
#endif

const f32 mapMinimapLayerExtent[2] = {128.0f, 0.0f};
void mapDrawMinimapLayer(mapMinimapWork *work, s32 layer, f32 depth)
{
    mapMinimapTexturedRect rect;
    actorPushDrawState(work); fn_80299040(work->resource->textures); fn_80291428(1); fn_802913E8(layer, -1);
    rect.x = (f32)parameter(work, 10); rect.y = (f32)parameter(work, 11);
    rect.right = mapMinimapLayerExtent[0] + rect.x; rect.bottom = mapMinimapLayerExtent[0] + rect.y;
    rect.u = 0.0f; rect.v = 0.0f; rect.rightU = 1.0f; rect.bottomV = 1.0f;
    fn_802911CC(&rect, priorityToDepth(-1.0799999f + depth)); fn_80291424(); drawStatePop(0);
}

void fn_800E3540(void) { }
void mapClearMinimapSelection(void) { mapMinimapSelection.mapId = 0; mapMinimapMarkerSetFlag = 0; }
void mapInitMinimap(void)
{
    s32 slot;
    for (slot = 0; slot < 9; slot++) mapMinimapRevealMaps[slot] = 0;
    mapMinimapSelection.mapId = 0; mapMinimapMarkerSetFlag = 0; mapMinimapRevealMapCount = 0;
    mapMinimapRevealMaps[9] = 0;
}
