/* Register writes that host code computes instead of making GX calls (port/host/nm_state.c: the materials and
 * textures of Ninja's models, docs/native-models.md), and their way to the drawing thread. Shared by the host code,
 * the GX library (port_gx_apply, extern/sdk/dolphin/gx/GXGeometry.c) and gfx_fifo.c (port_gx_registers). No header
 * of the SDK here. */
#ifndef PORT_GX_STATE_H
#define PORT_GX_STATE_H

/* Plain C types: the GX library's sources see the SDK's headers, not the C library's. */
/* One write. For a register the GX library keeps a copy of (its shadow, __GXData), the fields of `mask` take those
 * of `value` in that copy, as the library's own setters would set them, and the whole register is then written;
 * the other fields stay as the copy has them (what the library's read-modify-write leaves). Others are written
 * whole. */
enum {
    PORT_GX_BP,      /* raster register `reg` (0..0xFF), 24 bits */
    PORT_GX_XF,      /* transform unit register 0x1000 + `reg` */
    PORT_GX_TEVC,    /* the colour combiner of stage `reg` (shadow tevc, BP 0xC0 + 2 reg) */
    PORT_GX_TEVA,    /* the alpha combiner of stage `reg` (shadow teva, BP 0xC1 + 2 reg) */
    PORT_GX_TREF,    /* the TEV orders of stages 2 reg and 2 reg + 1 (shadow tref, BP 0x28 + reg) */
    PORT_GX_CMODE0,  /* blending (shadow cmode0, BP 0x41) */
    PORT_GX_PECTRL,  /* pixel control (shadow peCtrl, BP 0x43) */
    PORT_GX_GENMODE, /* genMode (BP 0x00): written after all the others, as GXBegin's __GXSetGenMode would */
    PORT_GX_AMB,     /* ambient colour of channel `reg` (shadow ambColor, XF 0x100A + reg), whole */
    PORT_GX_MAT,     /* material colour of channel `reg` (shadow matColor, XF 0x100C + reg), whole */
    PORT_GX_MATIDXA, /* the matrix indices (shadow matIdxA; CP 0x30 and XF 0x1018) */
    PORT_GX_STAGE,   /* stage `reg`'s texture map and whether it reads a coordinate (shadows texmapId, tevTcEnab):
                      * value the map (0xFF none), mask 1 when it reads one */
    PORT_GX_TEXTURE, /* texture map `reg`: value image0, mask mode0, with their register numbers (shadows tImage0,
                      * tMode0, which give the coordinate scales; the registers are PORT_GX_BP writes) */
    PORT_GX_REGION,  /* texture map `reg`'s TMEM region, the next the default region callback gives (value 1: of the
                      * colour-indexed ones): its two registers */
    PORT_GX_TLUT,    /* texture map `reg`'s palette register, from palette `value`'s region */
};

typedef struct PortGxWrite {
    unsigned char kind;
    unsigned char unused;
    unsigned short reg;
    unsigned int value, mask;
} PortGxWrite;

/* The GX library: applies `count` writes to its shadow, then the coordinate scales and genMode as GXBegin's state
 * would write them, and hands every resulting register to port_gx_registers, or to port_gx_registers_list while a
 * display list is being recorded. 0 when it cannot (the typed way is closed, a mask write is pending, the library is
 * guest code): nothing done, the caller goes the GX library's way. */
int port_gx_apply(const PortGxWrite *writes, unsigned count);
/* port_gx_apply, or when it cannot be (the typed way closed and no list recorded) the registers written through the
 * pipe as the GX library's setters write them; 0 only for more than 64 writes or regions not the library's own. */
int port_gx_apply_any(const PortGxWrite *writes, unsigned count);

/* For a caller that remembers what it applied (nm_state.c's material memo): port_gx_bp_sent gives the flush
 * primitive's flag after an apply; port_gx_kept(flag) stands for applying the same writes again when nothing wrote
 * their registers since (0: state is dirty, apply them). */
int port_gx_kept(int sent);
int port_gx_bp_sent(void);
/* A blend or cull write that leaves the shadow as it is (1: the shadow left as an apply would leave it). */
int port_gx_kept_write(const PortGxWrite *write);
/* The flush primitive's flag as a raster register's write leaves it, for writes kept instead of applied. */
void port_gx_raster_written(void);
/* The flag set back (nm_state.c, port_gx_native_sync): state given to the library late asks for no flush primitive.
 * Such a primitive is sized by the library's vertex descriptor, which a display list called before may have left
 * different from the registers' (the lists restore the library's shadow): the framer then reads it with another
 * size and loses its place in the stream. */
void port_gx_bp_sent_set(int sent);

/* A texture object as GXInitTexObj (or GXInitTexObjCI with `ci`) and GXInitTexObjLOD make it, loaded as texture map
 * `map`: port_gx_texture_writes (GXTexture.c) gives what GXLoadTexObj writes for it (at most 8 writes). */
typedef struct PortGxTexture {
    const void *image;
    unsigned short width, height;
    unsigned int format, tlut;
    unsigned char wrap_s, wrap_t, mipmap, ci;
    unsigned char min_filter, mag_filter, bias_clamp, edge_lod;
    unsigned char max_aniso, map, unused[2];
    float min_lod, max_lod, lod_bias;
} PortGxTexture;
unsigned port_gx_texture_writes(PortGxWrite *writes, const PortGxTexture *texture);

/* gfx_fifo.c: whole register writes, framed as the typed way frames the GX library's (the framer's copy of the
 * registers updated, a write that changes nothing dropped), all in one reservation of the ring. */
typedef struct PortGxRegister {
    unsigned char unit;     /* 0x61 raster, 0x10 transform unit, 0x08 command processor (as the GX command's opcode) */
    unsigned char cp;       /* the command processor's register */
    unsigned short address; /* the transform unit's */
    unsigned int value;     /* a raster register's: its number in bits 24-31 */
} PortGxRegister;
int port_gx_registers_ready(void);
void port_gx_registers(const PortGxRegister *registers, unsigned count);
/* While a display list is being recorded (the pipe's bytes go into it): the same writes, all of them, as the pipe's
 * bytes into the list, where the GX library's setters would have put theirs. */
int port_gx_recording(void);
void port_gx_registers_list(const PortGxRegister *registers, unsigned count);

/* The check of host code's writes (nm_state.c, SOAL_NJ_STATE_CHECK): the GX library's shadow saved before the GX calls
 * the writes stand for; after them, the writes merged into that copy as port_gx_apply would (the registers that
 * makes in `out`, room for 2 * count + 40, returned their number), and the copy compared with the shadow the calls
 * left: the parts that differ in *differ. */
unsigned port_gx_shadow_bytes(void);
void port_gx_shadow_save(void *to);
unsigned port_gx_simulate(const PortGxWrite *writes, unsigned count, const void *before, PortGxRegister *out,
                          unsigned *differ);
enum {
    PORT_GX_DIFFER_TEVC = 1 << 0,
    PORT_GX_DIFFER_TEVA = 1 << 1,
    PORT_GX_DIFFER_TREF = 1 << 2,
    PORT_GX_DIFFER_TEXMAP = 1 << 3,
    PORT_GX_DIFFER_TCENAB = 1 << 4,
    PORT_GX_DIFFER_CMODE0 = 1 << 5,
    PORT_GX_DIFFER_PECTRL = 1 << 6,
    PORT_GX_DIFFER_GENMODE = 1 << 7,
    PORT_GX_DIFFER_AMB = 1 << 8,
    PORT_GX_DIFFER_MAT = 1 << 9,
    PORT_GX_DIFFER_MATIDX = 1 << 10,
    PORT_GX_DIFFER_IMAGE = 1 << 11,
    PORT_GX_DIFFER_MODE = 1 << 12,
    PORT_GX_DIFFER_REGION = 1 << 13,
};
/* gfx_fifo.c: the raster registers (256) and the transform unit's (0x1000..0x107F) as the game's thread knows them
 * now: the framer's copy with the drawing thread, else the registers themselves. 0 when the pipe does not feed them
 * (a display list is being recorded). */
int port_gx_register_file(unsigned int *bp, unsigned int *xf);

#endif
