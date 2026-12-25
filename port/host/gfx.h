/* The graphics processor, in software. Host code (docs/port.md, "Graphics").
 *
 * The SDK's own GX library runs in the big-endian world and writes the console's command stream; the
 * files gfx_*.c interpret that stream: gfx_fifo.c parses it and keeps the registers, gfx_draw.c turns
 * vertices into clip-space triangles (transform, lighting, texture coordinate generation), gfx_raster.c
 * fills them (texture environment, fog, depth, blending) into the embedded frame buffer, gfx_tex.c
 * decodes textures and encodes frame buffer copies.
 *
 * The register layouts are the hardware's; the repository's reference for each is the SDK function that
 * assembles it (extern/sdk/dolphin/gx, extern/ffcc/src/gx), named where a layout is used. */
#ifndef PORT_GFX_H
#define PORT_GFX_H

#include <math.h>
#include <stdint.h>

#include "port_host.h"

#define EFB_WIDTH 640
#define EFB_HEIGHT 528
#define GFX_TLUT_BYTES 0x80000 /* the palette area of texture memory: 10-bit offsets of 512 bytes */

/* A pixel is R, G, B, A in the low to high bytes of a uint32_t. */
#define GFX_RGBA(r, g, b, a) ((uint32_t)(r) | (uint32_t)(g) << 8 | (uint32_t)(b) << 16 | (uint32_t)(a) << 24)

typedef struct GfxVertex {
    float x, y, z, w;   /* clip space; for a vertex `untransformed`, its position as the game gave it */
    float color[2][4];  /* the two lit colour channels, 0..255; untransformed, the vertex's own colours */
    float tex[8][3];    /* generated texture coordinates s, t, q */
    /* A back end that transforms and lights on its graphics card (gfx_gl_gpu_draw) gets the vertex before
     * the transform: its normal and position matrix index as the game gave them, and x, y, z, color as
     * said above. */
    float normal[3];
    uint8_t matrix, untransformed;
} GfxVertex;

typedef struct GfxTexture {
    uint32_t address, width, height, format; /* the key */
    uint32_t tlut_offset, tlut_format;       /* for the colour-indexed formats */
    uint32_t sum;                            /* of the source bytes (and the palette) when decoded */
    uint32_t sample, checks;                 /* a few of its words' sum, the comparisons made (gfx_tex.c) */
    uint32_t *pixels;                        /* width * height */
    uint32_t used;                           /* gfx_tex.c's use clock at the last use */
    uint32_t epoch;                          /* texture epoch of the last comparison with the source */
    uint32_t drawn;                          /* gfx.copies when a triangle last used it */
    uint32_t version;                        /* counts decodings, for a copy kept elsewhere (gfx_gl.c) */
    uint32_t gl_name, gl_version;            /* that copy: the GL texture and the decoding it holds */
} GfxTexture;

typedef struct Gfx {
    /* Command processor: vertex descriptor, vertex formats, arrays, default matrix indices. */
    uint32_t vcd_lo, vcd_hi, vat_a[8], vat_b[8], vat_c[8];
    uint32_t array_base[16], array_stride[16];
    uint32_t matrix_index_a, matrix_index_b;
    /* Transform unit: its memory (matrices and lights, as raw words) and its registers 0x1000.. */
    uint32_t xf_memory[0x800];
    uint32_t xf_register[0x80];
    /* Raster and pixel units: one 24-bit register per number. */
    uint32_t bp[256], bp_mask;
    int tev_register[4][4];   /* PREV, C0, C1, C2 as r, g, b, a; signed 11 bits */
    int tev_konst[4][4];      /* K0..K3, 8 bits */
    uint8_t tlut[GFX_TLUT_BYTES];
    /* The embedded frame buffer. */
    uint32_t color[EFB_WIDTH * EFB_HEIGHT];
    uint32_t depth[EFB_WIDTH * EFB_HEIGHT];
    int state_changed;        /* a register the rasterizer's prepared state depends on was written */
    int skip_drawing;         /* this frame will not be looked at: keep the registers, draw nothing */
    int gl;                   /* triangles go to the graphics card (gfx_gl.c), not to gfx_raster.c */
    int in_list;              /* the commands being executed come from a display list the game called */
    uint32_t draws, triangles, copies; /* counters */
    /* Advances when texture memory may have changed: a frame buffer copy over a cached texture, or the
     * game invalidating the hardware's texture cache. Decoded textures are compared with their source
     * once per epoch. */
    uint32_t texture_epoch;
    /* For a back end that keeps transform unit memory on its graphics card: each row of four words of
     * xf_memory carries the clock of its last change, and the clock advances at the first change after
     * the back end looked (it clears xf_written). xf_floor is the clock below which no row's stamp is to
     * be believed (the registers of a frame drawn late went back). Not among the registers a frame keeps. */
    uint32_t xf_row_stamp[0x200], xf_clock, xf_floor;
#ifdef __3DS__
    uint32_t bp_clock;        /* prepared raster state is independent of XF writes */
    uint32_t xf_light_stamp;  /* the palette and texture matrices do not dirty the lights */
#endif
    int xf_written;
} __attribute__((aligned(32))) Gfx; /* cache lines of its own: the drawing thread's (port_host.h's counts) */

extern Gfx gfx;
/* gfx_fifo.c port_hud_anchor: where the flat draws being made go, -100 (the picture's left edge) to 100 (its right);
 * 0 where the console puts them. Only the 3DS's wider picture uses it (gfx_pica.c). */
extern int gfx_anchor;

/* Console memory by the physical address the graphics registers hold; NULL when outside RAM. */
#define gfx_ram port_ram

static inline float gfx_float(uint32_t bits)
{
    union { uint32_t u; float f; } value;
    value.u = bits;
    return value.f;
}

/* What a draw needs from the raster and pixel units' registers, worked out once per change
 * (gfx_prepare_state in gfx_raster.c) and used by both rasterizers. */
typedef struct GfxStage {
    uint8_t color_in[4], alpha_in[4]; /* a, b, c, d */
    uint8_t color_bias, color_op, color_clamp, color_scale, color_dest;
    uint8_t alpha_bias, alpha_op, alpha_clamp, alpha_scale, alpha_dest;
    uint8_t ras_swap[4], tex_swap[4];
    uint8_t tex_enable, tex_map, tex_coord, ras_channel;
    uint8_t konst_color, konst_alpha;
} GfxStage;

typedef struct GfxBinding {
    GfxTexture *texture;
    uint8_t wrap_s, wrap_t, linear;
    /* gfx_decode_lod (the PICA's mipmaps): the minifying filter linear, between levels none (0), the nearest (1) or
     * blended (2), the levels' range in sixteenths, the bias in 32nds */
    uint8_t min_linear, mip, min_lod, max_lod;
    int8_t lod_bias;
} GfxBinding;

typedef struct GfxState {
    unsigned stage_count, cull;
    GfxStage stage[16];
    GfxBinding map[8];
    float coord_scale[8][2];
    unsigned coords_used;                 /* bit per texture coordinate a stage reads */
    int left, top, right, bottom;         /* the scissor box, right and bottom exclusive */
    int offset_x, offset_y;               /* of screen coordinates in the transform unit's numbers */
    int depth_test, depth_function, depth_write, depth_early;
    int blend, subtract, color_write, alpha_write, source_factor, dest_factor;
    int logic;                            /* the logic operation that takes blending's place, or -1 */
    int dest_alpha_on, dest_alpha, frame_has_alpha;
    int compare0, compare1, reference0, reference1, compare_logic;
    int fog_type, fog_shift, fog_color[3], fog_orthographic;
    float fog_a, fog_c;
    uint32_t fog_magnitude;
    uint32_t epoch;                       /* the texture epoch the bindings were made in */
} GfxState;

extern GfxState gfx_state;
void gfx_prepare_state(void);
/* Parts of gfx_prepare_state, for state that does not come from the registers (gfx_pica.c, Ninja's NM_STATE). */
void gfx_decode_stage(GfxStage *stage, unsigned i, uint32_t color, uint32_t alpha, uint32_t order, uint32_t select);
void gfx_decode_binding(GfxBinding *binding, uint32_t mode0, uint32_t image, uint32_t address, uint32_t palette);
void gfx_decode_lod(GfxBinding *binding, uint32_t mode0, uint32_t mode1);
void gfx_decode_blend(GfxState *to, uint32_t mode);
void gfx_decode_compare(GfxState *to, uint32_t compare);

/* gfx_gl.c: the same drawing on the graphics card, when the port runs live. */
int gfx_gl_start(void);
void gfx_gl_triangle(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c);
#ifdef __3DS__
/* gfx_pica.c: pictures of the port's own for the sides of the wider picture beside a screen whose background is a sheet
 * of tiles of one texture (SIDE_SUM: the parchment of the battle results and the menus). gfx_gl_sides(sum): nonzero when
 * there is one for that texture; gfx_gl_sides_on(1) binds it for the band triangles that follow, 0 the draw's own. */
int gfx_gl_sides(uint32_t sum);
/* A copy of the frame in the texture at `address` (gfx_pica.c): the texels it wrote from the texture's first; and
 * whether the next draws' coordinates all fall outside them (they sample the game's texture then). */
int gfx_gl_copy_texels(uint32_t address, unsigned *across, unsigned *down);
void gfx_gl_copy_outside(int outside);
void gfx_gl_log_state(void); /* a measuring aid */
void gfx_gl_sides_on(int on);
#endif
void gfx_gl_line(const GfxVertex *a, const GfxVertex *b);
void gfx_gl_point(const GfxVertex *a);
void gfx_gl_flush(void);
void gfx_gl_clear(int left, int top, int width, int height);
void gfx_gl_read(int left, int top, int width, int height, int depth); /* into gfx.color (and gfx.depth) */
void gfx_gl_present(int left, int top, int width, int height);
uint32_t gfx_fifo_mark(void);     /* gfx_fifo.c: how far the ring is written, and the wait until it is read so far */
void gfx_fifo_wait(uint32_t mark);
uint32_t gfx_frame_made_at(void); /* gfx_fifo.c: the retrace the frame being drawn was made at */
void gfx_gl_stencil(int mode); /* ninja_native.h, NM_STENCIL: only the 3DS's draws with the stencil */
#ifdef __3DS__
/* gfx_pica.c: a copy of the frame into the game's texture at address, made by the GPU; 1 when made */
int gfx_gl_copy(uint32_t address, int left, int top, int width, int height, unsigned format, int intensity, int halved,
                int from_depth);
#endif
/* Asked by gfx_draw before a draw's vertices: 0 when the CPU is to transform and light them; otherwise
 * 0x10000 and a bit per texture coordinate the back end reads, which the CPU still generates, and the
 * vertices come untransformed (GfxVertex). */
unsigned gfx_gl_gpu_draw(unsigned primitive);
/* Set by such a back end to check its own transform: called with each vertex it gets untransformed and
 * the same vertex as the CPU transforms and lights it. NULL: not called. */
extern void (*gfx_check_vertex)(const GfxVertex *untransformed, const GfxVertex *transformed);

/* gfx_draw.c */
enum { GFX_VTX_ABSENT, GFX_VTX_DIRECT, GFX_VTX_INDEX8, GFX_VTX_INDEX16 };

typedef struct GfxLayout {
    uint8_t matrix[9];            /* position matrix index, then one per texture coordinate */
    uint8_t pos, nrm, col[2], tex[8];
    uint8_t pos_count, pos_type, pos_shift;
    uint8_t nrm_count, nrm_type, nrm_index3;
    uint8_t col_type[2];
    uint8_t tex_count[8], tex_type[8], tex_shift[8];
    unsigned size;
    float pos_scale, nrm_scale, tex_scale[8]; /* 1 / 2^shift, for number() */
} GfxLayout;

/* A flat draw across the console's width (gfx_draw.c spans_width; gfx_gl_span on the 3DS). */
typedef struct GfxSpan {
    int kind;          /* 0 not such a draw; 1 the console's width; 2 the wider picture's too */
    unsigned square;   /* bit per texture coordinate: s goes with the column alone, t with the row alone, q is 1 */
    float s_middle[8]; /* each such coordinate's s at the console's middle column (320) */
    /* The draw is one rectangle square to the screen, its corners its four vertices (a quad, or a strip or fan of
     * them), rows y_top to y_bottom; each square coordinate's s at the middle of the console's first and last
     * columns, and its t at the middle of the first and last rows of the console's picture the draw covers. */
    int rect;
    float x_low, x_high; /* its own first and last columns, wherever they are */
    float y_top, y_bottom;
    float s_left[8], s_right[8], t_top[8], t_bottom[8];
    float row_first, row_last; /* the rows t_top and t_bottom are at */
    /* The rectangle goes on past the console's width on a side, but not past the wider picture's edges (the spyglass's
     * mask, from -32 to 672): s_left and s_right are then at its own first and last columns on that side, where
     * edge_draw's bands start, and its pictures are tested for plain edges there. x_left and x_right: the columns s_left
     * and s_right are at, in the console's pixels (0.5 and 639.5 but for that). */
    int beyond;
    float x_left, x_right;
    /* A mesh: more than 8 vertices (a layer of haze made of a grid of triangles); only kind is known of it, not square
     * or rect. */
    int mesh;
    /* Not across the console's width (kind 0), but over one of its edges, and it only adds light to what is there: a flash,
     * whose light goes on in the wider picture. What the menus park at the edges is not such. Nor across, but from the
     * console's picture out to the wider one's edge (the effects' screen sprites: eff_screen_edges.h). Drawn whole. */
    int glow;
    /* gfx_span_rule, GFX_SPAN_FILL: the draw goes to 320 + fill_scale * (x - 320) + fill_move across (the console's
     * pixels), and to 240 + fill_rows * (y - 240) down. */
    float fill_scale, fill_move, fill_rows;
} GfxSpan;

/* gfx_span.c: what a draw of kind 1 with a picture on it becomes in the wider picture. */
enum {
    GFX_SPAN_AS_IT_IS, /* the console's 4:3, or what the caller does with copies of the frame and patterns */
    GFX_SPAN_BANDS,    /* as it is, with bands of its edge columns beyond it */
    GFX_SPAN_FILL,     /* wider: out to the picture's edges */
    GFX_SPAN_WHOLE     /* as it is, past the console's width too */
};
#define GFX_SPAN_FLAT 16 /* a texture of at most so many texels a side is a colour or a gradient, not a picture */
int gfx_span_rule(GfxSpan *span);
int gfx_span_copy_at(uint32_t address); /* a copy of the frame may be there (gfx_pica.c; gfx_draw.c on the PC) */
/* The console's pixels from the middle column to the picture's edge (320: no wider than the console's). */
extern float gfx_pica_span_reach;
/* SOAL_SPAN_MORE (default 1; 0 for comparisons): patterns shown whole across the console's width stretched at their
 * scale, and draws a little wider than the console's drawn whole (GfxSpan.beyond). */
int gfx_pica_span_more(void);
#ifndef __3DS__
extern int gfx_wide_clip; /* SOAL_WIDE_VIEW (gfx_draw.c): this draw keeps the console's 4:3, columns 64 to 576 there */
#endif

#ifdef __3DS__
/* A triangle strip already transformed and lit on the CPU, in original vertex order. */
int gfx_pica_lit_strip(const GfxVertex *vertices, unsigned count);
/* Nonzero when the draw was consumed. Indexed data, if given, is in attribute order for each vertex. */
extern int (*gfx_pica_draw)(unsigned primitive, unsigned count, const GfxLayout *layout, const uint8_t *data,
                            const uint8_t *indexed);
/* gfx_pica.c: while the picture is wider than the console's (gfx_pica_spans), gfx_draw.c says before each draw whether it
 * is a flat one that spans the console's whole width (gfx_gl_span: 1), which the picture then stretches across, or
 * the wider picture's too (2: the console's pixels from the middle column to the picture's edge are
 * gfx_pica_span_reach). gfx_gl_span returns 1 when the draw's pictures are plain at the console's edges: gfx_draw.c
 * then draws the draw itself, within the console's columns (gfx_gl_span_edges(0)), and after it bands of its edge
 * columns beyond them, out to the picture's edges (gfx_gl_span_edges(1), then 0 again). */
extern int gfx_pica_spans;
int gfx_gl_span(const GfxSpan *span);
void gfx_gl_span_edges(int on);
#endif

/* 2D in a frame whose depth is reversed (gfx_pica.c reverse_z), which keeps the console's precision far away and loses it
 * near the near plane, where a step is 128 of the console's units and the layers of a HUD lie 17 apart. No model comes
 * within the nearest sixteenth of the depths (it would be a fifteenth part of the near plane's distance behind it), so
 * the layers there are spread over it: in the same order, some 370 times as far apart at the near plane. The clip z for
 * the console's `z` (w is 1); `scale` and `offset` are the viewport's. */
static inline float gfx_layer_z(float z, float scale, float offset)
{
    const float most = 1048576.0f, closest = 256.0f;
    float depth = offset + scale * z;
    if (!(depth > 0.0f && depth < most) || scale == 0.0f) return z;
    return (most * log2f(1.0f + depth / closest) / log2f(1.0f + most / closest) - offset) / scale;
}

#ifndef __3DS__
/* SOAL_PICA_DEPTH, a testing aid of the PC's: the 3DS's precision in models' places and depths. The PICA works in floats
 * of 24 bits (17 of them the fraction, with the leading one): 1 takes the depth as the port did before the sky map's
 * was reversed (gfx_pica.c reverse_z), near 1 far away, where a step is 128 of the console's units; 2 reversed, near 0
 * far away. 0 (default): the console's. */
extern int gfx_pica_depth;
static inline float gfx_float24(float value)
{
    union { float f; uint32_t u; } n = {value};
    n.u = (n.u + 0x40) & ~0x7Fu;
    return n.f;
}
#endif

unsigned gfx_vertex_size(unsigned format);
void gfx_draw(unsigned primitive, unsigned format, unsigned count, const uint8_t *data);
const uint8_t *gfx_draw_references(unsigned format, unsigned count, const uint8_t *data, uint32_t *size);
void gfx_draw_with(const uint8_t *data);
/* For a thread that frames the stream ahead of the one that draws it (gfx_fifo.c, SOAL_GX_THREAD): the
 * command processor's registers as that thread knows them, and what the two functions above give, from
 * those. They touch nothing the drawing thread uses. */
typedef struct GfxCp {
    uint32_t vcd_lo, vcd_hi, vat_a[8], vat_b[8], vat_c[8];
    uint32_t array_base[16], array_stride[16];
} GfxCp;
unsigned gfx_frame_vertex_size(const GfxCp *cp, unsigned format);
const uint8_t *gfx_frame_references(const GfxCp *cp, unsigned format, unsigned count, const uint8_t *data,
                                    uint32_t *size);
/* The bytes one vertex reads by index (0: none), and what gfx_frame_references gives, into `out`. */
unsigned gfx_frame_reference_size(const GfxCp *cp, unsigned format);
void gfx_frame_collect(const GfxCp *cp, unsigned format, unsigned count, const uint8_t *data, uint8_t *out);
/* Whether a vertex of `format` reads one attribute by index, through a 16-bit index `at` bytes into the
 * vertex, `bytes` from array `array`. */
int gfx_frame_one_reference(const GfxCp *cp, unsigned format, unsigned at, unsigned array, unsigned bytes);
void gfx_fifo_stop(void); /* the drawing thread finishes what it was given and ends (gfx_fifo.c) */

/* gfx_raster.c */
void gfx_triangle(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c);
void gfx_line(const GfxVertex *a, const GfxVertex *b);
void gfx_point(const GfxVertex *a);
void gfx_trace_state(void);
void gfx_trace_pixels(void);
extern int gfx_raster_tag; /* SOAL_PIXEL_CENSUS: the current draw counted apart */
void gfx_raster_census(void);

/* gfx_tex.c */
extern int gfx_texture_transient;
/* The texture cache's events, for a back end's log (gfx_pica.c): entries made, entries made in the place of
 * another (evicted; hot when that one was compared with its source in the last two texture epochs), and
 * entries whose source changed (decoded again; indexed: of a colour-indexed texture). */
typedef struct GfxTextureCounts {
    uint32_t created, evicted, evicted_hot, changed, changed_indexed;
} GfxTextureCounts;
extern GfxTextureCounts gfx_texture_counts;
const uint32_t *gfx_texture_pixels(GfxTexture *t);
/* A picture of the port's own written again over a texture the game may have loaded again (gfx_tex.c). */
void gfx_texture_replace_again(const GfxTexture *t);
uint32_t gfx_texture_alias(uint32_t sum); /* a language's texture taken for the American one's (lang.c) */
/* A format's tile (texels across and down, and its bytes), and a texture's bytes in the game's memory. */
void gfx_texture_tile(unsigned format, unsigned *tw, unsigned *th, unsigned *bytes);
uint32_t gfx_texture_bytes(unsigned width, unsigned height, unsigned format);
void gfx_texture_done(GfxTexture *t);
/* Decode into t->pixels. Direct formats need no GX state. */
void gfx_decode_texture(GfxTexture *t, const uint8_t *source);
int gfx_texture_region(const GfxTexture *t, unsigned left, unsigned top, unsigned width, unsigned height, uint32_t *out);
int gfx_texture_overlaps(uint32_t address, uint32_t bytes);
GfxTexture *gfx_texture(uint32_t address, unsigned width, unsigned height, unsigned format,
                        unsigned tlut_offset, unsigned tlut_format);
void gfx_dump_textures(const char *directory);
void gfx_copy_to_texture(uint32_t address, int left, int top, int width, int height, unsigned format,
                         int intensity, int half, int from_depth, unsigned row_bytes);

/* png.c */
int port_write_png(const char *path, const uint8_t *rgb, int width, int height);

#endif
