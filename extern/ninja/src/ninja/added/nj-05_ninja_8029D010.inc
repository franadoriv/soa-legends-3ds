void fn_80296ED4(s32 mode);
extern u32 lbl_80346A20;
extern u32 lbl_80346A24;
extern u32 lbl_80346A28;
extern s32 lbl_80346A2C;
extern u32 lbl_80347F3C;

/* NON_MATCHING: fn_8029D0F4 - Texture setup temporaries and LOD-switch scheduling differ with the stock compiler. */
/* ORIGINAL_BUG: fn_8029D0F4 - With mipmaps enabled and width outside 8,16,32,64,128,256,512,1024, maxLod is read without assignment. */
void fn_8029D0F4(s32 attr, s16 v) {
    GXTexObj tex;
    GXTlutObj tlut;
    NjTexRef* ref;
    NjTexMem* mem;
    s32 wrapT = GX_REPEAT;
    s32 wrapS = GX_REPEAT;
    u32 mipmap;
    u32 tlutId;
    s32 paletteBytes;
    f32 maxLod;
    f32 minLod;

    ref = lbl_803457A8.texlist->textures[v & 0x1fff].texaddr;
    if (attr & 0x2000) {
        wrapS = GX_CLAMP;
    } else if (attr & 0x8000) {
        wrapS = GX_MIRROR;
    }
    if (attr & 0x1000) {
        wrapT = GX_CLAMP;
    } else if (attr & 0x4000) {
        wrapT = GX_MIRROR;
    }
    if (lbl_803457A8.h20 != wrapT || lbl_803457A8.h1e != wrapS) {
        lbl_803457A8.w48 = -1;
    }
    if ((u16)lbl_803457A8.f18 != (((u32)v >> 1) & 0x6000)) {
        fn_80296ED4(((u32)v >> 1) & 0x6000);
        lbl_803457A8.w48 = -1;
    }
    mem = ref->mem;
    lbl_803457A8.w48 = mem->id;
    lbl_803457A8.w4c = ref->key;
    if (lbl_803457A8.h20 != wrapT || lbl_803457A8.h1e != wrapS) {
        lbl_803457A8.w48 = -1;
    }
    mipmap = mem->body.flags >> 31;
    if (mem->body.flags & 0x40000000) {
        if ((u8)mem->body.w00 == GX_TF_C8) {
            paletteBytes = 0x200;
            tlutId = lbl_80346A20;
            if (lbl_80346A2C != 0) {
                GXInitTlutObj(&tlut, mem->body.data, mem->body.w08, 0x100);
                GXLoadTlut(&tlut, tlutId);
            }
        } else {
            paletteBytes = 0x20;
            tlutId = lbl_80347F3C;
            if (lbl_80346A2C != 0) {
                GXInitTlutObj(&tlut, mem->body.data, mem->body.w08, 0x10);
                GXLoadTlut(&tlut, tlutId);
            }
        }
        GXInitTexObjCI(&tex, mem->body.data + paletteBytes, (u16)mem->body.w0c,
                      (u16)mem->body.w10, (u8)mem->body.w00, wrapS, wrapT, mipmap, tlutId);
    } else if (mem->body.flags & 0x8000) {
        if ((u8)mem->body.w00 == GX_TF_C8) {
            tlutId = lbl_80346A28 + ((u32)lbl_803457A8.w4c >> 4);
        } else {
            tlutId = lbl_80346A24 + (u32)lbl_803457A8.w4c;
        }
        GXInitTexObjCI(&tex, mem->body.data, (u16)mem->body.w0c, (u16)mem->body.w10,
                      (u8)mem->body.w00, wrapS, wrapT, mipmap, tlutId);
    } else {
        GXInitTexObj(&tex, mem->body.data, (u16)mem->body.w0c, (u16)mem->body.w10,
                     (u8)mem->body.w00, wrapS, wrapT, mipmap);
    }
    if (mipmap != 0) {
        switch (mem->body.w0c) {
        case 8: maxLod = 3.0f; break;
        case 16: maxLod = 4.0f; break;
        case 32: maxLod = 5.0f; break;
        case 64: maxLod = 6.0f; break;
        case 128: maxLod = 7.0f; break;
        case 256: maxLod = 8.0f; break;
        case 512: maxLod = 9.0f; break;
        case 1024: maxLod = 10.0f; break;
        }
        minLod = 0.0f;
    } else {
        maxLod = 0.0f;
        minLod = maxLod;
    }
    if (lbl_80347F78 != 0) {
        ((void (*)(s32))lbl_80347F78)(((u32)attr >> 8) & 0xf);
    }
    if (mipmap != 0) {
        if (mem->body.flags & 0x40000000) {
            switch ((u16)lbl_803457A8.f18) {
            case 0:
                lbl_803457A8.h1a = GX_NEAR_MIP_NEAR;
                lbl_803457A8.h1c = GX_NEAR;
                break;
            case 0x2000:
                lbl_803457A8.h1a = GX_LIN_MIP_NEAR;
                lbl_803457A8.h1c = GX_LINEAR;
                break;
            case 0x4000:
                lbl_803457A8.h1a = GX_NEAR_MIP_NEAR;
                lbl_803457A8.h1c = GX_LINEAR;
                break;
            case 0x6000:
                lbl_803457A8.h1a = GX_LIN_MIP_NEAR;
                lbl_803457A8.h1c = GX_LINEAR;
                break;
            }
        } else {
            switch ((u16)lbl_803457A8.f18) {
            case 0:
                lbl_803457A8.h1a = GX_NEAR_MIP_NEAR;
                lbl_803457A8.h1c = GX_NEAR;
                break;
            case 0x2000:
                lbl_803457A8.h1a = GX_LIN_MIP_NEAR;
                lbl_803457A8.h1c = GX_LINEAR;
                break;
            case 0x4000:
                lbl_803457A8.h1a = GX_NEAR_MIP_LIN;
                lbl_803457A8.h1c = GX_LINEAR;
                break;
            case 0x6000:
                lbl_803457A8.h1a = GX_LIN_MIP_LIN;
                lbl_803457A8.h1c = GX_LINEAR;
                break;
            }
        }
    } else {
        switch ((u16)lbl_803457A8.f18) {
        case 0:
            lbl_803457A8.h1a = GX_NEAR;
            lbl_803457A8.h1c = GX_NEAR;
            break;
        case 0x2000:
            lbl_803457A8.h1a = GX_LINEAR;
            lbl_803457A8.h1c = GX_LINEAR;
            break;
        case 0x4000:
            lbl_803457A8.h1a = GX_NEAR;
            lbl_803457A8.h1c = GX_NEAR;
            break;
        case 0x6000:
            lbl_803457A8.h1a = GX_NEAR;
            lbl_803457A8.h1c = GX_NEAR;
            break;
        }
    }
    GXInitTexObjLOD(&tex, lbl_803457A8.h1a, lbl_803457A8.h1c, minLod, maxLod,
                    lbl_803457A8.f14, (u8)lbl_803457A8.f06, (u8)lbl_803457A8.f08,
                    (u16)lbl_803457A8.f0A);
    GXLoadTexObj(&tex, GX_TEXMAP0);
}
