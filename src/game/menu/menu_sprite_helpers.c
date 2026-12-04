#include "game/menu/menu_sprite_helpers.h"
#include "game/memory.h"
#include "game/system/mll_and_crew_flags.h"
#include "game/graphics/draw2d.h"

typedef MenuSpriteAnimation Animation;
typedef TaskChildWork Work;
typedef MenuSpriteVec2 Vec2;
typedef MenuSpriteVec3 Vec3;
typedef MenuSpriteVertex Vertex;
typedef MenuSpriteUV UV;
typedef MenuSpritePart Part;
typedef MenuSpriteGroup Group;
typedef MenuSpriteDraw Draw;
typedef MenuScaledSpriteDraw ScaledDraw;
typedef MenuSpriteLayoutEntry Layout;
typedef MenuSpriteQuad Quad;

typedef struct MenuSpriteArchive {
    void *images; u32 count; u32 *offsets; void *cache, *allocation;
} MenuSpriteArchive;
typedef struct MenuSpriteResources {
    mldContainer *model; void *unk4;
    mldFileTextureList *bank, *secondaryBank, *auxBank;
    MenuSpriteArchive *messages[4]; mllArchive *archive;
} MenuSpriteResources;
typedef struct RenderState { u32 controlFlags, attributeAndMask, attributeOrMask, materialR, materialG, materialB, materialA, sourceBlend, destinationBlend, fogEnabled; } RenderState;
typedef struct TextureHandle { u8 unk0[0xC]; u32 *textureId; } TextureHandle;
typedef struct TextureEntry { void *unk0, *unk4; TextureHandle *handle; } TextureEntry;
typedef struct Digit { u16 bank, entry; } Digit;
typedef struct Matrix { f32 m[3][4]; } Matrix;

extern MenuSpriteResources lbl_803082D0;
extern Vertex lbl_80308270[4];
extern Vec3 lbl_802EE760;
extern const spriteTile lbl_802C39D0;
extern const Digit lbl_802C39E4[];
extern const s8 wshopSoundTable[][2];
extern const u8 lbl_8034BBD0[];
extern const f32 lbl_8034BBD4;
extern mldFileTextureList lbl_80346818;
extern u32 lbl_80347568;
extern Group *spriteImageArchiveGetImage(MenuSpriteArchive *, u32);
extern void spriteImageArchiveReleaseCache(MenuSpriteArchive *), spriteImageArchiveInitFromBuffer(MenuSpriteArchive *, void *);
extern void colorScaleBrightnessAlpha(u32, u8 *, f32, f32);
extern f32 priorityToDepth(f32);
extern void *memCopy(void *, const void *, u32), *fn_801E1584(void *, u32), *memAllocField(u32);
extern void *textQueueDecimalNumber(s16, s16, u32, u16), *textQueueString(s16, s16, const u8 *);
extern u32 sndPlaySequence(s32, s8, s8);
extern BOOL taskRequestDestroy(UnkTask *);
extern UnkTask *taskFindInList(UnkTask *);
extern void colliderListRemove(void *);
extern s32 texListRelease(mldFileTextureList *, s32), texLoadTexList(mldFileTextureList *);
extern void drawStateInitDefault(RenderState *), drawStatePush(RenderState *), drawStatePop(RenderState *), gfxApplyDrawState(void);
extern void cameraRestoreRenderCamera(void), cameraSaveRenderCamera(void), cameraRequestHoldCurrentPose(void);
extern void fn_80299040(mldFileTextureList *), fn_80297DC8(u32), fn_80291064(Vertex *, s32, s32);
extern void njUnitMatrix(Matrix *), njRotateXYZ(Matrix *, s32, s32, s32);
extern void njCalcPoint(Matrix *, const Vec3 *, Vec3 *);

#ifdef __MWERKS__
extern f32 __fmadds(f32, f32, f32);
#define FMA32(a,b,c) __fmadds((a),(b),(c))
#else
#include <math.h>
#define FMA32(a,b,c) fmaf((a),(b),(c))
#endif

static u32 adjusted_color(u32 color, f32 brightness, f32 alpha)
{
    u8 channels[4];
    colorScaleBrightnessAlpha(color, channels, brightness, alpha);
    return ((u32)channels[0] << 24) | ((u32)channels[1] << 16) |
           ((u32)channels[2] << 8) | channels[3];
}

static void bind_texture(mldFileTextureList *bank, const UV *uv)
{
    TextureEntry *entries = (TextureEntry *)bank->entries;
    fn_80297DC8(*entries[uv->texture].handle->textureId);
}

static void push_flags(u16 flags)
{
    RenderState state;
    drawStateInitDefault(&state);
    state.attributeOrMask |= (flags >> 2) & 1;
    if (flags & 2) { state.sourceBlend = 8; state.destinationBlend = 10; }
    drawStatePush(&state);
}

#pragma dont_inline on

/* NON_MATCHING: finishAllChildAnimations - pass 1: typed child-array traversal and animation call scheduling. */
void finishAllChildAnimations(UnkTask *task)
{
    s32 i;
    for (i = 0; i < 19; i++) {
        if (((Work *)task->unk24)->children[i] != 0) {
            Animation *animation = ((Work *)task->unk24)->children[i]->fields.firstAnimation;
            if (animation != 0) animationFinishImmediately(animation);
            animation = ((Work *)task->unk24)->children[i]->fields.secondAnimation;
            if (animation != 0) animationFinishImmediately(animation);
        }
    }
}

/* NON_MATCHING: animationFinishImmediately - pass 1: ordinary switch merges completion tails and literal loads. */
void animationFinishImmediately(Animation *animation)
{
    if (animation == 0) return;
    animation->delay = 0;
    switch (animation->state) {
    case 5: case 6: case 7: case 8:
        animation->extentX = 0.0f;
        animation->extentY = 0.0f;
        animation->expanded = 0;
        if (animation->fade != 0) animation->opacity = 0.7f;
        animation->x = animation->targetX;
        animation->y = animation->targetY;
        animation->stepY = 0.0f;
        animation->stepX = 0.0f;
        animation->frames = 0;
        animation->state = 0;
        break;
    case 10: case 11: case 12: case 13:
        animation->extentX = 12.0f;
        animation->extentY = 4.0f;
        animation->expanded = 1;
        if (animation->fade != 0) animation->opacity = 1.0f;
        animation->x = animation->targetX;
        animation->y = animation->targetY;
        animation->stepY = 0.0f;
        animation->stepX = 0.0f;
        animation->frames = 0;
        animation->state = 0;
        break;
    case 15: case 16:
        animation->x = animation->targetX;
        animation->y = animation->targetY;
        animation->stepY = 0.0f;
        animation->stepX = 0.0f;
        animation->frames = 0;
        animation->state = 0;
        break;
    case 20:
        animation->extentX = 0.0f;
        animation->extentY = 0.0f;
        animation->expanded = 0;
        if (animation->fade != 0) animation->opacity = 0.7f;
        animation->state = 0;
        break;
    case 21:
        animation->extentX = 12.0f;
        animation->extentY = 4.0f;
        animation->expanded = 1;
        if (animation->fade != 0) animation->opacity = 1.0f;
        animation->state = 0;
        break;
    case 22: case 23: case 24: case 25:
        animation->state = 0;
        break;
    }
}

/* NON_MATCHING: animationUpdate - Instructions agree; the preceding switch table leaves this jump table at .data+0x54 instead of +0x68. */
void animationUpdate(Animation *animation)
{
    BOOL done;
    if (animation == 0) return;
    if (animation->delay != 0) { animation->delay--; return; }
    switch (animation->state) {
    case 0:
        break;
    case 5:
        if (menuAnimStepExpansionAndFade(animation, 1)) animation->state++;
        break;
    case 6:
        if (animation->sound < 27 && animation->sound != -1) {
            sndPlaySequence(wshopSoundTable[animation->sound][0], 1, wshopSoundTable[animation->sound][1]);
        }
        animation->state++;
        /* fallthrough */
    case 7:
        if (animation->frames == 0) {
            done = 1;
            animation->x = animation->targetX;
            animation->y = animation->targetY;
            animation->stepY = 0.0f;
            animation->stepX = 0.0f;
        } else {
            done = 0;
            animation->x = animation->x + animation->stepX;
            animation->y = animation->y + animation->stepY;
            animation->frames--;
        }
        if (done) animation->state++;
        break;
    case 8:
        if (menuAnimStepExpansionAndFade(animation, 0)) animation->state = 0;
        break;
    case 10:
        if (menuAnimStepExpansionAndFade(animation, 0)) animation->state++;
        break;
    case 11:
        if (animation->sound < 27 && animation->sound != -1) {
            sndPlaySequence(wshopSoundTable[animation->sound][0], 1, wshopSoundTable[animation->sound][1]);
        }
        animation->state++;
        /* fallthrough */
    case 12:
        if (animation->frames == 0) {
            done = 1;
            animation->x = animation->targetX;
            animation->y = animation->targetY;
            animation->stepY = 0.0f;
            animation->stepX = 0.0f;
        } else {
            done = 0;
            animation->x = animation->x + animation->stepX;
            animation->y = animation->y + animation->stepY;
            animation->frames--;
        }
        if (done) animation->state++;
        break;
    case 13:
        if (menuAnimStepExpansionAndFade(animation, 1)) animation->state = 0;
        break;
    case 15:
        if (animation->sound < 27 && animation->sound != -1) {
            sndPlaySequence(wshopSoundTable[animation->sound][0], 1, wshopSoundTable[animation->sound][1]);
        }
        animation->state++;
        /* fallthrough */
    case 16:
        if (animation->frames == 0) {
            done = 1;
            animation->x = animation->targetX;
            animation->y = animation->targetY;
            animation->stepY = 0.0f;
            animation->stepX = 0.0f;
        } else {
            done = 0;
            animation->x = animation->x + animation->stepX;
            animation->y = animation->y + animation->stepY;
            animation->frames--;
        }
        if (done) animation->state = 0;
        break;
    case 20:
        if (menuAnimStepExpansionAndFade(animation, 0)) animation->state = 0;
        break;
    case 21:
        if (menuAnimStepExpansionAndFade(animation, 1)) animation->state = 0;
        break;
    case 24:
        if (menuAnimStepExpansion(animation, 0)) animation->state = 0;
        break;
    case 25:
        if (menuAnimStepExpansion(animation, 1)) animation->state = 0;
        break;
    case 26:
        if (menuAnimStepExpansion(animation, 0)) animation->state = 15;
        break;
    }
}

/* NON_MATCHING: animSetStateAndDelay - pass 1: typed state/delay halfword stores. */
void animSetStateAndDelay(Animation *animation, u16 state, u16 delay)
{
    animation->state = state;
    animation->delay = delay;
}

/* NON_MATCHING: menuAnimIsActive - pass 1: typed state predicate. */
BOOL menuAnimIsActive(Animation *animation)
{
    if (animation == 0) return 0;
    return animation->state != 0;
}

/* NON_MATCHING: menuAnimUpdateEdgePoints - pass 1: typed rectangle field scheduling. */
void menuAnimUpdateEdgePoints(Animation *animation)
{
    animation->x0 = animation->x + animation->extentX;
    animation->y0 = animation->y - animation->extentY;
    animation->x1 = animation->x + animation->extentX;
    animation->y1 = animation->y + animation->extentY;
}

/* NON_MATCHING: menuAnimSetMoveTarget - pass 1: u16-to-f32 conversion temporaries and divide scheduling. */
void menuAnimSetMoveTarget(Animation *animation, u16 frames, s16 sound, f32 x, f32 y)
{
    animation->sound = sound;
    animation->targetX = x;
    animation->targetY = y;
    animation->stepX = (animation->targetX - animation->x) / (f32)frames;
    animation->stepY = (animation->targetY - animation->y) / (f32)frames;
    animation->frames = frames;
}

/* NON_MATCHING: menuAnimSetMoveTargetXIfChanged - pass 1: target comparison and conversion scheduling. */
BOOL menuAnimSetMoveTargetXIfChanged(Animation *animation, u16 frames, s16 sound, f32 x)
{
    if (animation == 0) return 0;
    if (animation->targetX == x) return 0;
    animation->targetY = animation->y;
    animation->stepY = 0.0f;
    animation->sound = sound;
    animation->targetX = x;
    animation->stepX = (animation->targetX - animation->x) / (f32)frames;
    animation->frames = frames;
    return 1;
}

/* NON_MATCHING: menuAnimSetMoveTargetX - pass 1: literal and u16-to-f32 conversion scheduling. */
void menuAnimSetMoveTargetX(Animation *animation, u16 frames, s16 sound, f32 x)
{
    animation->targetY = animation->y;
    animation->stepY = 0.0f;
    animation->sound = sound;
    animation->targetX = x;
    animation->stepX = (animation->targetX - animation->x) / (f32)frames;
    animation->frames = frames;
}

/* NON_MATCHING: menuAnimSetMoveTargetY - pass 1: literal and u16-to-f32 conversion scheduling. */
void menuAnimSetMoveTargetY(Animation *animation, u16 frames, s16 sound, f32 y)
{
    animation->targetX = animation->x;
    animation->stepX = 0.0f;
    animation->sound = sound;
    animation->targetY = y;
    animation->stepY = (animation->targetY - animation->y) / (f32)frames;
    animation->frames = frames;
}

/* NON_MATCHING: menuAnimSetCollapsed - pass 1: typed extent/opacity stores and literal pool placement. */
void menuAnimSetCollapsed(Animation *animation)
{
    animation->extentX = 0.0f;
    animation->extentY = 0.0f;
    animation->expanded = 0;
    if (animation->fade != 0) animation->opacity = 0.7f;
}

/* NON_MATCHING: menuAnimSetExpanded - pass 1: typed extent/opacity stores and literal pool placement. */
void menuAnimSetExpanded(Animation *animation)
{
    animation->extentX = 12.0f;
    animation->extentY = 4.0f;
    animation->expanded = 1;
    if (animation->fade != 0) animation->opacity = 1.0f;
}

/* NON_MATCHING: menuAnimStepExpansion - pass 1: ordered comparison lowering and shared collapse tail. */
BOOL menuAnimStepExpansion(Animation *animation, u8 expand)
{
    if (expand == 1) {
        if (animation->extentX >= 12.0f) {
            animation->extentX = 12.0f;
            animation->extentY = 4.0f;
            animation->expanded = 1;
            return 1;
        }
        animation->extentX = animation->extentX + 4.0f;
        animation->extentY = animation->extentY + 1.3333334f;
        return 0;
    }
    if (animation->extentX <= 0.0f) goto collapsed;
    animation->extentX = animation->extentX - 4.0f;
    animation->extentY = animation->extentY - 1.3333334f;
    if (animation->extentX <= 0.0f) {
collapsed:
        animation->extentX = 0.0f;
        animation->extentY = 0.0f;
        animation->expanded = 0;
        return 1;
    }
    return 0;
}

/* NON_MATCHING: menuAnimStepExpansionAndFade - pass 1: ordered extent/opacity comparisons and literal pool layout. */
BOOL menuAnimStepExpansionAndFade(Animation *animation, u8 expand)
{
    if (expand == 1) {
        if (animation->extentX >= 12.0f) {
            animation->extentX = 12.0f;
            animation->extentY = 4.0f;
            animation->expanded = 1;
            if (animation->fade != 0) animation->opacity = 1.0f;
            return 1;
        }
        animation->extentX = animation->extentX + 4.0f;
        animation->extentY = animation->extentY + 1.3333334f;
        if (animation->fade != 0) {
            animation->opacity = animation->opacity + 0.1f;
            if (animation->opacity >= 1.0f) animation->opacity = 1.0f;
        }
        return 0;
    }
    if (animation->extentX <= 0.0f) goto collapsed;
    animation->extentX = animation->extentX - 4.0f;
    animation->extentY = animation->extentY - 1.3333334f;
    if (animation->fade != 0) animation->opacity = animation->opacity - 0.1f;
    if (animation->extentX <= 0.0f) {
collapsed:
        animation->extentX = 0.0f;
        animation->extentY = 0.0f;
        animation->expanded = 0;
        if (animation->fade != 0) animation->opacity = 0.7f;
        return 1;
    }
    return 0;
}

/* [V] Original is a single blr; all callers discard return registers. */
void fn_801C3A8C(void) {}

/* NON_MATCHING: menuDestroyChildAtIndex - pass 1: typed child-array indexing and task deletion call. */
void menuDestroyChildAtIndex(UnkTask *task, u16 index)
{
    MenuAnimationTask *child = ((Work *)task->unk24)->children[index];
    if (child != 0) {
        taskRequestDestroy(&child->task);
        ((Work *)task->unk24)->children[index] = 0;
    }
}

/* NON_MATCHING: menuDrawSignedNumber - Conversion and forwarding-call scheduling differ. */
void menuDrawSignedNumber(s32 value, u16 flags, f32 x, f32 y)
{
    if (value < 0) {
        textQueueString((s16)x, (s16)y, lbl_8034BBD0);
        textQueueDecimalNumber((s16)(12.0f + x), (s16)y,
                   0U - (u32)value, (u16)(flags - 1U));
    } else if (value == 0) {
        textQueueDecimalNumber((s16)x, (s16)y, (u32)value, flags);
    } else {
        textQueueDecimalNumber((s16)x, (s16)y, (u32)value, flags);
    }
}

/* NON_MATCHING: drawNumberAtXYZ - pass 1: typed position aggregate and forwarding call scheduling. */
void drawNumberAtXYZ(u16 flags, u16 digits, u32 value, f32 x, f32 y, f32 z, f32 brightness)
{
    Vec3 position;
    position.x = x;
    position.y = y;
    position.z = z;
    drawNumberDigits(&position, flags, digits, value, brightness);
}

/* NON_MATCHING: drawNumberDigits - Decimal-array and draw-context scheduling differ. */
void drawNumberDigits(const Vec3 *position, u16 flags, u16 count, u32 value, f32 brightness)
{
    Draw draw;
    Vec2 xy;
    u8 digits[10];
    u32 i, leading, style, place;
    draw.flags = 1;
    draw.brightness = brightness;
    draw.alpha = 1.0f;
    draw.bank = lbl_803082D0.bank;
    draw.depth = position->z;
    draw.color = 0;
    xy.y = position->y;
    leading = (flags & 0x8000) != 0;
    if (count == 0 || count > 10) return;
    digits[9] = value / 1000000000U;
    value %= 1000000000U;
    digits[8] = value / 100000000U;
    value %= 100000000U;
    digits[7] = value / 10000000U;
    value %= 10000000U;
    digits[6] = value / 1000000U;
    value %= 1000000U;
    digits[5] = value / 100000U;
    value %= 100000U;
    digits[4] = value / 10000U;
    value %= 10000U;
    digits[3] = value / 1000U;
    value %= 1000U;
    digits[2] = value / 100U;
    value %= 100U;
    digits[1] = value / 10U;
    digits[0] = value % 10U;
    style = (flags & 3) * 11;
    place = (count - 1) * 12;
    for (i = count - 1; i > 0; i--, place -= 12) {
        const Digit *digit;
        if (!leading && digits[i] != 0) leading = 1;
        xy.x = position->x - (f32)place;
        if (leading) {
            digit = &lbl_802C39E4[style + digits[i]];
            draw.group = spriteImageArchiveGetImage(lbl_803082D0.messages[digit->bank], digit->entry);
            drawSpriteGroupAt(&draw, &xy);
            draw.depth = draw.depth + lbl_8034BBD4;
        }
    }
    xy.x = position->x;
    draw.group = spriteImageArchiveGetImage(lbl_803082D0.messages[lbl_802C39E4[style + digits[0]].bank],
                            lbl_802C39E4[style + digits[0]].entry);
    drawSpriteGroupAt(&draw, &xy);
}

/* NON_MATCHING: menuDrawAuxBankSprite - pass 1: external tile copy and typed sprite stack layout. */
void menuDrawAuxBankSprite(f32 x, f32 y, f32 depth)
{
    spriteTile tile = lbl_802C39D0;
    spriteTileDraw sprite;
    if (lbl_803082D0.auxBank != 0) {
        sprite.x = x;
        sprite.textureList = lbl_803082D0.auxBank;
        sprite.tiles = &tile;
        sprite.angle = 0;
        sprite.scaleX = 1.0f;
        sprite.scaleY = 1.0f;
        sprite.y = y;
        spriteDrawTile(&sprite, 0, 0x20, priorityToDepth(depth));
    }
}

/* NON_MATCHING: menuLoadAuxBank - pass 1: external bank registration scheduling. */
void menuLoadAuxBank(void)
{
    lbl_803082D0.auxBank = &lbl_80346818;
    texLoadTexList(&lbl_80346818);
}

/* NON_MATCHING: releaseAuxBank - pass 1: typed auxiliary bank cleanup. */
void releaseAuxBank(void)
{
    if (lbl_803082D0.auxBank != 0) {
        texListRelease(lbl_803082D0.auxBank, 1);
        lbl_803082D0.auxBank = 0;
    }
}

/* NON_MATCHING: spriteDrawParts - pass 1: typed parts and factored render-state/texture binding change allocation. */
void spriteDrawParts(Draw *draw)
{
    u32 i;
    if (draw->group == 0) return;
    if (draw->flags & 6) push_flags(draw->flags);
    fn_80299040(draw->bank);
    for (i = 0; i < draw->group->count; i++) {
        Part *part = &draw->group->parts[i];
        u32 savedColor = part->color;
        f32 depth = FMA32(lbl_8034BBD4, (f32)(s32)i, draw->depth);
        UV *uv = &draw->group->uv[part->uvIndex];
        u8 channels[4];
        /* [V] This entry computes the adjusted channels but passes the
         * original part color, unlike 441C/45D4/4B88. */
        colorScaleBrightnessAlpha(savedColor, channels, draw->brightness, draw->alpha);
        partFillQuadVertices(lbl_80308270, uv, part, part->color, draw->group->x, draw->group->y, depth);
        bind_texture(draw->bank, uv);
        fn_80291064(lbl_80308270, 4, draw->flags & 1);
        part->color = savedColor;
    }
    if (draw->flags & 6) { drawStatePop(0); gfxApplyDrawState(); }
}

/* NON_MATCHING: drawLayoutEntry - pass 1: typed layout indexing and forwarded group/count ABI. */
void drawLayoutEntry(mldFileTextureList **banks, Layout *layout, u32 unused,
                 const Vec2 *position, u16 index, f32 depth, f32 brightness, f32 alpha)
{
    Layout *entry = &layout[index];
    Group *group = spriteImageArchiveGetImage(lbl_803082D0.messages[entry->bank], entry->entry);
    menuDrawSpriteGroup(group, banks[entry->textureBank], entry->flags,
                position->x + entry->x, position->y + entry->y,
                entry->depth + depth, brightness, alpha);
}

/* NON_MATCHING: menuDrawLayout - pass 1: reverse typed layout walk and wrapped unsigned count sum. */
u32 menuDrawLayout(mldFileTextureList **banks, Layout *layout, u32 count,
                const Vec2 *position, f32 depth, f32 brightness, f32 alpha)
{
    RenderState state;
    u32 i, total = 0;
    Layout *entry = &layout[count];
    drawStateInitDefault(&state);
    drawStatePush(&state);
    for (i = 0; i < count; i++) {
        Group *group;
        entry--;
        group = spriteImageArchiveGetImage(lbl_803082D0.messages[entry->bank], entry->entry);
        total += menuDrawSpriteGroupInCurrentState(group, banks[entry->textureBank], entry->flags,
                            position->x + entry->x, position->y + entry->y,
                            entry->depth + depth, brightness, alpha);
    }
    drawStatePop(0);
    gfxApplyDrawState();
    return total;
}

/* NON_MATCHING: menuDrawSpriteGroupInCurrentState - pass 1: typed part walk and color/binding helpers; original count return retained. */
u32 menuDrawSpriteGroupInCurrentState(Group *group, mldFileTextureList *bank, u16 flags,
                f32 x, f32 y, f32 depth, f32 brightness, f32 alpha)
{
    u32 i;
    if (group == 0) return 0;
    fn_80299040(bank);
    for (i = 0; i < group->count; i++) {
        Part *part = &group->parts[i];
        u32 savedColor = part->color;
        UV *uv = &group->uv[part->uvIndex];
        u32 color = adjusted_color(savedColor, brightness, alpha);
        partFillQuadVertices(lbl_80308270, uv, part, color, x, y,
                    FMA32(lbl_8034BBD4, (f32)(s32)i, depth));
        bind_texture(bank, uv);
        fn_80291064(lbl_80308270, 4, flags & 1);
        part->color = savedColor;
    }
    return group->count;
}

/* NON_MATCHING: menuDrawSpriteGroup - Typed part walk and render-state scheduling differ. */
u32 menuDrawSpriteGroup(Group *group, mldFileTextureList *bank, u16 flags,
                f32 x, f32 y, f32 depth, f32 brightness, f32 alpha)
{
    u32 i;
    if (group == 0) return 0;
    if (flags & 6) {
        RenderState state;
        drawStateInitDefault(&state);
        state.attributeOrMask |= (flags >> 2) & 1;
        if (flags & 2) { state.sourceBlend = 8; state.destinationBlend = 10; }
        drawStatePush(&state);
    }
    fn_80299040(bank);
    for (i = 0; i < group->count; i++) {
        Part *part = &group->parts[i];
        u32 savedColor = part->color;
        UV *uv = &group->uv[part->uvIndex];
        u8 channels[4];
        u32 color;
        colorScaleBrightnessAlpha(savedColor, channels, brightness, alpha);
        color = ((u32)channels[0] << 24) | ((u32)channels[1] << 16) |
                ((u32)channels[2] << 8) | channels[3];
        partFillQuadVertices(lbl_80308270, uv, part, color, x, y,
                    FMA32(lbl_8034BBD4, (f32)(s32)i, depth));
        {
            TextureEntry *entries = (TextureEntry *)bank->entries;
            fn_80297DC8(*entries[uv->texture].handle->textureId);
        }
        fn_80291064(lbl_80308270, 4, flags & 1);
        part->color = savedColor;
    }
    if (flags & 6) { drawStatePop(0); gfxApplyDrawState(); }
    return group->count;
}

/* NON_MATCHING: drawScaledSpriteGroup - pass 1: typed scaled-quad context and factored state/color helpers. */
u32 drawScaledSpriteGroup(ScaledDraw *draw)
{
    Quad quad;
    u32 i;
    /* [V] Empty-resource entry returns the incoming r3 unchanged; callers
     * discard it. The populated path returns the group's current count. */
    if (draw->group == 0) return (u32)draw;
    if (draw->flags & 6) push_flags(draw->flags);
    fn_80299040(draw->bank);
    quad.vertices = lbl_80308270;
    for (i = 0; i < draw->group->count; i++) {
        quad.origin.x = draw->origin.x;
        quad.origin.y = draw->origin.y;
        quad.origin.z = FMA32(lbl_8034BBD4, (f32)(s32)i, draw->origin.z);
        quad.part = &draw->group->parts[i];
        quad.uv = &draw->group->uv[quad.part->uvIndex];
        if (draw->flags & 8) {
            quad.color = quad.part->color;
            quad.color = adjusted_color(draw->color, draw->brightness, draw->alpha);
        } else {
            quad.color = quad.part->color;
        }
        quadBuildScaledVertices(&quad, (u8)draw->orientation, draw->scaleX, draw->scaleY);
        bind_texture(draw->bank, quad.uv);
        fn_80291064(quad.vertices, 4, draw->flags & 1);
    }
    if (draw->flags & 6) { drawStatePop(0); gfxApplyDrawState(); }
    return draw->group->count;
}

/* NON_MATCHING: quadBuildScaledVertices - pass 1: typed vertex fields and explicit single-rounding fused products. */
void quadBuildScaledVertices(Quad *quad, u8 orientation, f32 scaleX, f32 scaleY)
{
    f32 z = priorityToDepth(quad->origin.z);
    quad->vertices[0].x = quad->origin.x + quad->part->left;
    quad->vertices[0].y = quad->origin.y + quad->part->top;
    quad->vertices[0].z = z;
    quad->vertices[0].color = quad->color;
    quad->vertices[2].x = FMA32(quad->part->right, scaleX, quad->origin.x);
    quad->vertices[2].y = quad->origin.y + quad->part->top;
    quad->vertices[2].z = z;
    quad->vertices[2].color = quad->color;
    quad->vertices[3].x = FMA32(quad->part->right, scaleX, quad->origin.x);
    quad->vertices[3].y = FMA32(quad->part->bottom, scaleY, quad->origin.y);
    quad->vertices[3].z = z;
    quad->vertices[3].color = quad->color;
    quad->vertices[1].x = quad->origin.x + quad->part->left;
    quad->vertices[1].y = FMA32(quad->part->bottom, scaleY, quad->origin.y);
    quad->vertices[1].z = z;
    quad->vertices[1].color = quad->color;
    quadSetVertexUVsRotated(quad->vertices, quad->uv, orientation);
}

/* NON_MATCHING: drawSpriteGroupAt - pass 1: typed part/UV walk and factored color and texture binding. */
void drawSpriteGroupAt(Draw *draw, const Vec2 *position)
{
    u32 i;
    if (draw->group == 0) return;
    fn_80299040(draw->bank);
    for (i = 0; i < draw->group->count; i++) {
        Part *part = &draw->group->parts[i];
        u32 savedColor = part->color;
        f32 depth = FMA32(lbl_8034BBD4, (f32)(s32)i, draw->depth);
        UV *uv = &draw->group->uv[part->uvIndex];
        u32 color = adjusted_color(savedColor, draw->brightness, draw->alpha);
        partFillQuadVertices(lbl_80308270, uv, part, color, position->x, position->y, depth);
        bind_texture(draw->bank, uv);
        fn_80291064(lbl_80308270, 4, draw->flags & 1);
        part->color = savedColor;
    }
}

/* NON_MATCHING: menuDrawSpriteGroupWithColor - Typed context walk and optional color scheduling differ. */
void menuDrawSpriteGroupWithColor(Draw *draw, const Vec2 *position)
{
    u32 i;
    if (draw->group == 0) return;
    if (draw->flags & 6) {
        RenderState state;
        drawStateInitDefault(&state);
        state.attributeOrMask |= (draw->flags >> 2) & 1;
        if (draw->flags & 2) { state.sourceBlend = 8; state.destinationBlend = 10; }
        drawStatePush(&state);
    }
    fn_80299040(draw->bank);
    for (i = 0; i < draw->group->count; i++) {
        Part *part = &draw->group->parts[i];
        u32 savedColor = part->color;
        UV *uv = &draw->group->uv[part->uvIndex];
        f32 depth = FMA32(lbl_8034BBD4, (f32)(s32)i, draw->depth);
        u8 channels[4];
        u32 color;
        if (draw->flags & 8) {
            colorScaleBrightnessAlpha(draw->color, channels, draw->brightness, draw->alpha);
            color = ((u32)channels[0] << 24) | ((u32)channels[1] << 16) |
                    ((u32)channels[2] << 8) | channels[3];
        } else {
            colorScaleBrightnessAlpha(savedColor, channels, draw->brightness, draw->alpha);
            color = ((u32)channels[0] << 24) | ((u32)channels[1] << 16) |
                    ((u32)channels[2] << 8) | channels[3];
        }
        partFillQuadVertices(lbl_80308270, uv, part, color, position->x, position->y, depth);
        {
            TextureEntry *entries = (TextureEntry *)draw->bank->entries;
            fn_80297DC8(*entries[uv->texture].handle->textureId);
        }
        fn_80291064(lbl_80308270, 4, draw->flags & 1);
        part->color = savedColor;
    }
    if (draw->flags & 6) { drawStatePop(0); gfxApplyDrawState(); }
}

/* NON_MATCHING: partFillQuadVertices - pass 1: typed quad stores and depth temporary scheduling. */
void partFillQuadVertices(Vertex *vertices, const UV *uv, const Part *part, u32 color, f32 x, f32 y, f32 depth)
{
    f32 z = priorityToDepth(depth);
    vertices[0].x = x + part->left;
    vertices[0].y = y + part->top;
    vertices[0].z = z;
    vertices[0].color = color;
    vertices[2].x = x + part->right;
    vertices[2].y = y + part->top;
    vertices[2].z = z;
    vertices[2].color = color;
    vertices[3].x = x + part->right;
    vertices[3].y = y + part->bottom;
    vertices[3].z = z;
    vertices[3].color = color;
    vertices[1].x = x + part->left;
    vertices[1].y = y + part->bottom;
    vertices[1].z = z;
    vertices[1].color = color;
    quadSetVertexUVsRotated(vertices, uv, 0);
}

/* NON_MATCHING: quadSetVertexUVsRotated - pass 1: typed UV rotation switch scheduling. */
void quadSetVertexUVsRotated(Vertex *vertices, const UV *uv, u8 orientation)
{
    switch (orientation) {
    case 0:
        vertices[0].u = uv->u0; vertices[0].v = uv->v0;
        vertices[2].u = uv->u1; vertices[2].v = uv->v0;
        vertices[3].u = uv->u1; vertices[3].v = uv->v1;
        vertices[1].u = uv->u0; vertices[1].v = uv->v1;
        break;
    case 1:
        vertices[0].u = uv->u1; vertices[0].v = uv->v0;
        vertices[2].u = uv->u1; vertices[2].v = uv->v1;
        vertices[3].u = uv->u0; vertices[3].v = uv->v1;
        vertices[1].u = uv->u0; vertices[1].v = uv->v0;
        break;
    case 2:
        vertices[0].u = uv->u1; vertices[0].v = uv->v1;
        vertices[2].u = uv->u0; vertices[2].v = uv->v1;
        vertices[3].u = uv->u0; vertices[3].v = uv->v0;
        vertices[1].u = uv->u1; vertices[1].v = uv->v0;
        break;
    case 3:
        vertices[0].u = uv->u0; vertices[0].v = uv->v1;
        vertices[2].u = uv->u0; vertices[2].v = uv->v0;
        vertices[3].u = uv->u1; vertices[3].v = uv->v0;
        vertices[1].u = uv->u1; vertices[1].v = uv->v1;
        break;
    }
}

/* NON_MATCHING: menuReleaseSpriteResources - pass 1: typed message-bank cleanup loop and resource state loads. */
void menuReleaseSpriteResources(void)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        if (lbl_803082D0.messages[i] != 0) {
            spriteImageArchiveReleaseCache(lbl_803082D0.messages[i]);
            memFree(lbl_803082D0.messages[i]);
            lbl_803082D0.messages[i] = 0;
        }
    }
    texListRelease(lbl_803082D0.model->records->textures, 1);
    memFree(lbl_803082D0.model);
    lbl_803082D0.model = 0;
    memFree(lbl_803082D0.archive);
    lbl_803082D0.archive = 0;
}

/* NON_MATCHING: menuLoadSpriteResources - pass 1: typed archive/resource state and extraction temporaries. */
void menuLoadSpriteResources(const char *path)
{
    u32 size, total;
    mldContainer *model;
    s32 i;
    lbl_803082D0.archive = mllLoadFile(path);
    size = mllGetEntrySize(lbl_803082D0.archive, 4);
    total = mllCalcTotalSize(lbl_803082D0.archive);
    model = fn_801E1C7C(size);
    memCopy(model, mllGetEntryData(lbl_803082D0.archive, 4), size);
    lbl_803082D0.archive = fn_801E1584(lbl_803082D0.archive, total - size);
    lbl_803082D0.model = mldLoadTexturesAndRelocate(model);
    texLoadTexList(lbl_803082D0.model->records->textures);
    lbl_803082D0.bank = lbl_803082D0.model->records->textures;
    lbl_803082D0.secondaryBank = (mldFileTextureList *)&lbl_80347568;
    for (i = 0; i < 4; i++) {
        lbl_803082D0.messages[i] = fn_801E1C7C(0x14);
        spriteImageArchiveInitFromBuffer(lbl_803082D0.messages[i], mllGetEntryData(lbl_803082D0.archive, i));
    }
}

/* NON_MATCHING: menuLoadMldTextureResource - pass 1: model-loading wrapper; pointer result is consumed by 801C8FF8. */
mldContainer *menuLoadMldTextureResource(const char *path)
{
    return mldLoadFile(path);
}

/* NON_MATCHING: menuEndDrawing - pass 1: render-state restore call scheduling. */
void menuEndDrawing(void)
{
    drawStatePop(0);
    gfxApplyDrawState();
    cameraRestoreRenderCamera();
    cameraRequestHoldCurrentPose();
}

/* NON_MATCHING: menuBeginDrawing - pass 1: typed render-state stack object. */
void menuBeginDrawing(void)
{
    RenderState state;
    cameraSaveRenderCamera();
    cameraRequestHoldCurrentPose();
    drawStateInitDefault(&state);
    drawStatePush(&state);
}

/* NON_MATCHING: memFreeFieldIfPresent - pass 1: nullable field-allocation release. */
void memFreeFieldIfPresent(void *memory)
{
    if (memory != 0) memFreeField(memory);
}

/* NON_MATCHING: taskAllocPtrArray - pass 1: typed zeroing loop replaces eight-word unrolling; allocation size wraps as u32. */
UnkTask **taskAllocPtrArray(s32 count)
{
    UnkTask **tasks = 0;
    s32 i;
    if (count > 0) {
        tasks = memAllocField((u32)count * 4U);
        if (tasks != 0) {
            for (i = 0; i < count; i++) tasks[i] = 0;
        }
    }
    return tasks;
}

/* NON_MATCHING: taskRequestDestroyAndDetach - pass 1: typed owner/work cleanup preserves callback-dependent deferred deletion. */
void taskRequestDestroyAndDetach(UnkTask *task)
{
    Work *work;
    if (taskFindInList(task) == 0) return;
    work = task->unk24;
    if (work != 0 && work->ownerLink != 0) {
        if (work->ownerLink->task == task) {
            work->ownerLink->task = 0;
            ((Work *)task->unk24)->ownerLink->active = 0;
        }
    }
    if (taskRequestDestroy(task) == 0) {
        work = task->unk24;
        if (work->collider != 0) {
            colliderListRemove(work->collider);
            memFreeField(work->collider);
            work->collider = 0;
        }
    }
}

/* NON_MATCHING: taskArrayRequestDestroyAndDetach - pass 1: typed task array and owner cleanup replace duplicated indexed loads. */
void taskArrayRequestDestroyAndDetach(UnkTask **tasks, s32 count)
{
    s32 i;
    if (tasks == 0) return;
    for (i = 0; i < count; i++) {
        UnkTask *task = tasks[i];
        Work *work;
        if (task == 0 || taskFindInList(task) == 0) continue;
        work = task->unk24;
        if (work != 0 && work->ownerLink != 0) {
            if (work->ownerLink->task == task) {
                work->ownerLink->task = 0;
                ((Work *)task->unk24)->ownerLink->active = 0;
            }
        }
        if (taskRequestDestroy(task) == 0) {
            work = task->unk24;
            if (work->collider != 0) {
                colliderListRemove(work->collider);
                memFreeField(work->collider);
                work->collider = 0;
            }
        }
    }
}

/* NON_MATCHING: calcRotatedOffsetXYZ - pass 1: typed matrix/vector locals omit impossible null tests on stack addresses. */
void calcRotatedOffsetXYZ(const MenuRotationAngles *angles, Vec3 *result, f32 distance)
{
    Matrix matrix;
    Vec3 input, output;
    s32 x, y, z;
    if (result == 0 || angles == 0) return;
    lbl_802EE760.z = distance;
    z = angles->z;
    y = angles->y;
    x = angles->x;
    njUnitMatrix(&matrix);
    njRotateXYZ(&matrix, x, y, z);
    input = lbl_802EE760;
    njCalcPoint(&matrix, &input, &output);
    result->x = output.x;
    result->y = output.y;
    result->z = output.z;
}

#pragma dont_inline reset
