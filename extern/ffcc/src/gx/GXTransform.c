#include <string.h>

#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>

#include "dolphin/gx/__gx.h"
#include "PowerPC_EABI_Support/Runtime/runtime.h"

/*
 * --INFO--
 * PAL Address: 0x801A6204
 * PAL Size: 372b
 * EN Address: TODO
 * EN Size: TODO
 * JP Address: TODO
 * JP Size: TODO
 */
void GXProject(f32 x, f32 y, f32 z, const Mtx mtx, const f32* pm, const f32* vp, f32* sx, f32* sy, f32* sz) {
    Vec peye;
    f32 xc;
    f32 yc;
    f32 zc;
    f32 wc;

    ASSERTMSGLINE(168, pm && vp && sx && sy && sz, "GXGet*: invalid null pointer");

    peye.x = mtx[0][3] + ((mtx[0][2] * z) + ((mtx[0][0] * x) + (mtx[0][1] * y)));
    peye.y = mtx[1][3] + ((mtx[1][2] * z) + ((mtx[1][0] * x) + (mtx[1][1] * y)));
    peye.z = mtx[2][3] + ((mtx[2][2] * z) + ((mtx[2][0] * x) + (mtx[2][1] * y)));

    if (pm[0] == 0.0f) {
        xc = (peye.x * pm[1]) + (peye.z * pm[2]);
        yc = (peye.y * pm[3]) + (peye.z * pm[4]);
        zc = pm[6] + (peye.z * pm[5]);
        wc = 1.0f / -peye.z;
    } else {
        xc = pm[2] + (peye.x * pm[1]);
        yc = pm[4] + (peye.y * pm[3]);
        zc = pm[6] + (peye.z * pm[5]);
        wc = 1.0f;
    }

    *sx = (vp[2] / 2.0f) + (vp[0] + (wc * (xc * vp[2] / 2.0f)));
    *sy = (vp[3] / 2.0f) + (vp[1] + (wc * (-yc * vp[3] / 2.0f)));
    *sz = vp[5] + (wc * (zc * (vp[5] - vp[4])));
}

#ifdef PORT_GX_HOST
/* For the test of one of Ninja's meshes against what the screen shows (port/host/ninja_native.c, SOAL_NM_CULL): the
 * transform unit's words a vertex's place on the screen comes from, as this library wrote them last: the projection
 * (0x1020 to 0x1026), the viewport (0x101A to 0x101F), the scissor box offset (raster register 0x59) and the clip
 * mode (0x1005). While a display list is recorded they are a guess of what the registers will hold when the list is
 * called: the list's own NM_LIST_VIEW has the framer compare them then (ninja_native.h). */
int port_gx_xf_same_words(u32 address, const u32* words, u32 count); /* gfx_fifo.c */
#define VIEW_WORDS 15
static u32 view_shadow[VIEW_WORDS];
static u32 view_known;
static u32 view_changes; /* counts the writes that changed one of them */
static inline u32 view_bits(f32 value) {
    u32 bits;
    memcpy(&bits, &value, 4);
    return bits;
}
static inline void view_set(u32 i, u32 word) {
    if (view_shadow[i] != word || !(view_known & 1u << i)) view_changes++;
    view_shadow[i] = word;
    view_known |= 1u << i;
}
#define VIEW_SET(i, word) view_set((i), (word))
#define VIEW_PROJECTION()                                                                                              \
    do {                                                                                                               \
        int view_i;                                                                                                    \
        for (view_i = 0; view_i < 6; view_i++) VIEW_SET(view_i, view_bits(gx->projMtx[view_i]));                       \
        VIEW_SET(6, gx->projType);                                                                                     \
    } while (0)
int port_gx_view_shadow(u32* words) {
    if (view_known != (1u << VIEW_WORDS) - 1) return 0;
    memcpy(words, view_shadow, sizeof view_shadow);
    return 1;
}
/* Whether they are all known, and in `*epoch` a number that is another after any of them changed. */
int port_gx_view_shadow_epoch(u32* epoch) {
    *epoch = view_changes;
    return view_known == (1u << VIEW_WORDS) - 1;
}
/* The position matrices or the current one written, or a display list begun, ended or called (GXDisplayList.c). */
u32 port_gx_view_loads;
#define VIEW_LOAD() (port_gx_view_loads++)
#else
#define VIEW_SET(i, word) ((void)0)
#define VIEW_PROJECTION() ((void)0)
#define VIEW_LOAD() ((void)0)
#endif

void GXSetProjection(const Mtx44 mtx, GXProjectionType type) {
    CHECK_GXBEGIN(295, "GXSetProjection");

    gx->projType = type;
    gx->projMtx[0] = GX_GUEST_F32(mtx[0][0]);
    gx->projMtx[2] = GX_GUEST_F32(mtx[1][1]);
    gx->projMtx[4] = GX_GUEST_F32(mtx[2][2]);
    gx->projMtx[5] = GX_GUEST_F32(mtx[2][3]);
    if (type == GX_ORTHOGRAPHIC) {
        gx->projMtx[1] = GX_GUEST_F32(mtx[0][3]);
        gx->projMtx[3] = GX_GUEST_F32(mtx[1][3]);
    } else {
        gx->projMtx[1] = GX_GUEST_F32(mtx[0][2]);
        gx->projMtx[3] = GX_GUEST_F32(mtx[1][2]);
    }
    VIEW_PROJECTION();
#ifdef PORT_GX_HOST
    /* A projection the transform unit already holds is not written again (gfx_fifo.c port_gx_xf_same_words): Ninja's
     * fn_8029C8A0 sets the same one before many models. */
    {
        u32 words[7];
        int i;
        for (i = 0; i < 6; i++) words[i] = view_bits(gx->projMtx[i]);
        words[6] = gx->projType;
        if (port_gx_xf_same_words(0x1020, words, 7)) {
            port_wg_quick.dropped++;
            gx->bpSentNot = 1;
            return;
        }
    }
#endif

    GX_WRITE_U8(0x10);
    GX_WRITE_U32(0x00061020);
    GX_WRITE_F32(gx->projMtx[0]);
    GX_WRITE_F32(gx->projMtx[1]);
    GX_WRITE_F32(gx->projMtx[2]);
    GX_WRITE_F32(gx->projMtx[3]);
    GX_WRITE_F32(gx->projMtx[4]);
    GX_WRITE_F32(gx->projMtx[5]);
    GX_WRITE_U32(gx->projType);
    gx->bpSentNot = 1;
}

void GXSetProjectionv(const f32* ptr) {
    CHECK_GXBEGIN(339, "GXSetProjectionv");

    gx->projType = (u32)ptr[0];
    gx->projMtx[0] = ptr[1];
    gx->projMtx[1] = ptr[2];
    gx->projMtx[2] = ptr[3];
    gx->projMtx[3] = ptr[4];
    gx->projMtx[4] = ptr[5];
    gx->projMtx[5] = ptr[6];
    VIEW_PROJECTION();

    GX_WRITE_U8(0x10);
    GX_WRITE_U32(0x00061020);
    GX_WRITE_F32(gx->projMtx[0]);
    GX_WRITE_F32(gx->projMtx[1]);
    GX_WRITE_F32(gx->projMtx[2]);
    GX_WRITE_F32(gx->projMtx[3]);
    GX_WRITE_F32(gx->projMtx[4]);
    GX_WRITE_F32(gx->projMtx[5]);
    GX_WRITE_U32(gx->projType);
    gx->bpSentNot = 1;
}

void GXGetProjectionv(f32* ptr) {
    ASSERTMSGLINE(370, ptr, "GXGet*: invalid null pointer");

    ptr[0] = (f32)gx->projType;
    ptr[1] = gx->projMtx[0];
    ptr[2] = gx->projMtx[1];
    ptr[3] = gx->projMtx[2];
    ptr[4] = gx->projMtx[3];
    ptr[5] = gx->projMtx[4];
    ptr[6] = gx->projMtx[5];
}

#ifdef PORT_GX_HOST
/* The library as host code: the matrix is in guest memory, big-endian floats as the pipe wants them. */
static inline void WriteMTXPS4x3(const f32 mtx[3][4], volatile f32* dest) {
    port_gx_put_guest_words(mtx, 12);
}

static inline void WriteMTXPS3x3from3x4(const f32 mtx[3][4], volatile f32* dest) {
    port_gx_put_guest_words(mtx[0], 3);
    port_gx_put_guest_words(mtx[1], 3);
    port_gx_put_guest_words(mtx[2], 3);
}

static inline void WriteMTXPS4x2(const f32 mtx[2][4], volatile f32* dest) {
    port_gx_put_guest_words(mtx, 8);
}

/* A load of what the transform unit already holds is not written (gfx_fifo.c port_gx_xf_same): Ninja loads the
 * same matrices again before most models. */
int port_gx_xf_same(u32 address, const void* words, u32 count);
#define MTX_KEPT(test) do { if (test) { port_wg_quick.dropped++; return; } } while (0)
/* Matrix memory or the matrix indices written, or a display list begun, ended or called (GXDisplayList.c): counted,
 * for port_gx_matrices_kept's look at the display list being recorded. */
u32 port_gx_matrix_loads;
#define MTX_LOAD() (port_gx_matrix_loads++)
long port_setting_number(const char* name, long fallback);
#else
#define MTX_KEPT(test) do { } while (0)
#define MTX_LOAD() ((void)0)
#define qr0 0

static inline void WriteMTXPS4x3(register const f32 mtx[3][4], register volatile f32* dest) {
    register f32 a00_a01;
    register f32 a02_a03;
    register f32 a10_a11;
    register f32 a12_a13;
    register f32 a20_a21;
    register f32 a22_a23;

    asm {
        psq_l a00_a01, 0x00(mtx), 0, qr0
        psq_l a02_a03, 0x08(mtx), 0, qr0
        psq_l a10_a11, 0x10(mtx), 0, qr0
        psq_l a12_a13, 0x18(mtx), 0, qr0
        psq_l a20_a21, 0x20(mtx), 0, qr0
        psq_l a22_a23, 0x28(mtx), 0, qr0
        psq_st a00_a01, 0(dest), 0, qr0
        psq_st a02_a03, 0(dest), 0, qr0
        psq_st a10_a11, 0(dest), 0, qr0
        psq_st a12_a13, 0(dest), 0, qr0
        psq_st a20_a21, 0(dest), 0, qr0
        psq_st a22_a23, 0(dest), 0, qr0
    }
}

static inline void WriteMTXPS3x3from3x4(register const f32 mtx[3][4], register volatile f32* dest) {
    register f32 a00_a01;
    register f32 a02_a03;
    register f32 a10_a11;
    register f32 a12_a13;
    register f32 a20_a21;
    register f32 a22_a23;

    asm {
        psq_l  a00_a01, 0x00(mtx), 0, qr0
        lfs    a02_a03, 0x08(mtx)
        psq_l  a10_a11, 0x10(mtx), 0, qr0
        lfs    a12_a13, 0x18(mtx)
        psq_l  a20_a21, 0x20(mtx), 0, qr0
        lfs    a22_a23, 0x28(mtx)
        psq_st a00_a01, 0(dest), 0, qr0
        stfs   a02_a03, 0(dest)
        psq_st a10_a11, 0(dest), 0, qr0
        stfs   a12_a13, 0(dest)
        psq_st a20_a21, 0(dest), 0, qr0
        stfs   a22_a23, 0(dest)
    }
}

static inline void WriteMTXPS4x2(register const f32 mtx[2][4], register volatile f32* dest) {
    register f32 a00_a01;
    register f32 a02_a03;
    register f32 a10_a11;
    register f32 a12_a13;

    asm {
        psq_l a00_a01, 0x00(mtx), 0, qr0
        psq_l a02_a03, 0x08(mtx), 0, qr0
        psq_l a10_a11, 0x10(mtx), 0, qr0
        psq_l a12_a13, 0x18(mtx), 0, qr0
        psq_st a00_a01, 0(dest), 0, qr0
        psq_st a02_a03, 0(dest), 0, qr0
        psq_st a10_a11, 0(dest), 0, qr0
        psq_st a12_a13, 0(dest), 0, qr0
    }
}

#endif

#define GX_WRITE_MTX_ELEM(addr, value) \
do { \
    f32 xfData = (value); \
    GX_WRITE_F32(value); \
    VERIF_MTXLIGHT((addr), *(u32*)&xfData); \
} while (0)

void GXLoadPosMtxImm(const Mtx mtx, u32 id) {
    u32 reg;
    u32 addr;

    CHECK_GXBEGIN(507, "GXLoadPosMtxImm");

    MTX_LOAD();
    VIEW_LOAD();
    addr = id * 4;
    reg = addr | 0xB0000;
    MTX_KEPT(port_gx_xf_same(addr, mtx, 12));

    GX_WRITE_U8(0x10);
    GX_WRITE_U32(reg);
#if DEBUG
    GX_WRITE_MTX_ELEM(addr + 0, mtx[0][0]);
    GX_WRITE_MTX_ELEM(addr + 1, mtx[0][1]);
    GX_WRITE_MTX_ELEM(addr + 2, mtx[0][2]);
    GX_WRITE_MTX_ELEM(addr + 3, mtx[0][3]);
    GX_WRITE_MTX_ELEM(addr + 4, mtx[1][0]);
    GX_WRITE_MTX_ELEM(addr + 5, mtx[1][1]);
    GX_WRITE_MTX_ELEM(addr + 6, mtx[1][2]);
    GX_WRITE_MTX_ELEM(addr + 7, mtx[1][3]);
    GX_WRITE_MTX_ELEM(addr + 8, mtx[2][0]);
    GX_WRITE_MTX_ELEM(addr + 9, mtx[2][1]);
    GX_WRITE_MTX_ELEM(addr + 10, mtx[2][2]);
    GX_WRITE_MTX_ELEM(addr + 11, mtx[2][3]);
#else
    WriteMTXPS4x3(mtx, &GXWGFifo.f32);
#endif
}

void GXLoadNrmMtxImm(const Mtx mtx, u32 id) {
    u32 reg;
    u32 addr;

    CHECK_GXBEGIN(588, "GXLoadNrmMtxImm");

    MTX_LOAD();
    addr = id * 3 + 0x400;
    reg = addr | 0x80000;
    MTX_KEPT(port_gx_xf_same(addr, mtx[0], 3) && port_gx_xf_same(addr + 3, mtx[1], 3) &&
             port_gx_xf_same(addr + 6, mtx[2], 3));

    GX_WRITE_U8(0x10);
    GX_WRITE_U32(reg);
#if DEBUG
    GX_WRITE_MTX_ELEM(addr + 0, mtx[0][0]);
    GX_WRITE_MTX_ELEM(addr + 1, mtx[0][1]);
    GX_WRITE_MTX_ELEM(addr + 2, mtx[0][2]);
    GX_WRITE_MTX_ELEM(addr + 3, mtx[1][0]);
    GX_WRITE_MTX_ELEM(addr + 4, mtx[1][1]);
    GX_WRITE_MTX_ELEM(addr + 5, mtx[1][2]);
    GX_WRITE_MTX_ELEM(addr + 6, mtx[2][0]);
    GX_WRITE_MTX_ELEM(addr + 7, mtx[2][1]);
    GX_WRITE_MTX_ELEM(addr + 8, mtx[2][2]);
#else
    WriteMTXPS3x3from3x4(mtx, &GXWGFifo.f32);
#endif
}

void GXSetCurrentMtx(u32 id) {
    CHECK_GXBEGIN(708, "GXSetCurrentMtx");
    gx->matIdxA = (gx->matIdxA & 0xFFFFFFC0) | id;
    VIEW_LOAD();
    __GXSetMatrixIndex(0);
}

#ifdef PORT_GX_HOST
int port_gx_matrix_index_same(u32 value);

/* The loads port_gx_matrices_loaded saw last, in the display list being recorded: until another matrix load or
 * the list's end (port_gx_matrix_loads), every node of a model recorded into it after the first would only load
 * them again. SOAL_GX_LIST_MATRICES=0: not looked at. */
static struct {
    int on;
    u32 loads, id, tex_id;
    int identity; /* view_identity_of(pos) */
    u32 pos[12], tex[12];
} list_matrices = {-1, ~0u};

/* The same in the pipe: what the last loads there left (fn_8029C8A0's four calls, or a check that found them all
 * in the registers' copy), until another matrix load, a write of the matrices' numbers or a display list
 * (port_gx_matrix_loads), and while the numbers' register is as it was then. Only the library writes matrices and
 * their numbers into the pipe, so nothing else can have changed them. SOAL_GX_PIPE_MATRICES=0: every time by the
 * registers' copy (port_gx_xf_same). */
static struct {
    int on;
    u32 loads, id, tex_id, index;
    int identity; /* view_identity_of(pos) */
    u32 pos[12], tex[12];
} pipe_matrices = {-1, ~0u};

/* Whether the two matrices (guest memory) are the kept ones, word by word (read in place: a copy of more than 16
 * bytes is a call of memcpy). */
typedef u32 __attribute__((may_alias)) MtxWord;
static int matrices_equal(const u32* kept_pos, const f32 pos[3][4], const u32* kept_tex, const f32 tex[3][4]) {
    const MtxWord *p = (const MtxWord*)(const void*)pos, *t = (const MtxWord*)(const void*)tex;
    u32 differ = 0, i;
    for (i = 0; i < 12; i++) differ |= (p[i] ^ kept_pos[i]) | (t[i] ^ kept_tex[i]);
    return !differ;
}

static int view_identity_of(const f32 pos[3][4]);

static void pipe_matrices_set(const f32 pos[3][4], u32 id, const f32 tex[3][4], u32 tex_id) {
    pipe_matrices.identity = view_identity_of(pos);
    pipe_matrices.loads = port_gx_matrix_loads;
    pipe_matrices.id = id, pipe_matrices.tex_id = tex_id;
    pipe_matrices.index = gx->matIdxA;
    memcpy(pipe_matrices.pos, pos, 48);
    memcpy(pipe_matrices.tex, tex, 48);
}

/* What fn_8029C8A0 left as the position matrix of the draws that follow (port_gx_matrices_kept, _loaded), for
 * port_gx_view_identity: whether it is the identity, until a position matrix or the current matrix's number is
 * written or a display list is begun, ended or called (port_gx_view_loads). */
static struct {
    u32 loads, id;
    int identity;
} view_matrices = {~0u, 0, 0};

static int view_identity_of(const f32 pos[3][4]) {
    static const u8 one_bytes[4] = {0x3F, 0x80, 0, 0}; /* 1.0f as the console stores it */
    const MtxWord* w = (const MtxWord*)(const void*)pos;
    u32 one;
    memcpy(&one, one_bytes, 4);
    return w[0] == one && w[5] == one && w[10] == one && !(w[1] | w[2] | w[3] | w[4] | w[6] | w[7] | w[8] | w[9] | w[11]);
}

/* (identity: view_identity_of(pos), known already where the matrices were found to be kept ones) */
static void view_matrices_note(u32 id, int identity) {
    view_matrices.loads = port_gx_view_loads;
    view_matrices.id = id;
    view_matrices.identity = identity;
}

static void view_matrices_set(const f32 pos[3][4], u32 id) {
    view_matrices_note(id, view_identity_of(pos));
}

/* Whether the next draw's position matrix is known to be the identity (the matrix fn_8029C8A0 loads, in the stream
 * the draw goes into: the pipe, or the display list being recorded). */
int port_gx_view_identity(void) {
    return view_matrices.identity && view_matrices.loads == port_gx_view_loads &&
           (gx->matIdxA & 0x3F) == view_matrices.id;
}

/* For Ninja's fn_8029C8A0, which loads the same matrices before most models (every matrix operation of Ninja's marks
 * them to be loaded again): GXLoadPosMtxImm(pos, id), GXLoadNrmMtxImm(pos, id), GXLoadTexMtxImm(tex, tex_id,
 * GX_MTX3x4) and GXSetCurrentMtx(id) would all change nothing (port_gx_xf_same; while a display list is recorded:
 * the list already loads them, and nothing since). Then the GX state is left as they would leave it and 1 is
 * returned: the caller makes none of them. */
int port_gx_matrices_kept(const f32 pos[3][4], u32 id, const f32 tex[3][4], u32 tex_id) {
    u32 nrm = id * 3 + 0x400;

    if (gx->inDispList) {
        if (list_matrices.on < 0) list_matrices.on = port_setting_number("SOAL_GX_LIST_MATRICES", 1) != 0;
        if (!list_matrices.on || list_matrices.loads != port_gx_matrix_loads || list_matrices.id != id ||
            list_matrices.tex_id != tex_id || (gx->matIdxA & 0x3F) != id ||
            !matrices_equal(list_matrices.pos, pos, list_matrices.tex, tex)) {
            return 0;
        }
        gx->bpSentNot = 1; /* __GXSetMatrixIndex's */
        port_wg_quick.dropped += 5;
        view_matrices_note(id, list_matrices.identity);
        return 1;
    }
    if ((gx->matIdxA & 0x3F) != id) return 0;
    if (pipe_matrices.on < 0) pipe_matrices.on = port_setting_number("SOAL_GX_PIPE_MATRICES", 1) != 0;
    if (!pipe_matrices.on || pipe_matrices.loads != port_gx_matrix_loads || pipe_matrices.id != id ||
        pipe_matrices.tex_id != tex_id || pipe_matrices.index != gx->matIdxA ||
        !matrices_equal(pipe_matrices.pos, pos, pipe_matrices.tex, tex)) {
        if (!port_gx_matrix_index_same(gx->matIdxA) || !port_gx_xf_same(id * 4, pos, 12) ||
            !port_gx_xf_same(nrm, pos[0], 3) || !port_gx_xf_same(nrm + 3, pos[1], 3) ||
            !port_gx_xf_same(nrm + 6, pos[2], 3) || !port_gx_xf_same(tex_id * 4, tex, 12)) {
            return 0;
        }
        pipe_matrices_set(pos, id, tex, tex_id);
    }
    gx->bpSentNot = 1; /* __GXSetMatrixIndex's */
    port_wg_quick.dropped += 5;
    view_matrices_note(id, pipe_matrices.identity);
    return 1;
}

/* fn_8029C8A0 has made the four calls: while a list is recorded, what they loaded. */
void port_gx_matrices_loaded(const f32 pos[3][4], u32 id, const f32 tex[3][4], u32 tex_id) {
    view_matrices_set(pos, id);
    if (!gx->inDispList) {
        pipe_matrices_set(pos, id, tex, tex_id);
        return;
    }
    list_matrices.identity = view_matrices.identity;
    list_matrices.loads = port_gx_matrix_loads;
    list_matrices.id = id, list_matrices.tex_id = tex_id;
    memcpy(list_matrices.pos, pos, 48);
    memcpy(list_matrices.tex, tex, 48);
}
#endif

void GXLoadTexMtxImm(const f32 mtx[][4], u32 id, GXTexMtxType type) {
    u32 reg;
    u32 addr;
    u32 count;

    CHECK_GXBEGIN(741, "GXLoadTexMtxImm");

    MTX_LOAD();
    if (id >= GX_PTTEXMTX0) {
        addr = (id - GX_PTTEXMTX0) * 4 + 0x500;
        ASSERTMSGLINE(751, type == GX_MTX3x4, "GXLoadTexMtx: Invalid matrix type");
    } else {
        addr = id * 4;
    }
    count = (type == GX_MTX2x4) ? 8 : 12;
    reg = addr | ((count - 1) << 16);
    MTX_KEPT(port_gx_xf_same(addr, mtx, count));

    GX_WRITE_U8(0x10);
    GX_WRITE_U32(reg);
#if DEBUG
    GX_WRITE_MTX_ELEM(addr + 0, mtx[0][0]);
    GX_WRITE_MTX_ELEM(addr + 1, mtx[0][1]);
    GX_WRITE_MTX_ELEM(addr + 2, mtx[0][2]);
    GX_WRITE_MTX_ELEM(addr + 3, mtx[0][3]);
    GX_WRITE_MTX_ELEM(addr + 4, mtx[1][0]);
    GX_WRITE_MTX_ELEM(addr + 5, mtx[1][1]);
    GX_WRITE_MTX_ELEM(addr + 6, mtx[1][2]);
    GX_WRITE_MTX_ELEM(addr + 7, mtx[1][3]);
    if (type == GX_MTX3x4) {
        GX_WRITE_MTX_ELEM(addr + 8, mtx[2][0]);
        GX_WRITE_MTX_ELEM(addr + 9, mtx[2][1]);
        GX_WRITE_MTX_ELEM(addr + 10, mtx[2][2]);
        GX_WRITE_MTX_ELEM(addr + 11, mtx[2][3]);
    }
#else
    if (type == GX_MTX3x4) {
        WriteMTXPS4x3(mtx, &GXWGFifo.f32);
    } else {
        WriteMTXPS4x2(mtx, &GXWGFifo.f32);
    }
#endif
}

// Loads texture matrix `id` from entry `mtx_indx` of the indexed matrix array (CP command 0x30)
// instead of sending the matrix itself.
void GXLoadTexMtxIndx(u16 mtx_indx, u32 id, GXTexMtxType type) {
    u32 reg;
    u32 addr;
    u32 count;

    MTX_LOAD();
    if (id >= GX_PTTEXMTX0) {
        addr = (id - GX_PTTEXMTX0) * 4 + 0x500;
    } else {
        addr = id * 4;
    }
    count = (type == GX_MTX2x4) ? 8 : 12;
    reg = addr;
    reg = (reg & 0xFFFF0FFF) | ((count - 1) << 12);
    reg = (reg & 0x0000FFFF) | ((u32)mtx_indx << 16);

    GX_WRITE_U8(0x30);
    GX_WRITE_U32(reg);
}

#pragma dont_inline on
/*
 * --INFO--
 * PAL Address: 0x801A66D8
 * PAL Size: 260b
 * EN Address: TODO
 * EN Size: TODO
 * JP Address: TODO
 * JP Size: TODO
 */
void GXSetViewportJitter(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz, u32 field) {
    f32 sx;
    f32 sy;
    f32 sz;
    f32 ox;
    f32 oy;
    f32 oz;
    f32 zmin;
    f32 zmax;
    u32 reg;

    CHECK_GXBEGIN(903, "GXSetViewport");  // not the correct function name

    if (field == 0) {
        top -= 0.5f;
    }

    sx = wd / 2.0f;
    sy = -ht / 2.0f;
    ox = 342.0f + (left + (wd / 2.0f));
    oy = 342.0f + (top + (ht / 2.0f));
    zmin = 1.6777215e7f * nearz;
    zmax = 1.6777215e7f * farz;
    sz = zmax - zmin;
    oz = zmax;
    gx->vpLeft = left;
    gx->vpTop = top;
    gx->vpWd = wd;
    gx->vpHt = ht;
    gx->vpNearz = nearz;
    gx->vpFarz = farz;

    if (gx->fgRange != 0) {
        __GXSetRange(nearz, gx->fgSideX);
    }

    reg = 0x5101A;
    GX_WRITE_U8(0x10);
    GX_WRITE_U32(reg);
    GX_WRITE_XF_REG_F(26, sx);
    GX_WRITE_XF_REG_F(27, sy);
    GX_WRITE_XF_REG_F(28, sz);
    GX_WRITE_XF_REG_F(29, ox);
    GX_WRITE_XF_REG_F(30, oy);
    GX_WRITE_XF_REG_F(31, oz);
#ifdef PORT_GX_HOST
    VIEW_SET(7, view_bits(sx));
    VIEW_SET(8, view_bits(sy));
    VIEW_SET(9, view_bits(sz));
    VIEW_SET(10, view_bits(ox));
    VIEW_SET(11, view_bits(oy));
    VIEW_SET(12, view_bits(oz));
#endif
    gx->bpSentNot = 1;
}

#pragma dont_inline reset

void GXSetViewport(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz) {
    GXSetViewportJitter(left, top, wd, ht, nearz, farz, 1);
}

void GXGetViewportv(f32* vp) {
    ASSERTMSGLINE(968, vp, "GXGet*: invalid null pointer");

    vp[0] = gx->vpLeft;
    vp[1] = gx->vpTop;
    vp[2] = gx->vpWd;
    vp[3] = gx->vpHt;
    vp[4] = gx->vpNearz;
    vp[5] = gx->vpFarz;
}

void GXSetScissor(u32 left, u32 top, u32 wd, u32 ht) {
    u32 topOrigin;
    u32 leftOrigin;
    u32 bottom;
    u32 right;

    CHECK_GXBEGIN(1048, "GXSetScissor");
    ASSERTMSGLINE(1049, left < 1706, "GXSetScissor: Left origin > 1708");
    ASSERTMSGLINE(1050, top < 1706, "GXSetScissor: top origin > 1708");
    ASSERTMSGLINE(1051, left + wd < 1706, "GXSetScissor: right edge > 1708");
    ASSERTMSGLINE(1052, top + ht < 1706, "GXSetScissor: bottom edge > 1708");

    leftOrigin = left + 0x156;
    topOrigin = top + 0x156;
    right = (leftOrigin + wd) - 1;
    bottom = (topOrigin + ht) - 1;

    gx->suScis0 = (gx->suScis0 & 0xFFFFF800) | topOrigin;
    gx->suScis0 = (gx->suScis0 & 0xFF800FFF) | (leftOrigin << 12);
    gx->suScis1 = (gx->suScis1 & 0xFFFFF800) | bottom;
    gx->suScis1 = (gx->suScis1 & 0xFF800FFF) | (right << 12);

    GX_WRITE_RAS_REG(gx->suScis0);
    GX_WRITE_RAS_REG(gx->suScis1);
    gx->bpSentNot = 0;
}

/*
 * --INFO--
 * PAL Address: 0x801A68C8
 * PAL Size: 64b
 * EN Address: TODO
 * EN Size: TODO
 * JP Address: TODO
 * JP Size: TODO
 */
void GXSetScissorBoxOffset(s32 x_off, s32 y_off) {
    u32 reg;

    CHECK_GXBEGIN(1119, "GXSetScissorBoxOffset");

    ASSERTMSGLINE(1122, (u32)(x_off + 342) < 2048, "GXSetScissorBoxOffset: Invalid X offset");
    ASSERTMSGLINE(1124, (u32)(y_off + 342) < 2048, "GXSetScissorBoxOffset: Invalid Y offset");

    x_off += 0x156;
    y_off += 0x156;
    x_off = ((u32)x_off >> 1) & 0xFFF003FF;
    y_off = (y_off << 9) & 0xFFFFFC00;
    reg = ((u32)x_off | (u32)y_off) & 0x00FFFFFF;
    reg |= 0x59000000;
    GX_WRITE_RAS_REG(reg);
    VIEW_SET(13, reg & 0xFFFFFF);
    gx->bpSentNot = 0;
}

void GXSetClipMode(GXClipMode mode) {
    CHECK_GXBEGIN(1151, "GXSetClipMode");
    GX_WRITE_XF_REG(5, mode);
    VIEW_SET(14, (u32)mode);
    gx->bpSentNot = 1;
}

void __GXSetMatrixIndex(GXAttr matIdxAttr) {
    MTX_LOAD();
    if (matIdxAttr < GX_VA_TEX4MTXIDX) {
        GX_WRITE_SOME_REG4(8, 0x30, gx->matIdxA, -12);
        GX_WRITE_XF_REG(24, gx->matIdxA);
    } else {
        GX_WRITE_SOME_REG4(8, 0x40, gx->matIdxB, -12);
        GX_WRITE_XF_REG(25, gx->matIdxB);
    }
    gx->bpSentNot = 1;
}
