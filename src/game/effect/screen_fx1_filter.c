#include "game/effect/screen_fx1_filter.h"
#include "game/memory.h"
#include "game/graphics/presentation.h"
#include "game/graphics/texture_cache.h"

__declspec(section ".sdata2") extern const f32 lbl_80349F98, lbl_80349F9C, lbl_80349FA0;
extern void GXDrawDone(void);
extern void fn_80297DB4(texStorageRecord *, void *, u32, u32, u32);
extern void fn_80297DA4(texListEntry *, texStorageRecord *, u32, u32);
extern s32 fn_80299040(texList *);
extern s32 fn_80298ED0(s32);
extern void fn_802990BC(u16 *, u16 *, s32);
extern s32 fn_80297BD8(s32, void *, u32);
extern void fn_80296ED4(u32);
extern s32 fn_80297DC8(u32);
extern void fn_80291064(GfxTexturedVertex *, s32, s32);
/* [V] The reference supplies only r3; the callee's grayscale path reads
 * an unassigned sample, documented by its ORIGINAL_BUG marker. */
extern void effScreenFx1UpdatePixels(effScreenFx1State *);

/* [V] Code and data bytes match, but MWCC's eight-byte .sdata2 alignment
 * shifts this unit's four-byte-aligned pool in the faithful link. */
void effScreenFx1DrawFilter(UnkTask *task)
{
    GfxTexturedVertex vertices[4];
    GfxDrawState state;
    effScreenFx1State *filter = task->unk24;
    u16 *pixels;
    f32 zero, width, height, one, depth;
    u32 color;

    if (!(filter->initialized & 1)) {
        pixels = memCallocField(1, (u32)(filter->height * filter->width) * 2U);
        filter->pixels = pixels;
        if (pixels == 0) return;
        if (filter->flags & 1) {
            pixels = memCallocField(1, (u32)(filter->height * filter->width) * 2U);
            filter->mirroredPixels = pixels;
            if (pixels == 0) {
                pixels = filter->pixels;
                if (pixels != 0) {
                    memFreeField(pixels);
                    filter->pixels = 0;
                }
                return;
            }
        }
        filter->textureId = texAllocTextureId();
        fn_80297DB4((texStorageRecord *)filter->textureDescriptor, filter->pixels,
            5, filter->width, filter->height);
        fn_80297DA4((texListEntry *)filter->texture,
            (texStorageRecord *)filter->textureDescriptor, filter->textureId, 0x40800000);
        filter->textureInfo = (u32)texAcquireTextureStorage(filter->textureId, 5, filter->width, filter->height);
        filter->textureObject = filter->texture;
        filter->textureCount = 1;
        filter->initialized |= 1;
    } else {
        fn_80299040((texList *)&filter->textureObject);
        fn_80298ED0(0);
        GXDrawDone();
        effScreenFx1UpdatePixels(filter);
        if (filter->flags & 1) {
            fn_802990BC(filter->mirroredPixels, filter->pixels, filter->width);
            fn_80297BD8(0, filter->pixels, 0);
        } else {
            fn_80297BD8(0, filter->pixels, 0);
        }
        drawStateInitDefault(&state);
        if (filter->flags & 2) {
            state.sourceBlend = 8;
            state.destinationBlend = 10;
            drawStatePush(&state);
        }
        if (filter->flags & 4) {
            fn_80296ED4(0x2000);
        } else {
            fn_80296ED4(0);
        }
        zero = lbl_80349FA0;
        width = lbl_80349F98;
        height = lbl_80349F9C;
        one = 1.0f;
        vertices[0].x = vertices[1].x = zero;
        vertices[2].x = vertices[3].x = width;
        vertices[0].y = vertices[2].y = zero;
        vertices[1].y = vertices[3].y = height;
        depth = filter->secondDepth;
        vertices[0].z = vertices[1].z = vertices[2].z = vertices[3].z = depth;
        vertices[0].u = vertices[1].u = zero;
        vertices[2].u = vertices[3].u = one;
        vertices[0].v = vertices[2].v = zero;
        vertices[1].v = vertices[3].v = one;
        color = filter->color;
        vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = color;
        fn_80297DC8(filter->textureId);
        fn_80291064(vertices, 4, filter->translucent);
        if (filter->flags & 2) drawStatePop(0);
        if (!(filter->flags & 4)) fn_80296ED4(0x2000);
    }
}

