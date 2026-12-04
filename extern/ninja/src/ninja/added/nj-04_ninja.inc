/* Remaining texture and projection coverage, reviewed against ninja.s. */
#include <dolphin/vi.h>

/* Proposed shared declarations. The four clip bounds occupy NjGxState's
 * currently unnamed storage at 0x34, 0x38, 0x3c and 0x40. */
typedef struct {
    u8 pad_00[0x34];
    f32 left, top, right, bottom;
} Nj04ClipBounds;

typedef struct {
    f32 scaleX, scaleY;
    f32 centerX, centerY;
    f32 inverseX, inverseY;
    f32 distance;
    f32 aspectX, aspectY, aspect;
    f32 width, height;
} NjScreen;

/* The body prefix is also accepted separately by the texture API. */
typedef struct {
    NjTexBody body;
    GXTexObj object;
} NjTexture;

/* These adjacent matrix objects share one base in the original. In particular,
 * lbl_80346440 owns 0x60 bytes: its second 3x4 is the inverse-transpose scratch. */
typedef struct {
    f32 orthographic[4][4];
    f32 perspective[4][4];
    f32 texture[3][4];
    f32 normal[3][4];
    f32 environment[3][4];
} NjProjectionMatrices;

extern s32 lbl_80347F48, lbl_80347F38;
extern u32 lbl_80347F18, lbl_80347F1C, lbl_80347F20;
extern u32 lbl_80347F10, lbl_80347F0C, lbl_80347F14;
extern s32 lbl_80347EB8, lbl_80347EBC;
extern s32 lbl_80346A30, lbl_80346A34;
extern u32 lbl_80347F3C, lbl_80346A20, lbl_80346A24, lbl_80346A28, lbl_80347F40;
extern s32 lbl_80346A2C;
extern f32 lbl_80347F2C;
extern const f32 lbl_8034D288, lbl_8034D28C, lbl_8034D290;
extern const f32 lbl_8034D2A0, lbl_8034D2A4, lbl_8034D2A8;
extern const f32 lbl_8034D2C0, lbl_8034D2C8, lbl_8034D2CC, lbl_8034D2D0;
extern const f32 lbl_8034D2D8, lbl_8034D2DC, lbl_8034D2E0, lbl_8034D2E4;
extern const f32 lbl_8034D2E8, lbl_8034D2EC, lbl_8034D2F0, lbl_8034D2F4, lbl_8034D2F8;
void PSMTXTranspose(const f32* src, f32* dst);
/* C_MTXOrtho and C_MTXFrustum are already implicitly declared by the imported
 * C above this include; their SDK prototypes must be added to the shared header
 * before those first uses, rather than redeclared with a conflicting return. */

/* NON_MATCHING: fn_802970A0 - Stock compiler folds base-pointer copies, schedules TLUT loops differently, and lowers the preserved extra call arguments indirectly. */
void fn_802970A0(GXRenderModeObj* mode, s32 heap, s32 otherHeap) {
    f32 m[3][4];
    s32 region, i;
    u32 address, width, height;
    f32 cx, cy, right, bottom;

    fn_80296FA0();
    lbl_80347F44 = heap;
    lbl_80347F48 = otherHeap;
    lbl_80347EC0 = fn_80298E78(0);
    lbl_80347F38 = 0;
    lbl_80347F18 = 0;
    lbl_80347F1C = 0;
    lbl_80347F20 = 0;
    width = mode->fbWidth;
    lbl_80347F10 = width;
    lbl_80345878[10] = (f32)width;
    height = mode->efbHeight;
    lbl_80347F0C = height;
    lbl_80345878[11] = (f32)height;
    lbl_80347EB8 = mode->aa ? 0x10 : 0x18;
    lbl_80347EBC = 0;
    lbl_80347F14 = VIGetRetraceCount();
    lbl_80346A30 = 0x40;
    lbl_80346A34 = 4;
    lbl_80347F3C = 0;
    lbl_80346A20 = 1;
    lbl_80346A24 = 2;
    lbl_80346A28 = 0x42;
    lbl_80347F40 = 0x44;
    region = 0;
    GXInitTlutRegion(&((GXTlutRegion*)lbl_80345BC0)[region++], 0xc0000, 1);
    GXInitTlutRegion(&((GXTlutRegion*)lbl_80345BC0)[region++], 0xc2000, 0x10);
    address = 0xc4000;
    for (i = 0; i < lbl_80346A30; i++, region++, address += 0x200) {
        GXInitTlutRegion(&((GXTlutRegion*)lbl_80345BC0)[region], address, 1);
    }
    for (i = 0; i < lbl_80346A34; i++, region++, address += 0x2000) {
        GXInitTlutRegion(&((GXTlutRegion*)lbl_80345BC0)[region], address, 0x10);
    }
    GXSetTlutRegionCallback((GXTlutRegionCallback)fn_80299758);
    PSMTXIdentity(lbl_803464D0[0]);
    PSMTXScale(m[0], lbl_8034D290, lbl_8034D2A4, lbl_8034D290);
    PSMTXConcat(lbl_803464D0[0], m[0], lbl_803464D0[0]);
    lbl_80347F28 = lbl_8034D2A0;
    lbl_80347F2C = lbl_8034D28C;
    PSMTXTrans(m[0], -(lbl_80345878[10] * lbl_8034D288),
                -(lbl_80345878[11] * lbl_8034D288), -lbl_8034D2A0);
    PSMTXConcat(lbl_803464D0[0], m[0], lbl_803464D0[0]);
    C_MTXOrtho(lbl_803463C0, lbl_8034D288 * lbl_80345878[11], -(lbl_8034D288 * lbl_80345878[11]),
               -(lbl_8034D288 * lbl_80345878[10]), lbl_8034D288 * lbl_80345878[10], lbl_80347F2C, lbl_80347F28);
    PSMTXScale(lbl_803464A0[0], lbl_8034D288, lbl_8034D2A8, lbl_8034D28C);
    PSMTXTrans(m[0], lbl_8034D288, lbl_8034D288, lbl_8034D290);
    PSMTXConcat(m[0], lbl_803464A0[0], lbl_803464A0[0]);
    cx = lbl_80345878[10] * lbl_8034D288;
    cy = lbl_80345878[11] * lbl_8034D288;
    right = lbl_80345878[10] - lbl_8034D290;
    bottom = lbl_80345878[11] - lbl_8034D290;
    lbl_80345878[2] = cx;
    lbl_80345878[3] = cy;
    lbl_80345850[6] = lbl_8034D28C;
    lbl_80345850[7] = lbl_8034D28C;
    lbl_80345850[8] = right;
    lbl_80345850[9] = bottom;
    ((Nj04ClipBounds*)&lbl_803457A8)->left = lbl_8034D28C;
    ((Nj04ClipBounds*)&lbl_803457A8)->top = lbl_8034D28C;
    ((Nj04ClipBounds*)&lbl_803457A8)->right = right;
    ((Nj04ClipBounds*)&lbl_803457A8)->bottom = bottom;
    lbl_80345850[2] = right - cx;
    lbl_80345850[3] = lbl_8034D28C - cx;
    lbl_80345850[4] = bottom - cy;
    lbl_80345850[5] = lbl_8034D28C - cy;
    fn_8029CBD0();
    lbl_80347F38 = 1;
    C_MTXFrustum(lbl_80346400, lbl_80345850[1] * (lbl_80345850[5] * lbl_80345878[5]),
                 lbl_80345850[1] * (lbl_80345850[4] * lbl_80345878[5]),
                 lbl_80345850[1] * (lbl_80345850[3] * lbl_80345878[4]),
                 lbl_80345850[1] * (lbl_80345850[2] * lbl_80345878[4]),
                 lbl_80345850[1], lbl_80345850[0]);
    ((void (*)(void*, s32, s32, s32))fn_8029CF7C)(NULL, 0, 0, 0);
    GXSetMisc(1, 8);
}

/* NON_MATCHING: fn_80297558 - Stock compiler folds the previous texture entry's address and assigns its registers differently. */
s32 fn_80297558(NJS_TEXLIST* list, u32 index, u32* id, u32* key) {
    NJS_TEXNAME* entry = &list->textures[index];
    NjTexRef* previous;
    NjTexRef* ref;
    s32 found;
    if ((entry->attr & 0x10000) && index != 0) {
        *key = (u32)entry->texaddr >> 26;
        previous = list->textures[index - 1].texaddr;
        *id = previous->mem->id;
        found = fn_802981B8(*id, *key);
        if (found < 0) {
            if (fn_80298210(&ref, NULL) < 0) return -1;
            entry->texaddr = ref;
            ref->key = *key;
            ref->mem = previous->mem;
            ref->refs = 1;
            ref->mem->refs = (s32)((u32)ref->mem->refs + 1);
            ref->w14 = previous->w14;
            fn_80297E3C(ref);
        } else {
            ref = &lbl_80347ED4[found];
            entry->texaddr = ref;
            ref->mem->refs = (s32)((u32)ref->mem->refs + 1);
            ref->refs = (s32)((u32)ref->refs + 1);
        }
        return 1;
    }
    if (entry->attr & 0x800000) {
        *id = (u32)entry->texaddr;
        *key = 0xffffffff;
    } else if (entry->attr & 0x1000000) {
        *id = (u32)entry->texaddr & 0x3ffffff;
        *key = (u32)entry->texaddr >> 26;
    } else {
        *id = 0xffffffff;
        *key = (u32)entry->texaddr >> 26;
    }
    return 0;
}

/* NON_MATCHING: fn_80297804 - Stock compiler does not retain the original call-result copy through r0. */
s32 fn_80297804(NjTexBody* b, u32 w, u32 h, u32 fmt) {
    s32 result = fn_802976F8(b, w, h, fmt);
    if (result != 0) return result;
    result = fn_80299500(NULL, b->size, (void**)&b->data);
    if (result == 3) ((s32 (*)(s32))fn_802994B0)(3);
    return result;
}

/* NON_MATCHING: fn_802978F4 - Stock compiler assigns the texture-list index and reduced byte offset to different registers. */
s32 fn_802978F4(NJS_TEXLIST* list) {
    u32 i;
    s32 result = 1;
    for (i = 0; i < list->nbTexture; i++) {
        if (list->textures[i].attr & 0x200000) {
            if (fn_80297AC0(list->textures[i].texaddr) < 0 && result != -1) {
                result = -1;
                lbl_803457F8.n = i;
            }
            list->textures[i].attr &= ~0x200000U;
            list->textures[i].texaddr = NULL;
        }
    }
    return result;
}

/* NON_MATCHING: fn_80297E3C - Stock compiler combines the two high flag-bit insertions differently. */
/* ORIGINAL_BUG: fn_80297E3C - Width or height outside 8,16,32,64,128,256,512,1024 leaves its size code unassigned. */
void fn_80297E3C(NjTexRef* ref) {
    NjTexMem* mem = ref->mem;
    u32 w, h, flags, format, word;
    if (mem->body.w0c == 8) w = 0;
    else if (mem->body.w0c == 16) w = 1;
    else if (mem->body.w0c == 32) w = 2;
    else if (mem->body.w0c == 64) w = 3;
    else if (mem->body.w0c == 128) w = 4;
    else if (mem->body.w0c == 256) w = 5;
    else if (mem->body.w0c == 512) w = 6;
    else if (mem->body.w0c == 1024) w = 7;
    if (mem->body.w10 == 8) h = 0;
    else if (mem->body.w10 == 16) h = 1;
    else if (mem->body.w10 == 32) h = 2;
    else if (mem->body.w10 == 64) h = 3;
    else if (mem->body.w10 == 128) h = 4;
    else if (mem->body.w10 == 256) h = 5;
    else if (mem->body.w10 == 512) h = 6;
    else if (mem->body.w10 == 1024) h = 7;
    ref->w00 = (w << 3) | h;
    flags = mem->body.flags;
    word = (mem->body.w08 & ~0xc0000000U) | ((flags & 8) << 27) | ((flags & 1) << 31);
    word = (word & ~0x04000000U) | ((~flags & 4) << 24);
    word = (word & ~0x02000000U) | ((flags & 0x10) << 21);
    word = (word & 0xff800000) | ((u32)mem->body.data >> 3);
    format = (mem->body.w00 >> 16) & 0xff00;
    switch (format) {
    case 0x500: case 0x600: case 0x1300: case 0x1400:
        word = (word & ~0x07e00000U) | ((ref->key << 21) & 0x07e00000);
        break;
    case 0x700: case 0x800: case 0x1500: case 0x1600:
        word = (word & ~0x07e00000U) | ((ref->key << 21) & 0x06000000);
        break;
    }
    ref->w04 = word;
}

/* NON_MATCHING: fn_802986C8 - Stock compiler uses a scratch register to shuffle copy arguments and reverses destination-add operands. */
s32 fn_802986C8(NjTexBody* b, void* src, u32 offset, u32 n) {
    fn_802994B8(b->data + offset, src, n, 0);
    return 0;
}

static inline u32 Nj04Swap32(u32 x) {
    return ((x >> 8) & 0xff00) | ((x << 8) & 0xff0000) | (x << 24) | (x >> 24);
}

/* NON_MATCHING: fn_80298798 - Portable C byte swaps replace byte-reversed stores; the in-place chunk loop unrolls differently. */
void* fn_80298798(NjTexSize* size, u32* id, void* data) {
    u32* p = data;
    u32 kind, n, i;
    if (id) *id = 0xffffffff;
    do {
        kind = Nj04Swap32(p[0]); /* chunk tag */
        switch (kind) {
        case 0x54525650: /* PVRT, little-endian payload */
            fn_802AC710(size, p + 2, 8);
            size->fmt = Nj04Swap32(size->fmt);
            size->w = (u16)((size->w << 8) | (size->w >> 8));
            size->h = (u16)((size->h << 8) | (size->h >> 8));
            p += 4;
            break;
        case 0x54525647: /* GVRT, native-endian payload */
            fn_802AC710(size, p + 2, 8);
            p += 4;
            break;
        case 0x58494247: /* GBIX, little-endian index */
            n = Nj04Swap32(p[1]); /* chunk payload byte count */
            p += 2;
            if (id) *id = Nj04Swap32(p[0]); /* global texture index */
            p += n >> 2;
            break;
        case 0x58494347: /* GCIX, native-endian index */
            n = Nj04Swap32(p[1]); /* chunk payload byte count */
            p += 2;
            if (id) *id = p[0]; /* global texture index */
            p += n >> 2;
            break;
        case 0x47424958: /* XIBG: convert the entire header and retry */
            n = (p[5] + 0x18) >> 2; /* embedded block size, including its header */
            for (i = 0; i < n; i++) p[i] = Nj04Swap32(p[i]);
            break;
        default:
            lbl_803457F8.texerr = 4;
            return NULL;
        }
    } while (kind != 0x54525650 && kind != 0x54525647);
    return p;
}

/* NON_MATCHING: fn_80298A04 - Stock compiler allocates the six loader parameters and temporary slot differently. */
s32 fn_80298A04(NJS_TEXLIST* list, u32 index, u32 id, u32 key, NjTexSize* size, s32* out) {
    NjTexRef* ref;
    NjTexMem* mem;
    s32 slot;
    switch (fn_80298CAC(id, key, size->fmt, out)) {
    case -1:
        return -1;
    case 0:
        slot = fn_80298210(&ref, &mem);
        if (slot < 0) {
            slot = -1;
        } else {
            ref->mem = mem;
            if (fn_8029873C(ref, size) != 1) {
                ref->mem = NULL;
                slot = -1;
            } else {
                if (id != 0xffffffff) ref->mem->id = id;
                if (fn_8029800C(size->fmt)) ref->key = key;
                else ref->key = 0xffffffff;
                fn_80297E3C(ref);
                ref->refs = 1;
                ref->mem->refs = 1;
                lbl_80347EC4 = (s32)((u32)lbl_80347EC4 + 1);
            }
        }
        *out = slot;
        if (*out < 0) return -1;
        list->textures[index].texaddr = &lbl_80347ED4[*out];
        list->textures[index].attr |= 0x200000;
        return 0;
    case 1:
        list->textures[index].texaddr = &lbl_80347ED4[*out];
        list->textures[index].attr |= 0x200000;
        return 1;
    default:
        return -1;
    }
}

/* NON_MATCHING: fn_80298FE4 - Stock compiler schedules the texture index calculation and GX argument setup differently. */
s32 fn_80298FE4(s32 index) {
    NjTexRef* ref = lbl_803457A8.texlist->textures[index].texaddr;
    NjTexMem* mem = ref->mem;
    lbl_803457A8.w48 = mem->id;
    lbl_803457A8.w4c = ref->key;
    fn_8029976C(&mem->body, 0);
    return 1;
}

/* NON_MATCHING: njSetAspect - Stock compiler schedules aspect, reciprocal and frustum floating-point operations differently. */
/* ORIGINAL_BUG: njSetAspect - Zero aspect or screen distance is used as a divisor without a guard. */
void njSetAspect(f32 x, f32 y) {
    f32 sx, sy, ix, iy;
    lbl_80345878[8] = y;
    lbl_80345878[7] = x;
    lbl_80345878[9] = y / x;
    sx = x * lbl_80345878[6];
    sy = -(y * lbl_80345878[6]);
    ix = lbl_8034D2C0 / sx;
    iy = lbl_8034D2C0 / sy;
    lbl_80345878[0] = sx;
    lbl_80345878[4] = ix;
    lbl_80345878[1] = sy;
    lbl_80345878[5] = iy;
    C_MTXFrustum(lbl_80346400, lbl_80345850[1] * (lbl_80345850[5] * iy),
                 lbl_80345850[1] * (lbl_80345850[4] * iy),
                 lbl_80345850[1] * (lbl_80345850[3] * ix),
                 lbl_80345850[1] * (lbl_80345850[2] * ix), lbl_80345850[1], lbl_80345850[0]);
    lbl_80347F6C = 2;
}

/* NON_MATCHING: fn_802992F8 - Stock compiler schedules the tangent-derived scales and frustum float arguments differently. */
/* ORIGINAL_BUG: fn_802992F8 - A zero tangent or zero resulting screen scale is used as a divisor without a guard. */
void fn_802992F8(s32 fov) {
    f32 distance = lbl_80345878[10] / (lbl_8034D2C8 * njTan(fov / 2));
    f32 sx = lbl_80345878[7] * distance;
    f32 sy = -(lbl_80345878[8] * distance);
    f32 ix = lbl_8034D2CC / sx;
    f32 iy = lbl_8034D2CC / sy;
    lbl_80345878[6] = distance;
    lbl_80345878[0] = sx;
    lbl_80345878[4] = ix;
    lbl_80345878[1] = sy;
    lbl_80345878[5] = iy;
    C_MTXFrustum(lbl_80346400, lbl_80345850[1] * (lbl_80345850[5] * iy),
                 lbl_80345850[1] * (lbl_80345850[4] * iy),
                 lbl_80345850[1] * (lbl_80345850[3] * ix),
                 lbl_80345850[1] * (lbl_80345850[2] * ix), lbl_80345850[1], lbl_80345850[0]);
    lbl_80347F6C = 2;
}

/* NON_MATCHING: njSetScreen - Stock compiler interleaves screen stores, bound subtraction and reciprocal calculations differently. */
/* ORIGINAL_BUG: njSetScreen - Zero screen distance or aspect produces a zero divisor for the reciprocal scale. */
void njSetScreen(NjScreen* screen) {
    f32 distance = screen->distance;
    f32 sx = lbl_80345878[7] * distance;
    f32 sy = -(lbl_80345878[8] * distance);
    f32 cx, cy;
    lbl_80345878[6] = distance;
    cx = screen->centerX;
    lbl_80345878[2] = cx;
    cy = screen->centerY;
    lbl_80345878[3] = cy;
    lbl_80345850[3] = lbl_80345850[6] - cx;
    lbl_80345850[5] = lbl_80345850[7] - cy;
    lbl_80345878[0] = sx;
    lbl_80345878[1] = sy;
    lbl_80345878[4] = lbl_8034D2D0 / sx;
    lbl_80345850[2] = lbl_80345850[8] - cx;
    lbl_80345850[4] = lbl_80345850[9] - cy;
    lbl_80345878[5] = lbl_8034D2D0 / sy;
    C_MTXFrustum(lbl_80346400, lbl_80345850[1] * (lbl_80345850[5] * lbl_80345878[5]),
                 lbl_80345850[1] * (lbl_80345850[4] * lbl_80345878[5]),
                 lbl_80345850[1] * (lbl_80345850[3] * lbl_80345878[4]),
                 lbl_80345850[1] * (lbl_80345850[2] * lbl_80345878[4]), lbl_80345850[1], lbl_80345850[0]);
    lbl_80347F6C = 2;
}

/* NON_MATCHING: fn_8029976C - Stock compiler schedules palette setup and LOD branches differently; the GX object is addressed through its typed enclosing texture slot. */
/* ORIGINAL_BUG: fn_8029976C - With mipmaps enabled, widths outside 8,16,32,64,128,256,512,1024 leave maxLod unassigned. */
void fn_8029976C(NjTexBody* body, s32 map) {
    /* Every caller's body is followed immediately by its GXTexObj, including
     * the standalone body at lbl_80346500 (object at lbl_80346500 + 0x20). */
    GXTexObj* object = &((NjTexture*)body)->object;
    GXTlutObj tlut;
    s32 mipmap = body->flags >> 31;
    u32 tlutId;
    u32 paletteBytes;
    f32 maxLod, minLod;
    if (body->flags & 0x40000000) {
        paletteBytes = 0;
        if ((u8)body->w00 == 9) {
            tlutId = lbl_80346A20;
            if (lbl_80346A2C != 0) {
                paletteBytes = 0x200;
                GXInitTlutObj(&tlut, body->data, body->w08, 0x100);
                GXLoadTlut(&tlut, tlutId);
            }
        } else {
            tlutId = lbl_80347F3C;
            if (lbl_80346A2C != 0) {
                paletteBytes = 0x20;
                GXInitTlutObj(&tlut, body->data, body->w08, 0x10);
                GXLoadTlut(&tlut, tlutId);
            }
        }
        GXInitTexObjCI(object, body->data + paletteBytes, (u16)body->w0c, (u16)body->w10,
                       (u8)body->w00, lbl_803457A8.h1e, lbl_803457A8.h20, (u8)mipmap, tlutId);
    } else if (body->flags & 0x8000) {
        if ((u8)body->w00 == 9) tlutId = lbl_80346A28 + ((u32)lbl_803457A8.w4c >> 4);
        else tlutId = lbl_80346A24 + (u32)lbl_803457A8.w4c;
        GXInitTexObjCI(object, body->data, (u16)body->w0c, (u16)body->w10,
                       (u8)body->w00, lbl_803457A8.h1e, lbl_803457A8.h20, (u8)mipmap, tlutId);
    } else {
        GXInitTexObj(object, body->data, (u16)body->w0c, (u16)body->w10,
                     (u8)body->w00, lbl_803457A8.h1e, lbl_803457A8.h20, (u8)mipmap);
    }
    if (mipmap) {
        switch (body->w0c) {
        case 8: maxLod = lbl_8034D2D8; break;
        case 16: maxLod = lbl_8034D2DC; break;
        case 32: maxLod = lbl_8034D2E0; break;
        case 64: maxLod = lbl_8034D2E4; break;
        case 128: maxLod = lbl_8034D2E8; break;
        case 256: maxLod = lbl_8034D2EC; break;
        case 512: maxLod = lbl_8034D2F0; break;
        case 1024: maxLod = lbl_8034D2F4; break;
        }
        minLod = lbl_8034D2F8;
    } else {
        maxLod = lbl_8034D2F8;
        minLod = maxLod;
    }
    if (mipmap) {
        if (body->flags & 0x40000000) {
            switch ((u16)lbl_803457A8.f18) {
            case 0: lbl_803457A8.h1a = 2; lbl_803457A8.h1c = 0; break;
            case 0x2000: lbl_803457A8.h1a = 3; lbl_803457A8.h1c = 1; break;
            case 0x4000: lbl_803457A8.h1a = 2; lbl_803457A8.h1c = 1; break;
            case 0x6000: lbl_803457A8.h1a = 3; lbl_803457A8.h1c = 1; break;
            }
        } else {
            switch ((u16)lbl_803457A8.f18) {
            case 0: lbl_803457A8.h1a = 2; lbl_803457A8.h1c = 0; break;
            case 0x2000: lbl_803457A8.h1a = 3; lbl_803457A8.h1c = 1; break;
            case 0x4000: lbl_803457A8.h1a = 4; lbl_803457A8.h1c = 1; break;
            case 0x6000: lbl_803457A8.h1a = 5; lbl_803457A8.h1c = 1; break;
            }
        }
    } else {
        switch ((u16)lbl_803457A8.f18) {
        case 0: lbl_803457A8.h1a = 0; lbl_803457A8.h1c = 0; break;
        case 0x2000: lbl_803457A8.h1a = 1; lbl_803457A8.h1c = 1; break;
        case 0x4000: lbl_803457A8.h1a = 0; lbl_803457A8.h1c = 0; break;
        case 0x6000: lbl_803457A8.h1a = 0; lbl_803457A8.h1c = 0; break;
        }
    }
    GXInitTexObjLOD(object, lbl_803457A8.h1a, lbl_803457A8.h1c, minLod, maxLod,
                    lbl_803457A8.f14, (u8)lbl_803457A8.f06, (u8)lbl_803457A8.f08,
                    (u16)lbl_803457A8.f0A);
    GXLoadTexObj(object, map);
}

void fn_8029CA58(void) {
    f32 m[3][4];
    NjProjectionMatrices* matrices = (NjProjectionMatrices*)lbl_803463C0;
    fn_8029B248(7, 1);
    if (lbl_80347F6C != 1) {
        GXSetProjection(matrices->perspective, 0);
        lbl_80347F6C = 1;
    }
    if (lbl_80347F70 != 2) {
        GXLoadPosMtxImm((const f32 (*)[4])lbl_80347EB4, 3);
        PSMTXInverse(lbl_80347EB4, matrices->normal[0]);
        PSMTXTranspose(matrices->normal[0], matrices->normal[0]);
        GXLoadNrmMtxImm(matrices->normal, 3);
        PSMTXConcat(matrices->environment[0], matrices->normal[0], m[0]);
        GXLoadTexMtxImm(m, 30, 0);
        GXSetCurrentMtx(3);
        lbl_80347F70 = 2;
    }
}

void fn_8029CB1C(void) {
    GXSetProjection(lbl_80346400, 0);
    lbl_80347F6C = 1;
    GXLoadPosMtxImm((const f32 (*)[4])lbl_80347EB4, 3);
    GXSetCurrentMtx(3);
    GXSetCullMode(0);
    lbl_80347F70 = 1;
}
