#include "game/graphics/graphics_helpers.h"
#include "game/controller.h"
#include "game/field/fld_screen_transition.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

#pragma common off
#pragma explicit_zero_data off
#pragma fp_contract off

extern const f32 lbl_8034BE10, lbl_8034BE14, lbl_8034BE18, lbl_8034BE1C;
extern const f32 lbl_8034BE28, lbl_8034BE2C, lbl_8034BE38, lbl_8034BE3C, lbl_8034BE40;
extern const char lbl_8034BE48[], lbl_802C4490[], lbl_802C44A8[];
extern UnkTask *lbl_803475A8;
extern s32 lbl_803473C4, lbl_80347508, lbl_80347534, lbl_80347538, lbl_80347540;
extern UnkControllerState *lbl_80311A60[];
extern gfxTextureVertex lbl_80311D90[4];
extern f32 lbl_80311DF0[3];
extern spriteImage titleNewGameImage, titleNewGameCursorImage, titleContinueCursorImage, titleContinueImage;
extern lightParamSet lbl_8030E830, lbl_80311E00[8];

titleLoadMenuState *titleLoadMenuWork;
UnkTask *titleLoadMenuTask;
u32 titleMenuSoundHandle;
titleMenuState *titleMenuWork;
UnkTask *titleMenuTasks[2];
u32 lightStackDepth[2];

const f32 titleLoadMenuFadeFrames[2] = {10.0f, 0.0f};
const f32 titleMenuZero[1] = {0.0f};
const f32 titleMenuFullIntensity[1] = {1.0f};
const f32 titleMenuDisabledBrightness[1] = {0.7f};
const f32 titleMenuDrawPriority[1] = {-1.001f};
const f32 lightZero[1] = {0.0f};
const f32 gfxRadiansToAngleUnits[1] = {10430.381f};
const f32 lightDefaultSentinel[1] = {3.4028235e38f};
const f32 lbl_8034BE74[1] = {2.0f};
const f32 lbl_8034BE78[1] = {10.0f};
const f32 lightUnitIntensity[1] = {1.0f};
const f32 lightDefaultAmbientIntensity[1] = {0.2f};
const f32 lightBrightnessOffset[1] = {256.0f};
const f32 lightBrightnessScale[1] = {128.0f};
const f32 lightRgbChannelCount[1] = {3.0f};
const f32 lightMaxBrightnessLevel[1] = {255.0f};
const f32 lbl_8034BE94[1] = {0.4f};
const f32 lbl_8034BE98[2] = {-1.0f, 0.0f};

extern void *memset(void *, s32, u32), *memcpy(void *, const void *, u32);
extern void *fn_801E1C7C(u32);
extern void memFree(void *), memCopy(void *, const void *, u32);
extern s32 imageIsValid(spriteImage *);
extern spriteTileGeometry *spriteAllocImageTiles(spriteImage *);
extern void spriteReleaseTiles(spriteTileGeometry *);
extern spriteDrawCommand *spriteAllocCommand(void);
extern void colorUnpackArgbScaled(u32, f32 *, f32, f32), colorScaleBrightnessAlpha(u32, u8 *, f32, f32);
extern void drawStateInitDefault(drawStateParams *);
extern s32 drawStatePush(drawStateParams *);
extern void drawStatePop(s32), gfxApplyDrawState(void);
extern void fn_8028A26C(u32), fn_8028A0F4(gfxColorVertex *, s32), fn_8028A268(void);
extern void njSetConstantMaterial(f32 *), spriteDrawTile(spriteDrawCommand *, u32, u32, f32);
extern f32 priorityToDepth(f32), fn_80291A5C(f32);
extern f64 atan2(f64, f64);
extern f32 __fmadds(f32, f32, f32), __fnmsubs(f32, f32, f32);
extern void fn_80299040(spriteTextureList **), fn_80297DC8(u32);
extern void fn_80291064(gfxTextureVertex *, s32, u32), fn_802911CC(f32 *, f32);
extern void fn_802913D4(u32), fn_802913E8(u32, u32), fn_80291424(void), fn_80291428(s32);
extern void fioChangeDir(const char *), fioChangeToRootDir(void), texEnsureScreenCapture(s32), texReleaseScreenCapture(void);
extern void fadeStartIn(f32), fadeStartOut(f32), fadeSetOpaque(void);
extern UnkTask *saveMenuCreateLoadTask(UnkTask *, s32);
extern s32 cardPollForSaveFile(void);
extern u32 sndPlaySequence(s32, s32, s32);
extern f32 titleDrawSpriteAndAdvanceDepth(spriteImage *, s32, s32, f32, f32, f32, f32);
extern void debugPrintf(const char *, ...);
extern void njCalcPoint(void *, gfxVector3 *, gfxVector3 *), njCalcVector(void *, gfxVector3 *, gfxVector3 *);
extern f32 njUnitVector(gfxVector3 *);
extern void fn_802A210C(f32, f32, f32), fn_802A20F4(f32, f32), fn_802A20DC(f32, f32, f32);
extern void fn_802A75C8(f32, f32, f32), fn_802A75B0(f32, f32), fn_802A7598(f32, f32, f32);
extern void fn_802871D8(f32, f32, f32), fn_8028B784(f32, f32, f32);
extern void fn_80287274(u32, u32), fn_8028B820(u32, u32), fn_802872C4(u32), fn_8028B870(u32);
extern void fn_8028708C(u32, f32, f32, f32), fn_8028B63C(u32, f32, f32, f32);
extern void fn_8028703C(u32, f32, f32, f32), fn_8028B5EC(u32, f32, f32, f32);
extern void fn_80286FEC(u32, f32, f32), fn_8028B59C(u32, f32, f32);
extern void fn_80287124(u32, f32, f32, f32), fn_8028B6D4(u32, f32, f32, f32);
extern void fn_801E74C4(void);
extern s32 fn_801CAE84(void (*)(void), s32);

static u32 packColor(const u8 *color)
{
    return ((u32)color[0] << 24) + ((u32)color[1] << 16) + ((u32)color[2] << 8) + color[3];
}

void polygonSetTriangle(gfxFlatPolygon *polygon, u32 color, f32 depth, f32 x0, f32 y0,
                 f32 x1, f32 y1, f32 x2, f32 y2)
{
    polygon->count = 3; polygon->depth = depth; polygon->mode = 1; polygon->color = color;
    polygon->x[0] = x0; polygon->y[0] = y0; polygon->x[1] = x1; polygon->y[1] = y1;
    polygon->x[2] = x2; polygon->y[2] = y2; polygon->x[3] = lbl_8034BE10; polygon->y[3] = lbl_8034BE10;
}

void polygonSetRect(gfxFlatPolygon *polygon, u32 color, f32 depth, f32 x, f32 y, f32 width, f32 height)
{
    f32 right, bottom;
    polygon->count = 4; right = x + width; bottom = y + height;
    polygon->depth = depth; polygon->mode = 1; polygon->color = color;
    polygon->x[0] = x; polygon->y[0] = y; polygon->x[1] = right; polygon->y[1] = y;
    polygon->x[2] = right; polygon->y[2] = bottom; polygon->x[3] = x; polygon->y[3] = bottom;
}

f32 drawFlatColorPolygon(gfxFlatPolygon *polygon)
{
    gfxColorVertex vertices[4];
    f32 z = priorityToDepth(polygon->depth);
    s32 count;
    if (polygon->count == 3) {
        count = 3;
        vertices[0].x = polygon->x[0]; vertices[0].y = polygon->y[0]; vertices[0].z = z; vertices[0].color = polygon->color;
        vertices[1].x = polygon->x[1]; vertices[1].y = polygon->y[1]; vertices[1].z = z; vertices[1].color = polygon->color;
        vertices[2].x = polygon->x[2]; vertices[2].y = polygon->y[2]; vertices[2].z = z; vertices[2].color = polygon->color;
    } else {
        count = 4;
        vertices[0].x = polygon->x[0]; vertices[0].y = polygon->y[0]; vertices[0].z = z; vertices[0].color = polygon->color;
        vertices[1].x = polygon->x[3]; vertices[1].y = polygon->y[3]; vertices[1].z = z; vertices[1].color = polygon->color;
        vertices[2].x = polygon->x[1]; vertices[2].y = polygon->y[1]; vertices[2].z = z; vertices[2].color = polygon->color;
        vertices[3].x = polygon->x[2]; vertices[3].y = polygon->y[2]; vertices[3].z = z; vertices[3].color = polygon->color;
    }
    fn_8028A26C(polygon->mode); fn_8028A0F4(vertices, count); fn_8028A268();
    return polygon->depth;
}

void panelSetPosition(spritePanel *panel, f32 x, f32 y) { panel->x = x; panel->y = y; }
void panelSetTextureRect(spritePanel *panel, f32 u, f32 v, f32 width, f32 height)
{ panel->u = u; panel->v = v; panel->width = width; panel->height = height; }

void panelInit(spritePanel *panel, f32 depth, f32 u, f32 v, f32 width, f32 height, f32 x, f32 y)
{
    panel->active = 1; panel->unk4 = lbl_8034BE14; panel->depth = depth; panel->rotation = lbl_8034BE10;
    panel->flags = 0; panel->blend = 0; panel->brightness = lbl_8034BE18; panel->alpha = lbl_8034BE18;
    panel->mode = 1; panel->color[0] = -1U; panel->color[1] = -1U; panel->color[2] = -1U; panel->color[3] = -1U;
    panel->u = u; panel->v = v; panel->width = width; panel->height = height; panel->x = x; panel->y = y;
}

/* NON_MATCHING: drawPanelSprite - Geometry and command stack layout changes instruction scheduling. */
void drawPanelSprite(spriteTextureList **textures, spritePanel *panel)
{
    drawStateParams state;
    spriteTileGeometry geometry;
    spriteDrawCommand command;
    f32 color[4];
    if (textures != 0 && panel->active != 0) {
        drawStateInitDefault(&state); state.attributeOrMask |= panel->flags;
        if (panel->blend != 0) { state.sourceBlend = 8; state.destinationBlend = 10; }
        drawStatePush(&state);
        geometry.width = (s16)panel->width; geometry.height = (s16)panel->height;
        geometry.pivotX = (s16)(panel->width * lbl_8034BE1C);
        geometry.pivotY = (s16)(panel->height * lbl_8034BE1C);
        geometry.u0 = (s16)panel->u; geometry.v0 = (s16)panel->v;
        geometry.u1 = (s16)(panel->u + panel->width); geometry.v1 = (s16)(panel->v + panel->height);
        geometry.textureIndex = 0; geometry.unk12 = 0;
        command.textures = textures; command.scaleX = lbl_8034BE18; command.scaleY = lbl_8034BE18;
        command.rotation = (s32)panel->rotation;
        command.x = __fmadds(panel->width, lbl_8034BE1C, panel->x);
        command.y = __fmadds(panel->height, lbl_8034BE1C, panel->y); command.geometry = &geometry;
        colorUnpackArgbScaled(panel->color[0], color, panel->brightness, panel->alpha); njSetConstantMaterial(color);
        spriteDrawTile(&command, 0, 0x23, priorityToDepth(panel->depth));
        drawStatePop(0); gfxApplyDrawState();
    }
}

/* NON_MATCHING: panelDrawCornerColors - pass 1: typed vertex array and four retained color results change stack/register allocation. */
void panelDrawCornerColors(spriteTextureList **textures, spritePanel *panel)
{
    drawStateParams state;
    gfxTextureVertex vertices[4];
    spriteTextureData *textureData;
    u8 rgba[4]; u32 topLeftColor, bottomLeftColor, topRightColor, bottomRightColor;
    f32 depth, z, inverseW, inverseH, x, y, right, bottom, u0, v0, u1, v1;
    if (textures != 0 && panel->active != 0) {
        drawStateInitDefault(&state); state.attributeOrMask |= panel->flags;
        if (panel->blend != 0) { state.sourceBlend = 8; state.destinationBlend = 10; }
        drawStatePush(&state); fn_80299040(textures);
        textureData = (*textures)->entries[0].texture->data; fn_80297DC8(textureData->handle);
        depth = panel->depth;
        colorScaleBrightnessAlpha(panel->color[0], rgba, panel->brightness, panel->alpha); topLeftColor = packColor(rgba);
        colorScaleBrightnessAlpha(panel->color[1], rgba, panel->brightness, panel->alpha); bottomLeftColor = packColor(rgba);
        colorScaleBrightnessAlpha(panel->color[2], rgba, panel->brightness, panel->alpha); topRightColor = packColor(rgba);
        colorScaleBrightnessAlpha(panel->color[3], rgba, panel->brightness, panel->alpha); bottomRightColor = packColor(rgba);
        z = priorityToDepth(depth); x = panel->x; y = panel->y;
        inverseW = lbl_8034BE18 / (f32)textureData->width; inverseH = lbl_8034BE18 / (f32)textureData->height;
        u0 = inverseW * panel->u; v0 = inverseH * panel->v;
        right = x + panel->width; u1 = inverseW * (panel->u + panel->width);
        bottom = y + panel->height; v1 = inverseH * (panel->v + panel->height);
        vertices[0].x = x; vertices[0].y = y; vertices[0].z = z; vertices[0].u = u0; vertices[0].v = v0; vertices[0].color = topLeftColor;
        vertices[1].x = x; vertices[1].y = bottom; vertices[1].z = z; vertices[1].u = u0; vertices[1].v = v1; vertices[1].color = bottomLeftColor;
        vertices[2].x = right; vertices[2].y = y; vertices[2].z = z; vertices[2].u = u1; vertices[2].v = v0; vertices[2].color = topRightColor;
        vertices[3].x = right; vertices[3].y = bottom; vertices[3].z = z; vertices[3].u = u1; vertices[3].v = v1; vertices[3].color = bottomRightColor;
        fn_80291064(vertices, 4, panel->mode); drawStatePop(0); gfxApplyDrawState();
    }
}

void spriteDrawWithBrightnessAlpha(spriteImage *image, f32 depth, f32 brightness, f32 alpha)
{
    spriteUvRect *uv;
    u32 savedColor; u8 rgba[4];
    spriteImageQuad *sprite;
    f32 z, rect[8], minimum;
    if (imageIsValid(image) != 0) {
        if (depth > lbl_8034BE28) depth = lbl_8034BE28;
        if (brightness < lbl_8034BE10) brightness = lbl_8034BE10;
        /* Preserve the original reload between the two lower-bound clamps. */
        minimum = *(const volatile f32 *)&lbl_8034BE10;
        if (alpha < minimum) alpha = minimum;
        if (lbl_8034BE18 < alpha) alpha = lbl_8034BE18;
        z = priorityToDepth(depth); sprite = image->sprite; savedColor = sprite->color; uv = &image->uv[sprite->uvIndex];
        colorScaleBrightnessAlpha(sprite->color, rgba, brightness, alpha); sprite->color = packColor(rgba);
        rect[0] = image->x + sprite->x0; rect[1] = image->y + sprite->y0;
        rect[2] = image->x + sprite->x1; rect[3] = image->y + sprite->y1;
        rect[4] = uv->u0; rect[5] = uv->v0; rect[6] = uv->u1; rect[7] = uv->v1;
        fn_802913D4(sprite->color); fn_802913E8(uv->texture, sprite->color); fn_802911CC(rect, z);
        sprite->color = savedColor;
    }
}

void fn_801D8080(void) { fn_80291424(); }

s32 texSelectTexlistIfLoaded(spriteTextureList **textures)
{
    s32 ready = 0;
    if (textures != 0 && *textures != 0 && (*textures)->entries[0].texture != 0 &&
        (*textures)->entries[0].texture->data != 0 && (*textures)->entries[0].texture->data->valid != 0) {
        fn_80299040(textures); fn_80291428(1); fn_802913E8(0, -1U); ready = 1;
    }
    return ready;
}

void spriteDrawRotated(spriteImage *image, s16 x, s16 y, u32 flags, u32 blend,
                 spriteTextureList **textures, f32 depth, f32 rotation, f32 brightness, f32 alpha)
{
    spriteTransformRequest *request = fn_801E1C7C(0xC);
    request->pivotX = x; request->pivotY = y; request->flags = 0x23; request->rotation = rotation;
    spriteDrawImageWithRequest(image, request, flags, blend, textures, depth, brightness, alpha);
    memFree(request);
}

/* NON_MATCHING: spriteDrawImageWithRequest - Typed geometry traversal changes instruction scheduling and registers. */
void spriteDrawImageWithRequest(spriteImage *image, spriteTransformRequest *request, u32 flags, u32 blend,
                 spriteTextureList **textures, f32 depth, f32 brightness, f32 alpha)
{
    spriteTileGeometry *geometry, *tile;
    spriteDrawCommand *command;
    drawStateParams state;
    u32 spriteIndex; f32 color[4];
    if (imageIsValid(image) != 0) {
        geometry = spriteAllocImageTiles(image); drawStateInitDefault(&state); state.attributeOrMask |= flags;
        if (blend == 1) { state.sourceBlend = 8; state.destinationBlend = 10; }
        drawStatePush(&state);
        if (depth > lbl_8034BE28) depth = lbl_8034BE28;
        if (brightness < lbl_8034BE10) brightness = lbl_8034BE10;
        if (alpha < lbl_8034BE10) alpha = lbl_8034BE10;
        if (lbl_8034BE18 < alpha) alpha = lbl_8034BE18;
        for (spriteIndex = 0, tile = geometry; spriteIndex < image->count; ++spriteIndex, ++tile) {
            command = spriteAllocCommand(); command->textures = textures; command->rotation = (s32)request->rotation;
            command->scaleX = lbl_8034BE18; command->scaleY = lbl_8034BE18; command->geometry = geometry;
            command->geometry->pivotX = request->pivotX; command->geometry->pivotY = request->pivotY;
            command->x = (image->x + image->sprite[spriteIndex].x0) + (f32)tile->pivotX;
            command->y = (image->y + image->sprite[spriteIndex].y0) + (f32)tile->pivotY;
            colorUnpackArgbScaled(image->sprite[spriteIndex].color, color, brightness, alpha); njSetConstantMaterial(color);
            spriteDrawTile(command, spriteIndex, request->flags, priorityToDepth(__fmadds(lbl_8034BE2C, (f32)(s32)spriteIndex, depth)));
        }
        drawStatePop(0); gfxApplyDrawState(); spriteReleaseTiles(geometry);
    }
}

/* NON_MATCHING: drawSpriteImage - pass 1: typed quad construction and early cleanup paths change register allocation; asymmetric x transforms retained. */
void drawSpriteImage(spriteImage *image, u32 flags, s32 blend, u32 mode, u32 transform,
                 spriteTextureList **textures, f32 depth, f32 unused, f32 brightness, f32 alpha)
{
    drawStateParams state;
    spriteImageQuad *sprite; spriteUvRect *uv; spriteTexture *texture;
    gfxTextureVertex *vertices = lbl_80311D90;
    u32 spriteIndex, savedColor; u8 rgba[4]; f32 horizontalBias, horizontalScale, z, left, right, top, bottom;
    if (imageIsValid(image) == 0) return;
    drawStateInitDefault(&state); state.attributeOrMask |= flags;
    switch (blend) {
    case 1: state.sourceBlend = 8; state.destinationBlend = 10; break;
    case 2: state.sourceBlend = 3; state.destinationBlend = 8; break;
    case 3: state.sourceBlend = 3; state.destinationBlend = 4; break;
    }
    drawStatePush(&state);
    if (depth > lbl_8034BE28) depth = lbl_8034BE28;
    if (brightness < lbl_8034BE10) brightness = lbl_8034BE10;
    if (alpha < lbl_8034BE10) alpha = lbl_8034BE10;
    if (lbl_8034BE18 < alpha) alpha = lbl_8034BE18;
    if (textures == 0) { drawStatePop(0); gfxApplyDrawState(); return; }
    fn_80299040(textures);
    for (spriteIndex = 0; spriteIndex < image->count; ++spriteIndex) {
        if (transform == 0) { horizontalBias = lbl_8034BE10; horizontalScale = lbl_8034BE18; }
        else { horizontalBias = lbl_8034BE3C; horizontalScale = lbl_8034BE40; }
        sprite = &image->sprite[spriteIndex]; uv = &image->uv[sprite->uvIndex];
        texture = (*textures)->entries[uv->texture].texture;
        if (texture == 0 || texture->data == 0) { drawStatePop(0); gfxApplyDrawState(); return; }
        savedColor = sprite->color; colorScaleBrightnessAlpha(savedColor, rgba, brightness, alpha); sprite->color = packColor(rgba);
        left = horizontalBias + (image->x + sprite->x0); top = image->y + sprite->y0;
        vertices[0].x = left; vertices[0].y = top; vertices[0].u = uv->u0; vertices[0].v = uv->v0;
        vertices[1].x = left; bottom = image->y + sprite->y1;
        vertices[1].y = bottom; vertices[1].u = uv->u0; vertices[1].v = uv->v1;
        right = horizontalScale * (image->x + sprite->x1);
        vertices[2].x = right; vertices[2].y = top; vertices[2].u = uv->u1; vertices[2].v = uv->v0;
        vertices[3].x = right; vertices[3].y = bottom; vertices[3].u = uv->u1; vertices[3].v = uv->v1;
        z = priorityToDepth(__fmadds(lbl_8034BE38, (f32)(s32)spriteIndex, depth));
        vertices[0].x = __fmadds(vertices[0].x, horizontalScale, horizontalBias); vertices[0].z = z; vertices[0].color = sprite->color;
        vertices[1].x = __fmadds(vertices[1].x, horizontalScale, horizontalBias); vertices[1].z = z; vertices[1].color = sprite->color;
        vertices[2].x = __fmadds(vertices[2].x, horizontalScale, horizontalBias); vertices[2].z = z; vertices[2].color = sprite->color;
        vertices[3].x = __fmadds(vertices[3].x, horizontalScale, horizontalBias); vertices[3].z = z; vertices[3].color = sprite->color;
        fn_80297DC8((*textures)->entries[uv->texture].texture->data->handle);
        fn_80291064(vertices, 4, mode); sprite->color = savedColor;
    }
    drawStatePop(0); gfxApplyDrawState();
}

void spriteDrawImageDefaultTransform(spriteImage *image, u32 flags, s32 blend, u32 mode,
                 spriteTextureList **textures, f32 depth, f32 unused, f32 brightness, f32 alpha)
{ drawSpriteImage(image, flags, blend, mode, 0, textures, depth, unused, brightness, alpha); }

#pragma dont_inline on

void animStepLinearTween(animLinearTween *tween)
{
    u32 flags = tween->flags;
    u16 finished = 0;
    if (flags & 0x80) {
        tween->delay = 0; tween->flags &= ~0x81U; finished = 1;
    } else if (flags & 1) {
        if ((s32)tween->delay > 0) {
            tween->delay -= 1;
        } else if ((s32)tween->elapsed < (s32)tween->frames) {
            if (flags & 8) {
                tween->value[0] += tween->step[0]; tween->value[1] += tween->step[1];
                tween->value[2] += tween->step[2]; tween->value[3] += tween->step[3];
            } else {
                tween->value[0] -= tween->step[0]; tween->value[1] -= tween->step[1];
                tween->value[2] -= tween->step[2]; tween->value[3] -= tween->step[3];
            }
            tween->elapsed += 1;
        } else if (flags & 2) {
            if (!(flags & 4)) {
                tween->value[0] = tween->start[0]; tween->value[1] = tween->start[1];
                tween->value[2] = tween->start[2]; tween->value[3] = tween->start[3];
            } else if (flags & 8) tween->flags = flags & ~8U;
            else tween->flags = flags | 8;
            tween->elapsed = 0;
        } else {
            tween->flags = flags & ~1U; finished = 1;
        }
    }
    if (finished == 1) {
        tween->value[0] = tween->end[0]; tween->value[1] = tween->end[1];
        tween->value[2] = tween->end[2]; tween->value[3] = tween->end[3];
    }
}

/* NON_MATCHING: animInitTween4 - pass 1: two zero-frame forms leave the unsigned-to-float bias in a compiler pool instead of external lbl_8034BE20. */
void animInitTween4(animLinearTween *tween, u32 frames, u32 delay,
                 f32 start0, f32 start1, f32 start2, f32 start3, f32 end0, f32 end1, f32 end2, f32 end3)
{
    tween->elapsed = 0;
    if (frames == 0) tween->frames = 1;
    else tween->frames = frames;
    tween->delay = delay;
    tween->start[0] = start0; tween->value[0] = start0; tween->start[1] = start1; tween->value[1] = start1;
    tween->start[2] = start2; tween->value[2] = start2; tween->start[3] = start3; tween->value[3] = start3;
    tween->end[0] = end0; tween->end[1] = end1; tween->end[2] = end2; tween->end[3] = end3;
    /* [V] The original divides by the argument even when it is zero.
     * Floating division by zero is intentional; only stored frames is fixed. */
    tween->step[0] = (start0 - end0) / (f32)frames; tween->step[1] = (start1 - end1) / (f32)frames;
    tween->step[2] = (start2 - end2) / (f32)frames; tween->step[3] = (start3 - end3) / (f32)frames;
    tween->flags = 1;
}

/* NON_MATCHING: animInitLinear - pass 1: two zero-frame forms leave the unsigned-to-float bias in a compiler pool instead of external lbl_8034BE20. */
void animInitLinear(animLinearTween *tween, u32 frames, u32 delay, f32 start, f32 end)
{
    tween->elapsed = 0;
    if (frames == 0) tween->frames = 1;
    else tween->frames = frames;
    tween->delay = delay; tween->start[0] = start; tween->value[0] = start;
    tween->end[0] = end; tween->step[0] = (start - end) / (f32)frames;
    tween->step[1] = lbl_8034BE10; tween->step[2] = lbl_8034BE10; tween->step[3] = lbl_8034BE10;
    tween->flags = 1;
}

void titleCreateLoadMenuTask(void)
{
    titleLoadMenuTask = taskCreateAfterCurrent(lbl_803475A8, titleUpdateLoadMenuTask);
    titleLoadMenuTask->unk24 = fn_801E1C7C(0xC);
    ((titleLoadMenuState *)titleLoadMenuTask->unk24)->unk0[0] = 0;
    titleLoadMenuWork = titleLoadMenuTask->unk24;
    memset(titleLoadMenuWork, 0, 0xC);
}

void titleUpdateLoadMenuTask(UnkTask *unused)
{
    UnkTask *task = titleLoadMenuTask;
    switch (task->unk19[0]) {
    case 0: case 0xFE:
        fioChangeDir(lbl_8034BE48); texEnsureScreenCapture(0);
        titleLoadMenuWork->unk0[0] = 0; fadeSetOpaque(); task->unk19[0] = 3; break;
    case 1:
        fadeStartIn(titleLoadMenuFadeFrames[0]); task->unk19[0] = 2; break;
    case 2:
        if (lbl_80347508 != 1) task->unk19[0] = 3;
        break;
    case 3:
        saveMenuCreateLoadTask(lbl_803475A8, 1); task->unk19[0] = 4; break;
    case 4:
        if (lbl_803473C4 != 0) {
            if (lbl_803473C4 == 1) ((titleLoadMenuState *)task->unk24)->result = 0;
            else ((titleLoadMenuState *)task->unk24)->result = 1;
            task->unk19[0] = 7;
        }
        break;
    case 5:
        fadeStartOut(titleLoadMenuFadeFrames[0]); task->unk19[0] = 6; break;
    case 6:
        if (lbl_80347508 != 1) task->unk19[0] = 7;
        break;
    case 7:
        texReleaseScreenCapture(); fioChangeToRootDir(); task->unk19[0] = 8; break;
    case 8: case 0xFF:
        task->unk18 |= 0x40; break;
    }
}

s32 titleGetLoadMenuResult(void)
{
    if (titleLoadMenuTask->unk19[0] == 7) return ((titleLoadMenuState *)titleLoadMenuTask->unk24)->result;
    return -1;
}

void titleCloseMenu(void)
{
    if (titleMenuTasks[0] != 0) titleMenuTasks[0]->unk19[0] = 10;
}

void titleCreateMenuTask(void)
{
    titleMenuTasks[0] = taskCreateAfterCurrent(lbl_803475A8, titleUpdateMenuTask);
    titleMenuTasks[0]->unk24 = fn_801E1C7C(0x248);
    ((titleMenuState *)titleMenuTasks[0]->unk24)->unk0 = 0;
    titleMenuWork = titleMenuTasks[0]->unk24;
    memset(titleMenuWork, 0, 0x248);
}

void titleUpdateMenuTask(UnkTask *unused)
{
    UnkTask *task = titleMenuTasks[0];
    u16 shouldDraw = 1;
    switch (task->unk19[0]) {
    case 0: case 0xFE:
        titleInitMenuOptions(); task->unk19[0] = 1; shouldDraw = 0; break;
    case 1: case 3: case 4:
        task->unk19[0] = 5;
        /* fall through */
    case 5:
        if (titleUpdateMenuInput() >= 0) task->unk19[0] = 8;
        break;
    case 8: case 9:
        task->unk19[0] = 10; break;
    case 10:
        task->unk19[0] = 11; shouldDraw = 0; break;
    case 11: case 0xFF:
        task->unk18 |= 0x40; titleMenuTasks[0] = 0; shouldDraw = 0; break;
    default: shouldDraw = 0; break;
    }
    if (shouldDraw == 1) titleDrawMenuOptions();
    titleMenuWork->elapsedFrames += 1;
}

s32 titleGetMenuResult(void)
{
    if (titleMenuTasks[0]->unk19[0] == 10) return ((titleMenuState *)titleMenuTasks[0]->unk24)->selection;
    return ((titleMenuState *)titleMenuTasks[0]->unk24)->result;
}

/* NON_MATCHING: titleInitMenuOptions - Pass 2: five animation-loop literal relocations remain; named array loads change hoisting and registers after the permuter and three manual probes. */
void titleInitMenuOptions(void)
{
    s32 optionIndex;
    f32 start, end;
    titleMenuWork->unk0 = 0; titleMenuWork->selection = 0; titleMenuWork->unk2 = 0;
    titleMenuWork->saveAvailable = 0; titleMenuWork->extraOptionAvailable = 0; titleMenuWork->result = -1;
    titleMenuWork->unkC = -1; titleMenuWork->elapsedFrames = 0;
    start = titleMenuZero[0]; end = titleMenuFullIntensity[0];
    animInitTween4(&titleMenuWork->cursorAlpha, 10, 0, start, start, start, start, end, end, end, end);
    for (optionIndex = 0; optionIndex < 3; ++optionIndex) {
        animInitTween4(&titleMenuWork->optionAlpha[optionIndex], 10, 0, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        animInitTween4(&titleMenuWork->optionBrightness[optionIndex], 1, 0, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        lbl_80311DF0[optionIndex] = 1.0f;
    }
    if (cardPollForSaveFile() == 1) {
        titleMenuWork->saveAvailable = 1;
        animInitLinear(&titleMenuWork->optionBrightness[1], 1, 0, titleMenuFullIntensity[0], titleMenuFullIntensity[0]);
        lbl_80311DF0[1] = titleMenuFullIntensity[0];
        if (titleMenuWork->enabled[1] == 0) titleMenuWork->selection = 1;
        titleMenuWork->enabled[1] = 1;
    } else {
        titleMenuWork->saveAvailable = 0; titleMenuWork->enabled[1] = 0;
        animInitLinear(&titleMenuWork->optionBrightness[1], 1, 0, titleMenuDisabledBrightness[0], titleMenuDisabledBrightness[0]);
        lbl_80311DF0[1] = titleMenuDisabledBrightness[0];
    }
    if ((s32)titleMenuWork->saveAvailable == 1) titleMenuWork->selection = 1;
    titleMenuWork->extraOptionAvailable = 0; titleMenuWork->enabled[0] = 1;
#ifdef PORT_GUEST
    titleMenuWork->extraOptionAvailable = port_naval_offered(); /* the option the console never offers: "Naval Battles" */
#endif
    if ((s32)titleMenuWork->saveAvailable == 1) titleMenuWork->enabled[1] = 1;
    else {
        titleMenuWork->enabled[1] = 0;
        animInitLinear(&titleMenuWork->optionBrightness[1], 1, 0, titleMenuDisabledBrightness[0], titleMenuDisabledBrightness[0]);
        lbl_80311DF0[1] = titleMenuDisabledBrightness[0];
    }
    if ((s32)titleMenuWork->extraOptionAvailable == 1) titleMenuWork->enabled[2] = 1;
    else {
        titleMenuWork->enabled[2] = 0;
        animInitLinear(&titleMenuWork->optionBrightness[2], 1, 0, titleMenuDisabledBrightness[0], titleMenuDisabledBrightness[0]);
        lbl_80311DF0[2] = titleMenuDisabledBrightness[0];
    }
    titleMenuWork->lastOption = 2;
}

/* NON_MATCHING: titleUpdateMenuInput - pass 1: structured bounded navigation loops differ from the original signed-byte dispatch and halfword counters. */
s32 titleUpdateMenuInput(void)
{
    u32 buttons;
    s16 attempt;
    s32 selection;
    if (cardPollForSaveFile() == 1) {
        titleMenuWork->saveAvailable = 1;
        animInitLinear(&titleMenuWork->optionBrightness[1], 1, 0, 1.0f, 1.0f); lbl_80311DF0[1] = 1.0f;
        if (titleMenuWork->enabled[1] == 0) titleMenuWork->selection = 1;
        titleMenuWork->enabled[1] = 1;
    } else {
        titleMenuWork->saveAvailable = 0; titleMenuWork->enabled[1] = 0;
        animInitLinear(&titleMenuWork->optionBrightness[1], 1, 0, 0.7f, 0.7f); lbl_80311DF0[1] = 0.7f;
    }
    titleMenuWork->result = -1;
    buttons = lbl_80311A60[0]->unk8;
    if (buttons & 0x100) {
        titleMenuSoundHandle = sndPlaySequence(1, 1, 2);
        selection = titleMenuWork->selection;
        switch (selection) { case 0: case 1: case 2: return selection; }
        titleMenuWork->result = -2;
    } else if (buttons & 8) {
        titleMenuSoundHandle = sndPlaySequence(1, 1, 0);
        if (titleMenuWork->selection > 0) titleMenuWork->selection = (s8)((u8)titleMenuWork->selection - 1);
        else titleMenuWork->selection = (s8)titleMenuWork->lastOption;
        if (titleMenuWork->enabled[titleMenuWork->selection] == 0) {
            for (attempt = 0; attempt < 3; ++attempt) {
                if (titleMenuWork->selection > 0) titleMenuWork->selection = (s8)((u8)titleMenuWork->selection - 1);
                else titleMenuWork->selection = (s8)titleMenuWork->lastOption;
                if (titleMenuWork->enabled[titleMenuWork->selection] == 1) break;
            }
        }
        titleMenuWork->result = -2;
    } else if (buttons & 4) {
        titleMenuSoundHandle = sndPlaySequence(1, 1, 0);
        if (titleMenuWork->selection < titleMenuWork->lastOption) titleMenuWork->selection = (s8)((u8)titleMenuWork->selection + 1);
        else titleMenuWork->selection = 0;
        if (titleMenuWork->enabled[titleMenuWork->selection] == 0) {
            for (attempt = 0; attempt < 3; ++attempt) {
                if (titleMenuWork->selection < titleMenuWork->lastOption) titleMenuWork->selection = (s8)((u8)titleMenuWork->selection + 1);
                else titleMenuWork->selection = 0;
                if (titleMenuWork->enabled[titleMenuWork->selection] == 1) break;
            }
        }
        titleMenuWork->result = -2;
    }
    if (titleMenuWork->enabled[titleMenuWork->selection] == 0) titleMenuWork->selection = 0;
    return titleMenuWork->result;
}

#ifdef PORT_GUEST
/* The third option's word lies in the title's atlas, put there by the port (port/3ds/textures/list.txt). */
static void titleDrawNavalOption(f32 depth)
{
    static spriteUvRect part;
    static spriteImageQuad quad;
    static spriteImage word, cursor;

    part = *titleContinueImage.uv; /* the atlas */
    part.u0 = 704.0f / 1024.0f; part.v0 = 352.0f / 512.0f; part.u1 = 912.0f / 1024.0f; part.v1 = 388.0f / 512.0f;
    quad = *titleContinueImage.sprite;
    quad.uvIndex = 0; quad.x1 = 208.0f; quad.y1 = 36.0f;
    word = titleContinueImage;
    word.uv = &part; word.sprite = &quad; word.count = 1; word.unkC = 208.0f; word.unk10 = 36.0f; word.x = 264.0f; word.y = 370.0f;
    depth = titleDrawSpriteAndAdvanceDepth(&word, 0, 0, depth, titleMenuZero[0],
                        titleMenuWork->optionBrightness[2].value[0], titleMenuWork->optionAlpha[2].value[0]);
    if (titleMenuWork->selection != 2) return;
    cursor = titleContinueCursorImage;
    cursor.y += 38.0f;
    titleDrawSpriteAndAdvanceDepth(&cursor, 0, 0, depth, titleMenuZero[0], titleMenuFullIntensity[0], titleMenuWork->cursorAlpha.value[0]);
}
#endif

void titleDrawMenuOptions(void)
{
    s16 optionIndex; f32 depth;
    animStepLinearTween(&titleMenuWork->cursorAlpha);
    for (optionIndex = 0; optionIndex < 3; ++optionIndex) {
        animStepLinearTween(&titleMenuWork->optionAlpha[optionIndex]); animStepLinearTween(&titleMenuWork->optionBrightness[optionIndex]);
    }
    depth = titleDrawSpriteAndAdvanceDepth(&titleNewGameImage, 0, 0, titleMenuDrawPriority[0], titleMenuZero[0],
                        titleMenuWork->optionBrightness[0].value[0], titleMenuWork->optionAlpha[0].value[0]);
    depth = titleDrawSpriteAndAdvanceDepth(&titleContinueImage, 0, 0, depth, titleMenuZero[0],
                        titleMenuWork->optionBrightness[1].value[0], titleMenuWork->optionAlpha[1].value[0]);
#ifdef PORT_GUEST
    if (titleMenuWork->enabled[2] != 0) titleDrawNavalOption(depth);
#endif
    switch (titleMenuWork->selection) {
    case 0: titleDrawSpriteAndAdvanceDepth(&titleNewGameCursorImage, 0, 0, depth, titleMenuZero[0], titleMenuFullIntensity[0], titleMenuWork->cursorAlpha.value[0]); break;
    case 1: titleDrawSpriteAndAdvanceDepth(&titleContinueCursorImage, 0, 0, depth, titleMenuZero[0], titleMenuFullIntensity[0], titleMenuWork->cursorAlpha.value[0]); break;
    }
}

void directionVectorToAngles(gfxVector3 *direction, gfxAngles3 *angles)
{
    f32 xSquared = direction->x * direction->x, zSquared = direction->z * direction->z, ySquared = direction->y * direction->y;
    f32 horizontalLengthSquared = xSquared + zSquared;
    if (horizontalLengthSquared + ySquared == lightZero[0]) {
        angles->x = 0; angles->y = 0;
    } else {
        angles->x = (s32)(gfxRadiansToAngleUnits[0] * (f32)atan2(-direction->y, fn_80291A5C(horizontalLengthSquared)));
        if (lightZero[0] == direction->x && lightZero[0] == direction->z) angles->y = 0;
        else angles->y = (s32)(gfxRadiansToAngleUnits[0] * (f32)atan2(direction->x, direction->z));
    }
    angles->z = 0;
}

/* NON_MATCHING: lightSetPointParams - pass 1: two sentinel-conditional forms retain different branch layout and pointer registers. */
void lightSetPointParams(s32 index, s32 enabled, f32 x, f32 y, f32 z, f32 a, f32 b, f32 r, f32 g, f32 blue)
{
    lightParamEntry *entry = &lbl_8030E830.entries[(u32)index + 3U];
    s32 enabledFlag = 0;
    if (((u32)enabled + 0x80010000U == 0x0000FFFFU) || enabled == 1) enabledFlag = 1;
    entry->enabled = enabledFlag != 0;
    if (x != lightDefaultSentinel[0]) { } else x = lightZero[0]; entry->vector.x = x;
    if (y != lightDefaultSentinel[0]) { } else y = lightZero[0]; entry->vector.y = y;
    if (z != lightDefaultSentinel[0]) { } else z = lightZero[0]; entry->vector.z = z;
    if (a != lightDefaultSentinel[0]) { } else a = lbl_8034BE74[0]; entry->a = a;
    if (b != lightDefaultSentinel[0]) { } else b = lbl_8034BE78[0]; entry->b = b;
    if (r != lightDefaultSentinel[0]) { } else r = lightUnitIntensity[0]; entry->color[0] = r;
    if (g != lightDefaultSentinel[0]) { } else g = lightUnitIntensity[0]; entry->color[1] = g;
    if (blue != lightDefaultSentinel[0]) { } else blue = lightUnitIntensity[0]; entry->color[2] = blue;
    memcpy(&lbl_8030E830.entries[(u32)index + 8U], entry, 0x28);
}

/* NON_MATCHING: lightSetDirectionalParams - pass 1: two sentinel-conditional forms retain different branch layout and pointer registers. */
void lightSetDirectionalParams(s32 enabled, f32 x, f32 y, f32 z, f32 r, f32 g, f32 b)
{
    lightParamEntry *entry = &lbl_8030E830.entries[3];
    s32 enabledFlag = 0;
    if (((u32)enabled + 0x80010000U == 0x0000FFFFU) || enabled == 1) enabledFlag = 1;
    entry->enabled = enabledFlag != 0;
    if (x != lightDefaultSentinel[0]) { } else x = lightUnitIntensity[0]; entry->vector.x = x;
    if (y != lightDefaultSentinel[0]) { } else y = lightUnitIntensity[0]; entry->vector.y = y;
    if (z != lightDefaultSentinel[0]) { } else z = lightUnitIntensity[0]; entry->vector.z = z;
    if (r != lightDefaultSentinel[0]) { } else r = lightUnitIntensity[0]; entry->color[0] = r;
    if (g != lightDefaultSentinel[0]) { } else g = lightUnitIntensity[0]; entry->color[1] = g;
    if (b != lightDefaultSentinel[0]) { } else b = lightUnitIntensity[0]; entry->color[2] = b;
    memcpy(&lbl_8030E830.entries[8], entry, 0x28);
}

/* NON_MATCHING: lightSetAmbientParams - pass 1: two sentinel-conditional forms retain different branch layout and pointer registers. */
void lightSetAmbientParams(s32 enabled, f32 r, f32 g, f32 b)
{
    lightParamEntry *entry = &lbl_8030E830.entries[2];
    s32 enabledFlag = 0;
    if (((u32)enabled + 0x80010000U == 0x0000FFFFU) || enabled == 1) enabledFlag = 1;
    entry->enabled = enabledFlag != 0;
    if (r != lightDefaultSentinel[0]) { } else r = lightDefaultAmbientIntensity[0]; entry->color[0] = r;
    if (g != lightDefaultSentinel[0]) { } else g = lightDefaultAmbientIntensity[0]; entry->color[1] = g;
    if (b != lightDefaultSentinel[0]) { } else b = lightDefaultAmbientIntensity[0]; entry->color[2] = b;
    memcpy(&lbl_8030E830.entries[7], entry, 0x28);
}

/* NON_MATCHING: lightSetPrimaryParams - pass 1: two sentinel-conditional forms retain different branch layout and pointer registers. */
void lightSetPrimaryParams(s32 enabled, f32 x, f32 y, f32 z, f32 a, f32 b, f32 r, f32 g, f32 blue)
{
    lightParamEntry *entry = &lbl_8030E830.entries[0];
    s32 enabledFlag = 0;
    if (((u32)enabled + 0x80010000U == 0x0000FFFFU) || enabled == 1) enabledFlag = 1;
    entry->enabled = enabledFlag != 0;
    if (x != lightDefaultSentinel[0]) { } else x = lightZero[0]; entry->vector.x = x;
    if (y != lightDefaultSentinel[0]) { } else y = lightZero[0]; entry->vector.y = y;
    if (z != lightDefaultSentinel[0]) { } else z = lightZero[0]; entry->vector.z = z;
    if (a != lightDefaultSentinel[0]) { } else a = lightUnitIntensity[0]; entry->a = a;
    if (b != lightDefaultSentinel[0]) { } else b = lightDefaultAmbientIntensity[0]; entry->b = b;
    if (r != lightDefaultSentinel[0]) { } else r = lightUnitIntensity[0]; entry->color[0] = r;
    if (g != lightDefaultSentinel[0]) { } else g = lightUnitIntensity[0]; entry->color[1] = g;
    if (blue != lightDefaultSentinel[0]) { } else blue = lightUnitIntensity[0]; entry->color[2] = blue;
    memcpy(&lbl_8030E830.entries[1], entry, 0x28);
}

void lightStackPop(void)
{
    s32 entryIndex;
    if ((s32)lightStackDepth[0] == 0) debugPrintf(lbl_802C4490);
    lightStackDepth[0] -= 1U;
    for (entryIndex = 0; entryIndex < 12; ++entryIndex) {
        if (lbl_8030E830.entries[entryIndex].dirty == 1)
            lightApplyParamEntry(&lbl_80311E00[(s32)lightStackDepth[0]], entryIndex, 1);
    }
    memCopy(&lbl_8030E830, &lbl_80311E00[(s32)lightStackDepth[0]], 0x1E0);
}

void lightStackPush(void)
{
    if ((s32)lightStackDepth[0] == 8) debugPrintf(lbl_802C44A8);
    memCopy(&lbl_80311E00[(s32)lightStackDepth[0]], &lbl_8030E830, 0x1E0);
    lightStackDepth[0] += 1U;
}

void lightSetAmbientColor(f32 r, f32 g, f32 b)
{
    lbl_8030E830.entries[2].dirty = 1;
    lbl_8030E830.entries[2].color[0] = r; lbl_8030E830.entries[2].color[1] = g; lbl_8030E830.entries[2].color[2] = b;
    fn_802871D8(r, g, b);
    lbl_8030E830.entries[7].dirty = 1;
    lbl_8030E830.entries[7].color[0] = r; lbl_8030E830.entries[7].color[1] = g; lbl_8030E830.entries[7].color[2] = b;
    fn_8028B784(r, g, b);
}

void lightSetRenderer1AmbientColor(f32 r, f32 g, f32 b)
{
    lbl_8030E830.entries[2].dirty = 1;
    lbl_8030E830.entries[2].color[0] = r; lbl_8030E830.entries[2].color[1] = g; lbl_8030E830.entries[2].color[2] = b;
    fn_802871D8(r, g, b);
}

/* NON_MATCHING: lightApplyParamEntry - pass 1: normal C switch replaces external jump table; typed vector temporaries change scheduling. */
void lightApplyParamEntry(lightParamSet *set, u32 index, s32 applyVector)
{
    lightParamEntry *entry = &set->entries[index];
    gfxVector3 appliedVector, direction;
    f32 a, b, r, g, blue;
    appliedVector.x = lightZero[0]; appliedVector.y = lightZero[0]; appliedVector.z = lightZero[0];
    a = b = r = g = blue = lightZero[0];
    switch (index) {
    case 0: case 1:
        if (entry->enabled == 1) {
            if (applyVector != 0) {
                njCalcPoint(0, &entry->vector, &direction);
                direction = entry->vector;
                njUnitVector(&direction); njCalcVector(0, &direction, &appliedVector);
            }
            a = entry->a; b = entry->b; r = entry->color[0]; g = entry->color[1]; blue = entry->color[2];
        }
        if (index == 0) {
            fn_802A210C(appliedVector.x, appliedVector.y, appliedVector.z); fn_802A20F4(a, b); fn_802A20DC(r, g, blue);
        } else {
            fn_802A75C8(appliedVector.x, appliedVector.y, appliedVector.z); fn_802A75B0(a, b); fn_802A7598(r, g, blue);
        }
        break;
    case 2: case 7:
        if (entry->enabled == 1) { r = entry->color[0]; g = entry->color[1]; blue = entry->color[2]; }
        if (index == 2) fn_802871D8(r, g, blue); else fn_8028B784(r, g, blue);
        break;
    case 3:
        fn_80287274(1, entry->enabled);
        if (entry->enabled != 0) {
            if (applyVector != 0) {
                appliedVector = entry->vector; njUnitVector(&appliedVector); fn_8028708C(1, appliedVector.x, appliedVector.y, appliedVector.z);
            }
            fn_80287124(1, entry->color[0], entry->color[1], entry->color[2]);
        }
        break;
    case 4: case 5: case 6:
        index -= 2;
        fn_80287274(index, entry->enabled);
        if (entry->enabled != 0) {
            if (applyVector != 0) fn_8028703C(index, entry->vector.x, entry->vector.y, entry->vector.z);
            fn_80286FEC(index, entry->a, entry->b); fn_80287124(index, entry->color[0], entry->color[1], entry->color[2]);
        }
        break;
    case 8:
        fn_8028B820(1, entry->enabled);
        if (entry->enabled != 0) {
            if (applyVector != 0) {
                appliedVector = entry->vector; njUnitVector(&appliedVector); fn_8028B63C(1, appliedVector.x, appliedVector.y, appliedVector.z);
            }
            fn_8028B6D4(1, entry->color[0], entry->color[1], entry->color[2]);
        }
        break;
    case 9: case 10: case 11:
        index -= 7;
        fn_8028B820(index, entry->enabled);
        if (entry->enabled != 0) {
            if (applyVector != 0) fn_8028B5EC(index, entry->vector.x, entry->vector.y, entry->vector.z);
            fn_8028B59C(index, entry->a, entry->b); fn_8028B6D4(index, entry->color[0], entry->color[1], entry->color[2]);
        }
        break;
    }
}

/* NON_MATCHING: lightApplyAllParams - Pass 2: first-color temporary improves strict match; eight floating-point register differences remain after the permuter and three manual probes. */
void lightApplyAllParams(void)
{
    s32 entryIndex, previousBrightness;
    f32 brightness, meanIntensity;
    for (entryIndex = 0; entryIndex < 12; ++entryIndex) {
        lightApplyParamEntry(&lbl_8030E830, entryIndex, 1); lbl_8030E830.entries[entryIndex].dirty = 0;
    }
    previousBrightness = lbl_80347534;
    if (previousBrightness != lbl_80347538) lbl_80347540 = lbl_80347538;
    if (lbl_80347538 != -1) {
        meanIntensity = lbl_8030E830.entries[3].color[0];
        meanIntensity = (lbl_8030E830.entries[3].color[2] +
                (meanIntensity + lbl_8030E830.entries[3].color[1])) / lightRgbChannelCount[0];
        brightness = __fnmsubs(lightBrightnessScale[0], meanIntensity, lightBrightnessOffset[0]);
        if (brightness < lightZero[0]) brightness = lightZero[0];
        else if (brightness > lightMaxBrightnessLevel[0]) brightness = lightMaxBrightnessLevel[0];
        lbl_80347538 = (s32)brightness;
    }
    if (previousBrightness != lbl_80347538) {
        lbl_80347534 = lbl_80347538; fn_801CAE84(fn_801E74C4, 0);
    }
}

/* NON_MATCHING: lightInitDefaults - pass 1: typed parameter aggregate copies change word-load scheduling and register allocation. */
void lightInitDefaults(void)
{
    lightParamEntry *entries = lbl_8030E830.entries;
    entries[0].vector.x = 1.0f; entries[0].vector.y = 1.0f; entries[0].vector.z = 1.0f;
    entries[0].a = 1.0f; entries[0].b = 0.4f; entries[0].color[2] = 1.0f; entries[0].color[1] = 1.0f; entries[0].color[0] = 1.0f;
    entries[2].vector.x = 0.0f; entries[2].vector.y = 0.0f; entries[2].vector.z = 0.0f;
    entries[2].a = 0.0f; entries[2].b = 0.0f; entries[2].color[2] = 0.4f; entries[2].color[1] = 0.4f; entries[2].color[0] = 0.4f;
    lightStackDepth[0] = 0; entries[0].enabled = 1; entries[1] = entries[0]; entries[2].enabled = 1; entries[7] = entries[2];
    entries[3].vector.x = 1.0f; entries[3].vector.y = -1.0f; entries[3].vector.z = 1.0f;
    entries[3].a = 0.0f; entries[3].b = 0.0f; entries[3].color[2] = 1.0f; entries[3].color[1] = 1.0f; entries[3].color[0] = 1.0f;
    entries[4].vector.x = 0.0f; entries[4].vector.y = 0.0f; entries[4].vector.z = 0.0f;
    entries[4].a = 2.0f; entries[4].b = 10.0f; entries[4].color[2] = 1.0f; entries[4].color[1] = 1.0f; entries[4].color[0] = 1.0f;
    entries[3].enabled = 1; entries[8] = entries[3]; entries[4].enabled = 0;
    entries[5] = entries[4]; entries[6] = entries[4]; entries[9] = entries[4]; entries[10] = entries[4]; entries[11] = entries[4];
    fn_802872C4(4); fn_8028B870(4); lightApplyAllParams();
}
