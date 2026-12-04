/* The port's triangles on a New 3DS's GPU (the PICA200), with citro3d. Built by build_arm.py --3ds in
 * place of port/host/gfx_gl.c, whose functions (gfx.h) it implements; live_3ds.c makes gfx.gl true when the
 * program runs live. The stream and the registers stay the CPU's (gfx_fifo.c), and so does the decoding of
 * vertices (gfx_draw.c). Most draws' vertices come untransformed: the vertex shader (pica.v.pica) does the
 * position matrix, the projection and the lighting, with the matrices in a palette of uniforms ("the
 * transform on the PICA" below). The others, and lines and points, come transformed and lit by the CPU,
 * in the console's clip space; SOAL_PICA_TRANSFORM=0 sends all of them so.
 *
 * A first form, to see the game on the console:
 *   - the texture environment on the PICA's combiner stages, with up to three textures (see "the texture
 *     environment" below for what is approximated);
 *   - depth, blending, logic operations, the alpha compare when one of its two tests decides, culling;
 *   - clears as rectangles drawn with the clear colour and depth, under the write controls;
 *   - not done: fog, the scissor box, projected texture coordinates (divided per vertex), reading the
 *     frame buffer back, so copies to textures hold what the software frame buffer held.
 *
 * The picture: the console's 640x480 at the centre of an 800x480 target, the top screen's 400x240 twice
 * over; the display transfer halves it onto the top screen. Like the screen's own buffer the target is
 * turned a quarter, which citro3d's Mtx_OrthoTilt accounts for: the matrix the shader gets is that one,
 * composed with the console's viewport. Depth is the console's, 0 to 1 from 0 to 2^24, nearer smaller.
 *
 * Settings: SOAL_PICA_TEX=0 draws without textures; SOAL_PICA_CULL=0 culls nothing, -1 culls the other
 * side (in case the winding is read the wrong way round); SOAL_PICA_FLIP=1 turns the picture upside down,
 * 2 mirrors it, 3 both. */
#include <3ds.h>
#include <citro3d.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../host/gfx.h"

extern const uint8_t port_pica_shader[]; /* pica.v.pica, assembled by the build */
extern const uint32_t port_pica_shader_size;

#define TARGET_WIDTH 800 /* the top screen's 400x240, twice over, in the screen's own orientation */
#define TARGET_HEIGHT 480
#define FRAME_LEFT 80    /* the console's 640 columns in the middle of the 800 */
#define VERTEX_BYTES (4u << 20)
#define COMMAND_BYTES (1u << 20)
#define COMMAND_WORDS (COMMAND_BYTES / 4)
#define COMMAND_LIMIT (COMMAND_WORDS * 9 / 10)
#define MAX_FRAME_SPLITS (32 - 8) /* clear, final list and display transfer also take queue entries */
#define TEXTURE_LIMIT 768
#define DEPTH_UNITS 16777216.0f
#define TRANSFER_FLAGS                                                                                       \
    (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |                         \
     GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) |           \
     GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_XY))

#define UNITS 3        /* the PICA's texture units that take coordinates of their own */
#define PICA_STAGES 6  /* its combiner stages */

typedef struct PicaVertex {
    float x, y, z, w;          /* the console's clip space; untransformed, the position and its palette slot */
    float r, g, b, a;          /* 0..255 */
    float st[UNITS][2];        /* 0..1 over each unit's PICA texture */
    float nx, ny, nz, nw;      /* untransformed: the normal, and w 1; otherwise w 0 */
} PicaVertex;

typedef struct PicaTexture {
    const GfxTexture *owner; /* the decoded texture it copies (gfx_tex.c's cache entry) */
    uint32_t version;        /* the owner's decoding it holds */
    uint32_t frame;          /* the last frame that drew with it */
    uint16_t width, height;  /* powers of two, 8 or more */
    int ready;
    C3D_Tex tex;
} PicaTexture;

typedef struct RetiredTexture {
    C3D_Tex tex;
    struct RetiredTexture *next;
} RetiredTexture;

/* citro3d has no queue getter. Its installed library passes the context itself to libctru. */
extern char __C3D_Context[];
static gxCmdQueue_s *const c3d_queue = (gxCmdQueue_s *)__C3D_Context;
static void (*c3d_queue_finish)(gxCmdQueue_s *);
static LightLock queue_finish_lock;
static LightEvent frame_done;
static int frame_pending;

static C3D_RenderTarget *target;
static DVLB_s *shader;
static shaderProgram_s program;
static int projection_at;
static C3D_Mtx projection; /* the last set_projection */
static C3D_Mtx tilt; /* pixels of the 800x480 picture, top row first, to the target's clip space */
static PicaVertex *vertices;
static uint32_t vertex_limit, vertex_used, batch_start;
static uint32_t split_bytes, split_at, splits, flushed_vertex;
static int heap_flush;
static int started, in_frame, cull_all, with_textures = 1, cull_setting = 1;
static int mirrored;     /* the picture is shown mirrored once (SOAL_PICA_FLIP, the touch screen) */
static int picture_flip; /* SOAL_PICA_FLIP: 1 upside down, 2 mirrored */
static uint32_t frames, dropped, too_big, no_memory;
uint32_t gfx_pica_frames_shown; /* read by the counter on the bottom screen (sys_3ds.c), from another thread */
static PicaTexture textures[TEXTURE_LIMIT];
static int texture_count;
static RetiredTexture *retired_textures;
/* The textures of the batch being made: unit u reads the console's map units[u].map with coordinate
 * units[u].coord, scaled to 0..1 over the PICA texture. */
typedef struct Unit {
    int map, coord;
    float scale[2];
} Unit;
static Unit units[UNITS];
static int unit_count;
static int ras_channel;             /* the lit channel the vertices carry as their colour */
static uint32_t too_many_stages, constant_clashes; /* approximations, counted */
static uint8_t morton[64];

/* -- frames ------------------------------------------------------------------------------------------ */

static void set_transform(void); /* the transform on the PICA, below */

static void free_retired_textures(void)
{
    while (retired_textures) {
        RetiredTexture *old = retired_textures;
        retired_textures = old->next;
        C3D_TexDelete(&old->tex);
        free(old);
    }
}

static inline uint32_t command_words(void)
{
    return COMMAND_WORDS - gpuCmdBufSize + gpuCmdBufOffset;
}

static void flush_vertices(void)
{
    if (flushed_vertex == batch_start) return;
    GSPGPU_FlushDataCache(vertices + flushed_vertex, (batch_start - flushed_vertex) * sizeof *vertices);
    flushed_vertex = batch_start;
}

/* A drain can arrive before FrameEnd has armed the swap, or after another list was added. */
static void queue_finished(gxCmdQueue_s *queue)
{
    LightLock_Lock(&queue_finish_lock);
    if (queue->lastEntry == queue->numEntries) {
        c3d_queue_finish(queue);
        if (frame_pending) {
            frame_pending = 0;
            LightEvent_Signal(&frame_done);
        }
    }
    LightLock_Unlock(&queue_finish_lock);
}

static void begin_frame(void)
{
    if (in_frame) return;
    /* Waits until the GPU has drawn the last frame, whose vertices are then written over; not for the
     * screen's next refresh (C3D_FRAME_SYNCDRAW): the retraces keep the time (live_3ds.c). */
    port_time_push(PORT_TIME_GPU_WAIT);
    if (split_bytes && frames) LightEvent_Wait(&frame_done);
    C3D_FrameBegin(0);
    port_time_pop();
    if (frames) port_count(PORT_COUNT_GPU_US, C3D_GetDrawingTime() * 1000.0f); /* the last frame's, now done */
    free_retired_textures();
    C3D_RenderTargetClear(target, C3D_CLEAR_ALL, 0x000000FF, 0x00FFFFFF);
    C3D_FrameDrawOn(target);
    /* Only the frame's 640 columns of the 800 (in the target's own orientation, rows 80 to 720); after
     * C3D_FrameDrawOn, whose viewport turns the scissor off. */
    C3D_SetScissor(GPU_SCISSOR_NORMAL, 0, FRAME_LEFT, TARGET_HEIGHT, TARGET_WIDTH - FRAME_LEFT);
    in_frame = 1;
    vertex_used = batch_start = flushed_vertex = splits = 0;
    split_at = split_bytes ? (split_bytes - 1) / 4 + 1 : UINT32_MAX;
    if (split_bytes) gxCmdQueueRun(c3d_queue);
    frames++;
    gfx.state_changed = 1;
}

static float end_frame(void)
{
    float usage;
    int final_list;

    flush_vertices();
    /* FrameEnd flushes the heap after queuing its final list, which may already be running. */
    if (split_bytes && heap_flush) C3D_FrameSplit(GX_CMDLIST_FLUSH);
    /* An empty final list leaves citro3d's usage at the last split's value. */
    final_list = gpuCmdBufOffset != 0;
    usage = (float)command_words() / COMMAND_WORDS;
    if (split_bytes) {
        LightLock_Lock(&queue_finish_lock);
        LightEvent_Clear(&frame_done);
        frame_pending = 1;
    }
    C3D_FrameEnd(heap_flush ? 0 : GX_CMDLIST_FLUSH);
    if (split_bytes) LightLock_Unlock(&queue_finish_lock);
    in_frame = 0;
    return final_list ? C3D_GetCmdBufUsage() : usage;
}

/* The console's clip space to the target's: the viewport (pixels = scale * clip + offset * w, depth in
 * 2^24ths), then the tilted orthographic projection over the 800x480 picture. */
static void set_projection(float sx, float sy, float ox, float oy, float sz, float oz)
{
    C3D_Mtx m;
    int i;

    Mtx_Zeros(&m);
    for (i = 0; i < 2; i++) {
        const C3D_FVec *row = &tilt.r[i];
        m.r[i].x = row->x * sx;
        m.r[i].y = row->y * sy;
        m.r[i].w = row->x * (ox + FRAME_LEFT) + row->y * oy + row->w;
    }
    /* The PICA keeps 0 >= z >= -w and takes depth = -z / w (C3D_DepthMap below). */
    m.r[2].z = -sz / DEPTH_UNITS;
    m.r[2].w = -oz / DEPTH_UNITS;
    m.r[3].w = 1.0f;
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, projection_at, &m);
    projection = m;
}

/* -- textures ---------------------------------------------------------------------------------------- */

static unsigned power_of_two(unsigned size)
{
    unsigned p = 8;
    while (p < size) p <<= 1;
    return p;
}

/* Frees the textures no draw of the frame being made uses: the GPU is done with the earlier frames. */
static int free_unused_textures(void)
{
    int i, freed = 0;

    for (i = 0; i < texture_count; i++) {
        PicaTexture *p = &textures[i];
        if (p->ready && p->frame != frames) {
            C3D_TexDelete(&p->tex);
            p->ready = 0;
            freed++;
        }
    }
    return freed;
}

/* The decoded texture into the PICA's layout: 8x8 tiles in Z order, each texel R, G, B, A from the high
 * byte down, its rows from the top down (texture_flip 1) or from the bottom up (0, as citro2d is read);
 * the coordinates count rows from the bottom (put()). Padding to a power of two stays transparent black.
 * Which is right is not settled: on the user's New 3DS (2026-12-03) the opening's lines of text appeared
 * from the bottom up and the 3D scenes upside down with the picture turned and these rows bottom up, so
 * the first guess is the picture as citro3d's examples make it and these rows top down.
 * SOAL_PICA_TEXFLIP turns the rows (1) or the columns (2) round from that. */
static int texture_flip;

/* 0 when there is no memory to decode the texture into (gfx_texture_pixels). */
static int upload(GfxTexture *t, PicaTexture *p)
{
    uint32_t *out = p->tex.data;
    unsigned x, y, tiles_across = p->width >> 3;
    const uint32_t *pixels = gfx_texture_pixels(t);

    if (!pixels) return 0;
    if (t->width != p->width || t->height != p->height) memset(out, 0, (size_t)p->width * p->height * 4);
    for (y = 0; y < t->height; y++) {
        unsigned row = texture_flip & 1 ? y : p->height - 1 - y;
        const uint32_t *in = pixels + (size_t)y * t->width;
        uint32_t *tile_row = out + (size_t)(row >> 3) * tiles_across * 64;
        const uint8_t *order = &morton[(row & 7) * 8];
        for (x = 0; x < t->width; x++) {
            unsigned column = texture_flip & 2 ? p->width - 1 - x : x;
            tile_row[(column >> 3) * 64 + order[column & 7]] = __builtin_bswap32(in[x]);
        }
    }
    GSPGPU_FlushDataCache(out, (u32)p->width * p->height * 4);
    gfx_texture_done(t); /* the decoded copy goes: this one is kept */
    return 1;
}

static PicaTexture *texture_for(const GfxBinding *binding)
{
    static const GPU_TEXTURE_WRAP_PARAM wrap[4] = {GPU_CLAMP_TO_EDGE, GPU_REPEAT, GPU_MIRRORED_REPEAT, GPU_REPEAT};
    GfxTexture *t = binding->texture;
    PicaTexture *p = NULL;
    unsigned width, height;
    int i;

    if (t->gl_name && t->gl_name <= (uint32_t)texture_count && textures[t->gl_name - 1].owner == t) {
        p = &textures[t->gl_name - 1];
    } else {
        /* gfx_tex.c cleared its entry for another texture, or this one is new */
        for (i = 0; i < texture_count; i++) {
            if (textures[i].owner == t) break;
        }
        if (i == texture_count) {
            if (texture_count == TEXTURE_LIMIT) return NULL;
            texture_count++;
        }
        p = &textures[i];
        p->owner = t; /* the slot may be gfx_tex.c's old one, refilled with another texture: upload again */
        p->version = ~t->version;
        t->gl_name = (uint32_t)i + 1;
    }
    width = power_of_two(t->width), height = power_of_two(t->height);
    if (width > 1024 || height > 1024) {
        too_big++;
        return NULL;
    }
    if (p->ready && p->frame == frames && (p->width != width || p->height != height || p->version != t->version)) {
        RetiredTexture *old = malloc(sizeof *old);
        if (!old) {
            no_memory++;
            return NULL;
        }
        /* Earlier draws still hold this address, even when the new decoding fits in the old storage. */
        old->tex = p->tex;
        old->next = retired_textures;
        retired_textures = old;
        p->ready = 0;
        p->frame = frames - 1;
    }
    if (!p->ready || p->width != width || p->height != height) {
        if (p->ready) C3D_TexDelete(&p->tex);
        p->ready = C3D_TexInit(&p->tex, (u16)width, (u16)height, GPU_RGBA8);
        if (!p->ready && free_unused_textures()) p->ready = C3D_TexInit(&p->tex, (u16)width, (u16)height, GPU_RGBA8);
        if (!p->ready) return NULL;
        p->width = (uint16_t)width, p->height = (uint16_t)height;
        p->version = ~t->version;
    }
    if (p->version != t->version) {
        int done;
        port_time_push(PORT_TIME_TEXTURE);
        done = upload(t, p);
        port_time_pop();
        if (!done) {
            no_memory++;
            return NULL;
        }
        p->version = t->version;
    }
    C3D_TexSetWrap(&p->tex, wrap[binding->wrap_s & 3], wrap[binding->wrap_t & 3]);
    C3D_TexSetFilter(&p->tex, binding->linear ? GPU_LINEAR : GPU_NEAREST, binding->linear ? GPU_LINEAR : GPU_NEAREST);
    p->frame = frames;
    return p;
}

/* -- state ------------------------------------------------------------------------------------------- */

static const GPU_TESTFUNC compare[8] = {GPU_NEVER, GPU_LESS, GPU_EQUAL, GPU_LEQUAL,
                                        GPU_GREATER, GPU_NOTEQUAL, GPU_GEQUAL, GPU_ALWAYS};

static GPU_BLENDFACTOR blend_factor(int which, int source_side)
{
    switch (which) {
    case 0: return GPU_ZERO;
    case 1: return GPU_ONE;
    case 2: return source_side ? GPU_DST_COLOR : GPU_SRC_COLOR;
    case 3: return source_side ? GPU_ONE_MINUS_DST_COLOR : GPU_ONE_MINUS_SRC_COLOR;
    case 4: return GPU_SRC_ALPHA;
    case 5: return GPU_ONE_MINUS_SRC_ALPHA;
    case 6: return GPU_DST_ALPHA;
    default: return GPU_ONE_MINUS_DST_ALPHA;
    }
}

/* The alpha compare is two tests and a logic operation; the PICA has one test. When the operation
 * leaves the result to one of them, or both are the same, that one; otherwise the first that is not
 * ALWAYS (AND) or NEVER (OR), which is near: what it lets through is a superset (AND) or a subset (OR)
 * of the console's. */
static void alpha_compare(const GfxState *state)
{
    int first = state->compare0 & 7, second = state->compare1 & 7;
    int test = 7, reference = 0;

    if (first == second && state->reference0 == state->reference1 && state->compare_logic != 2) {
        test = first, reference = state->reference0; /* AND, OR: the same test twice */
    } else if (state->compare_logic == 0) { /* AND */
        if (first != 7) test = first, reference = state->reference0;
        else test = second, reference = state->reference1;
        if (first == 0 || second == 0) test = 0;
    } else if (state->compare_logic == 1) { /* OR */
        if (first != 0) test = first, reference = state->reference0;
        else test = second, reference = state->reference1;
        if (first == 7 || second == 7) test = 7;
    }
    if (test == 7) C3D_AlphaTest(false, GPU_ALWAYS, 0);
    else C3D_AlphaTest(true, compare[test], reference);
}

/* -- the texture environment ------------------------------------------------------------------------- */

/* The console's stages (gfx_raster.c's environment(); gfx_gl.c writes them as a shader) on the PICA's six
 * combiner stages. A console stage gives d + ((1 - c) a + c b), or d minus that, times a scale; a PICA
 * stage one function of three sources: replace, modulate, add, subtract, interpolate (a c + b (1 - c)),
 * multiply-add (a b + c). Most stages take one PICA stage: c zero or one, a or b zero, d zero; the rest
 * two, an interpolation and then d added or taken away, d read from the PICA's buffer, which holds what
 * the stage before left. Each side (colour, alpha) is planned apart, and the shorter is done in the last
 * of the two. The inputs:
 *   - the previous result: the PICA's previous stage, or its buffer (the console's starting PREV value
 *     before the first stage);
 *   - C0, C1, C2 and the konstants: a PICA stage's constant (one colour per stage: a clash takes the first
 *     and is counted); a register a stage before wrote is read as the previous result when it was the
 *     stage just before, otherwise as its starting value (an approximation);
 *   - the texture of the stage: one of three units (more are read as white, as an absent texture is);
 *   - the rasterized colour: the vertices' colour, of the channel the first stage that reads one names.
 * Not done: the bias of +1/2 (and of -1/2 but where an addition takes it), a scale of 1/2, the clamps
 * (the PICA clamps every stage to 0..1), the compare modes (they give d), the swap tables, more than six
 * PICA stages (the rest are left out, counted). */

enum { K_PREV, K_C0, K_C1, K_C2, K_TEX, K_RAS, K_KONST, K_ONE, K_HALF, K_ZERO, K_STEP };
#define CODE(kind, alpha) ((kind) * 2 + (alpha)) /* an input: what, and whether its alpha (colour side) */

static const uint8_t color_code[16] = {
    CODE(K_PREV, 0), CODE(K_PREV, 1), CODE(K_C0, 0), CODE(K_C0, 1), CODE(K_C1, 0), CODE(K_C1, 1),
    CODE(K_C2, 0), CODE(K_C2, 1), CODE(K_TEX, 0), CODE(K_TEX, 1), CODE(K_RAS, 0), CODE(K_RAS, 1),
    CODE(K_ONE, 0), CODE(K_HALF, 0), CODE(K_KONST, 0), CODE(K_ZERO, 0)};
static const uint8_t alpha_code[8] = {CODE(K_PREV, 1), CODE(K_C0, 1), CODE(K_C1, 1), CODE(K_C2, 1),
                                      CODE(K_TEX, 1), CODE(K_RAS, 1), CODE(K_KONST, 1), CODE(K_ZERO, 1)};

typedef struct Step {
    GPU_COMBINEFUNC func;
    uint8_t code[3], invert[3];
} Step;

typedef struct Plan {
    int steps, scale;
    Step step[2];
} Plan;

typedef struct Combiner {
    GPU_TEVSRC source[2][3];
    int operand[2][3];
    GPU_COMBINEFUNC func[2];
    GPU_TEVSCALE scale[2];
    uint8_t constant[4], has_constant[2];
} Combiner;

typedef struct Environment {
    const GfxState *state;
    const GfxStage *stage;
    int index;              /* of the console's stage */
    int unit;               /* the stage's texture unit, or -1 */
    int written_by[4];      /* the console's stage that last wrote each register, or -1 */
    Combiner combiner[PICA_STAGES];
    int count, buffer_mask;
} Environment;

static int clamp_byte(int value)
{
    return value < 0 ? 0 : value > 255 ? 255 : value;
}

/* A constant input's value on a side (0 colour, 1 alpha), as r, g, b or a; 0 when it is not one. */
static int constant_value(const Environment *e, int side, int code, uint8_t out[3])
{
    static const int fraction[8] = {255, 223, 191, 159, 128, 96, 64, 32};
    int kind = code >> 1, alpha = code & 1, k, sel;

    switch (kind) {
    case K_ONE: out[0] = out[1] = out[2] = 255; return 1;
    case K_HALF: out[0] = out[1] = out[2] = 128; return 1;
    case K_ZERO: out[0] = out[1] = out[2] = 0; return 1;
    case K_C0: case K_C1: case K_C2:
        if (e->written_by[kind - K_C0 + 1] >= 0) return 0;
        for (k = 0; k < 3; k++) out[k] = (uint8_t)clamp_byte(gfx.tev_register[kind - K_C0 + 1][alpha ? 3 : k]);
        return 1;
    case K_KONST:
        sel = side ? e->stage->konst_alpha : e->stage->konst_color;
        if (sel < 8) {
            out[0] = out[1] = out[2] = (uint8_t)fraction[sel];
        } else if (sel < 12 || (side && sel < 16)) {
            out[0] = out[1] = out[2] = 0;
        } else if (sel < 16) {
            for (k = 0; k < 3; k++) out[k] = (uint8_t)clamp_byte(gfx.tev_konst[sel - 12][k]);
        } else {
            out[0] = out[1] = out[2] = (uint8_t)clamp_byte(gfx.tev_konst[sel & 3][(sel - 16) >> 2]);
        }
        return 1;
    case K_TEX:
        if (e->unit >= 0) return 0;
        out[0] = out[1] = out[2] = 255; /* no texture: white, as on the console */
        return 1;
    case K_RAS:
        if (e->stage->ras_channel < 2) return 0;
        out[0] = out[1] = out[2] = 0;
        return 1;
    default: return 0;
    }
}

static int known(const Environment *e, int side, int code, int value)
{
    uint8_t v[3];
    return constant_value(e, side, code, v) && v[0] == value && v[1] == value && v[2] == value;
}

static void step(Plan *plan, GPU_COMBINEFUNC func, int a, int ia, int b, int ib, int c, int ic)
{
    Step *s = &plan->step[plan->steps++];
    s->func = func;
    s->code[0] = (uint8_t)a, s->code[1] = (uint8_t)b, s->code[2] = (uint8_t)c;
    s->invert[0] = (uint8_t)ia, s->invert[1] = (uint8_t)ib, s->invert[2] = (uint8_t)ic;
}

/* One side of a console stage as one or two PICA steps; a step's K_STEP input is the step before. */
static void plan_side(const Environment *e, int side, Plan *plan)
{
    const GfxStage *st = e->stage;
    const uint8_t *in = side ? st->alpha_in : st->color_in;
    const uint8_t *code = side ? alpha_code : color_code;
    int a = code[in[0] & (side ? 7 : 15)], b = code[in[1] & (side ? 7 : 15)];
    int c = code[in[2] & (side ? 7 : 15)], d = code[in[3] & (side ? 7 : 15)];
    int bias = side ? st->alpha_bias : st->color_bias, subtract = side ? st->alpha_op : st->color_op;
    int scale = side ? st->alpha_scale : st->color_scale, zero = CODE(K_ZERO, 0), step_code = CODE(K_STEP, 0);
    int filler = CODE(K_STEP, 0); /* a source the function does not read */
    enum { ONE_INPUT, PRODUCT, MIX, NOTHING } kind;
    int x = a, p = 0, q = 0, invert_q = 0, d_zero;

    plan->steps = 0;
    plan->scale = scale == 1 ? GPU_TEVSCALE_2 : scale == 2 ? GPU_TEVSCALE_4 : GPU_TEVSCALE_1;
    if (bias == 3) { /* a compare mode: d (approximation) */
        step(plan, GPU_REPLACE, d, 0, filler, 0, filler, 0);
        plan->scale = GPU_TEVSCALE_1;
        return;
    }
    if (known(e, side, c, 0) || a == b) kind = ONE_INPUT, x = a;
    else if (known(e, side, c, 255)) kind = ONE_INPUT, x = b;
    else if (known(e, side, a, 0)) kind = PRODUCT, p = b, q = c;
    else if (known(e, side, b, 0)) kind = PRODUCT, p = a, q = c, invert_q = 1;
    else kind = MIX;
    if (kind == ONE_INPUT && known(e, side, x, 0)) kind = NOTHING;
    d_zero = known(e, side, d, 0);
    if (kind == NOTHING) {
        step(plan, GPU_REPLACE, subtract ? zero : d, 0, filler, 0, filler, 0);
    } else if (d_zero && subtract) {
        step(plan, GPU_REPLACE, zero, 0, filler, 0, filler, 0); /* 0 minus something, clamped */
    } else if (d_zero) {
        if (kind == ONE_INPUT) step(plan, GPU_REPLACE, x, 0, filler, 0, filler, 0);
        else if (kind == PRODUCT) step(plan, GPU_MODULATE, p, 0, q, invert_q, filler, 0);
        else step(plan, GPU_INTERPOLATE, b, 0, a, 0, c, 0);
    } else if (!subtract) {
        if (kind == ONE_INPUT) step(plan, bias == 2 ? GPU_ADD_SIGNED : GPU_ADD, x, 0, d, 0, filler, 0);
        else if (kind == PRODUCT) step(plan, GPU_MULTIPLY_ADD, p, 0, q, invert_q, d, 0);
        else {
            step(plan, GPU_INTERPOLATE, b, 0, a, 0, c, 0);
            step(plan, bias == 2 ? GPU_ADD_SIGNED : GPU_ADD, step_code, 0, d, 0, filler, 0);
        }
    } else {
        if (kind == ONE_INPUT) step(plan, GPU_SUBTRACT, d, 0, x, 0, filler, 0);
        else {
            if (kind == PRODUCT) step(plan, GPU_MODULATE, p, 0, q, invert_q, filler, 0);
            else step(plan, GPU_INTERPOLATE, b, 0, a, 0, c, 0);
            step(plan, GPU_SUBTRACT, d, 0, step_code, 0, filler, 0);
        }
    }
}

/* An input of a PICA stage: its source and operand. second: the second PICA stage of a console stage, where
 * the previous result is in the buffer; at: the PICA stage. */
static void resolve(Environment *e, int side, int code, int invert, int second, int at, GPU_TEVSRC *source,
                    int *operand)
{
    Combiner *cb = &e->combiner[at];
    int kind = code >> 1, alpha = code & 1;
    uint8_t value[3];

    if (kind >= K_C0 && kind <= K_C2 && e->written_by[kind - K_C0 + 1] >= 0) {
        if (e->written_by[kind - K_C0 + 1] == e->index - 1) kind = K_PREV; /* else its starting value */
    }
    if (kind == K_STEP) {
        *source = GPU_PREVIOUS;
    } else if (kind == K_PREV) {
        *source = second || at == 0 ? GPU_PREVIOUS_BUFFER : GPU_PREVIOUS;
    } else if (kind == K_TEX && e->unit >= 0) {
        *source = (GPU_TEVSRC)(GPU_TEXTURE0 + e->unit);
    } else if (kind == K_RAS && e->stage->ras_channel < 2) {
        *source = GPU_PRIMARY_COLOR;
    } else {
        int k, clash = 0;
        if (!constant_value(e, side, code, value)) { /* a register written two or more stages before */
            for (k = 0; k < 3; k++) value[k] = (uint8_t)clamp_byte(gfx.tev_register[kind - K_C0 + 1][alpha ? 3 : k]);
        }
        if (side == 0) {
            if (cb->has_constant[0] && memcmp(cb->constant, value, 3) != 0) clash = 1;
            else memcpy(cb->constant, value, 3), cb->has_constant[0] = 1;
        } else {
            if (cb->has_constant[1] && cb->constant[3] != value[0]) clash = 1;
            else cb->constant[3] = value[0], cb->has_constant[1] = 1;
        }
        constant_clashes += clash;
        *source = GPU_CONSTANT;
        alpha = 0; /* the constant holds the value as asked for */
    }
    if (side == 0) *operand = (alpha && kind != K_KONST && *source != GPU_CONSTANT ? GPU_TEVOP_RGB_SRC_ALPHA
                                                                                    : GPU_TEVOP_RGB_SRC_COLOR) + invert;
    else *operand = GPU_TEVOP_A_SRC_ALPHA + invert;
}

/* The textures the stages read, on up to three units, in the order the stages first read them. */
static void bind_units(const GfxState *state)
{
    unsigned i;
    int u;

    unit_count = 0;
    for (i = 0; with_textures && i < state->stage_count; i++) {
        const GfxStage *stage = &state->stage[i];
        const GfxBinding *binding = &state->map[stage->tex_map & 7];
        PicaTexture *p;
        if (!stage->tex_enable || !binding->texture) continue;
        for (u = 0; u < unit_count; u++) {
            if (units[u].map == (stage->tex_map & 7) && units[u].coord == (stage->tex_coord & 7)) break;
        }
        if (u < unit_count || unit_count == UNITS) continue;
        p = texture_for(binding);
        if (!p) continue;
        units[unit_count].map = stage->tex_map & 7;
        units[unit_count].coord = stage->tex_coord & 7;
        units[unit_count].scale[0] = state->coord_scale[stage->tex_coord & 7][0] / (float)p->width;
        units[unit_count].scale[1] = state->coord_scale[stage->tex_coord & 7][1] / (float)p->height;
        C3D_TexBind(unit_count, &p->tex);
        unit_count++;
    }
}

static int unit_of(const GfxStage *stage)
{
    int u;

    if (!stage->tex_enable || !gfx_state.map[stage->tex_map & 7].texture) return -1;
    for (u = 0; u < unit_count; u++) {
        if (units[u].map == (stage->tex_map & 7) && units[u].coord == (stage->tex_coord & 7)) return u;
    }
    return -1;
}

static void commit(Environment *e)
{
    int k, side;

    for (k = 0; k < PICA_STAGES; k++) {
        C3D_TexEnv *env = C3D_GetTexEnv(k);
        C3D_TexEnvInit(env);
        if (k >= e->count) continue;
        {
            Combiner *cb = &e->combiner[k];
            for (side = 0; side < 2; side++) {
                C3D_TexEnvMode mode = side ? C3D_Alpha : C3D_RGB;
                C3D_TexEnvSrc(env, mode, cb->source[side][0], cb->source[side][1], cb->source[side][2]);
                C3D_TexEnvFunc(env, mode, cb->func[side]);
                C3D_TexEnvScale(env, mode, cb->scale[side]);
            }
            C3D_TexEnvOpRgb(env, (GPU_TEVOP_RGB)cb->operand[0][0], (GPU_TEVOP_RGB)cb->operand[0][1],
                            (GPU_TEVOP_RGB)cb->operand[0][2]);
            C3D_TexEnvOpAlpha(env, (GPU_TEVOP_A)cb->operand[1][0], (GPU_TEVOP_A)cb->operand[1][1],
                              (GPU_TEVOP_A)cb->operand[1][2]);
            C3D_TexEnvColor(env, (u32)cb->constant[0] | (u32)cb->constant[1] << 8 | (u32)cb->constant[2] << 16 |
                                     (u32)cb->constant[3] << 24);
        }
    }
    C3D_TexEnvBufUpdate(C3D_Both, e->buffer_mask);
    C3D_TexEnvBufColor((u32)clamp_byte(gfx.tev_register[0][0]) | (u32)clamp_byte(gfx.tev_register[0][1]) << 8 |
                       (u32)clamp_byte(gfx.tev_register[0][2]) << 16 | (u32)clamp_byte(gfx.tev_register[0][3]) << 24);
}

static void environment(const GfxState *state)
{
    static Environment e;
    unsigned i;
    int k, side;

    bind_units(state);
    memset(&e, 0, sizeof e);
    e.state = state;
    for (k = 0; k < 4; k++) e.written_by[k] = -1;
    ras_channel = 0;
    for (i = 0; i < state->stage_count; i++) {
        if (state->stage[i].ras_channel < 2) {
            ras_channel = state->stage[i].ras_channel;
            break;
        }
    }
    for (i = 0; i < state->stage_count; i++) {
        Plan plan[2];
        int steps, base = e.count;
        e.stage = &state->stage[i];
        e.index = (int)i;
        e.unit = unit_of(e.stage);
        plan_side(&e, 0, &plan[0]);
        plan_side(&e, 1, &plan[1]);
        steps = plan[0].steps > plan[1].steps ? plan[0].steps : plan[1].steps;
        if (base + steps > PICA_STAGES) {
            too_many_stages++;
            break;
        }
        if (steps == 2 && base > 0 && base - 1 < 4) e.buffer_mask |= 1 << (base - 1);
        for (k = 0; k < steps; k++) {
            Combiner *cb = &e.combiner[base + k];
            for (side = 0; side < 2; side++) {
                int n = k - (steps - plan[side].steps), j;
                if (n < 0) { /* this side is done in the last stage: the previous result goes through */
                    resolve(&e, side, CODE(K_PREV, side), 0, 0, base + k, &cb->source[side][0], &cb->operand[side][0]);
                    cb->source[side][1] = cb->source[side][2] = GPU_PREVIOUS;
                    cb->operand[side][1] = cb->operand[side][2] = 0;
                    cb->func[side] = GPU_REPLACE;
                    cb->scale[side] = GPU_TEVSCALE_1;
                    continue;
                }
                for (j = 0; j < 3; j++) {
                    resolve(&e, side, plan[side].step[n].code[j], plan[side].step[n].invert[j], k > 0, base + k,
                            &cb->source[side][j], &cb->operand[side][j]);
                }
                cb->func[side] = plan[side].step[n].func;
                cb->scale[side] = n == plan[side].steps - 1 ? (GPU_TEVSCALE)plan[side].scale : GPU_TEVSCALE_1;
            }
        }
        e.count = base + steps;
        e.written_by[e.stage->color_dest & 3] = (int)i;
        e.written_by[e.stage->alpha_dest & 3] = (int)i;
        e.written_by[0] = -1; /* PREV is the previous result, whoever wrote it */
    }
    if (e.count == 0) { /* no stage: the vertex colour */
        Combiner *cb = &e.combiner[0];
        for (side = 0; side < 2; side++) {
            cb->source[side][0] = cb->source[side][1] = cb->source[side][2] = GPU_PRIMARY_COLOR;
            cb->func[side] = GPU_REPLACE;
            cb->scale[side] = GPU_TEVSCALE_1;
        }
        cb->operand[0][0] = GPU_TEVOP_RGB_SRC_COLOR;
        e.count = 1;
    }
    commit(&e);
}

/* The vertex colour alone, for clears. */
static void plain_environment(void)
{
    static Environment e;

    memset(&e, 0, sizeof e);
    e.combiner[0].source[0][0] = e.combiner[0].source[1][0] = GPU_PRIMARY_COLOR;
    e.combiner[0].source[0][1] = e.combiner[0].source[0][2] = GPU_PRIMARY_COLOR;
    e.combiner[0].source[1][1] = e.combiner[0].source[1][2] = GPU_PRIMARY_COLOR;
    e.combiner[0].func[0] = e.combiner[0].func[1] = GPU_REPLACE;
    e.combiner[0].scale[0] = e.combiner[0].scale[1] = GPU_TEVSCALE_1;
    e.count = 1;
    commit(&e);
    unit_count = 0;
    ras_channel = 0;
}

static void apply_state(void)
{
    static const GPU_LOGICOP logic[16] = {
        GPU_LOGICOP_CLEAR, GPU_LOGICOP_AND, GPU_LOGICOP_AND_REVERSE, GPU_LOGICOP_COPY,
        GPU_LOGICOP_AND_INVERTED, GPU_LOGICOP_NOOP, GPU_LOGICOP_XOR, GPU_LOGICOP_OR,
        GPU_LOGICOP_NOR, GPU_LOGICOP_EQUIV, GPU_LOGICOP_INVERT, GPU_LOGICOP_OR_REVERSE,
        GPU_LOGICOP_COPY_INVERTED, GPU_LOGICOP_OR_INVERTED, GPU_LOGICOP_NAND, GPU_LOGICOP_SET};
    const GfxState *state = &gfx_state;
    const uint32_t *viewport = &gfx.xf_register[0x1A];
    unsigned mask = 0;

    port_count(PORT_COUNT_STATES, 1);
    gfx_prepare_state();
    set_projection(gfx_float(viewport[0]), gfx_float(viewport[1]), gfx_float(viewport[3]) - (float)state->offset_x,
                   gfx_float(viewport[4]) - (float)state->offset_y, gfx_float(viewport[2]), gfx_float(viewport[5]));
    environment(state);
    set_transform();

    if (state->logic >= 0) {
        C3D_ColorLogicOp(logic[state->logic & 15]);
    } else if (state->subtract) {
        C3D_AlphaBlend(GPU_BLEND_REVERSE_SUBTRACT, GPU_BLEND_REVERSE_SUBTRACT, GPU_ONE, GPU_ONE, GPU_ONE, GPU_ONE);
    } else if (state->blend) {
        GPU_BLENDFACTOR source = blend_factor(state->source_factor, 1), dest = blend_factor(state->dest_factor, 0);
        C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, source, dest, source, dest);
    } else {
        C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
    }
    alpha_compare(state);
    if (state->color_write) mask |= GPU_WRITE_RED | GPU_WRITE_GREEN | GPU_WRITE_BLUE;
    if (state->alpha_write && state->frame_has_alpha) mask |= GPU_WRITE_ALPHA;
    if (state->depth_test && state->depth_write) mask |= GPU_WRITE_DEPTH;
    C3D_DepthTest(state->depth_test != 0, state->depth_test ? compare[state->depth_function & 7] : GPU_ALWAYS,
                  (GPU_WRITEMASK)mask);
    /* The console's front faces go clockwise on its screen; citro3d's examples keep faces that go
     * counter-clockwise on the 3DS's screen with GPU_CULL_BACK_CCW. So culling the console's back faces
     * (its mode 1) is culling those that go counter-clockwise on a picture shown the right way round:
     * GPU_CULL_FRONT_CCW; the other way round when the picture is mirrored once or SOAL_PICA_CULL=-1. */
    cull_all = 0;
    if (state->cull == 0 || cull_setting == 0) {
        C3D_CullFace(GPU_CULL_NONE);
    } else if (state->cull == 3) {
        cull_all = 1;
    } else {
        int counter_clockwise = ((state->cull == 1) != mirrored) != (cull_setting < 0);
        C3D_CullFace(counter_clockwise ? GPU_CULL_FRONT_CCW : GPU_CULL_BACK_CCW);
    }
}

/* -- the transform on the PICA ---------------------------------------------------------------------- */

/* The shader's uniforms (pica.v.pica). The position and normal matrices of the vertices of the batch
 * being made are in a palette of SLOTS: a matrix index of the console (a row of the transform unit's
 * memory) gets a slot when a vertex first needs it, and keeps it while the rows it was made from stay as
 * they were (gfx.h, xf_row_stamp). A full palette ends the batch. A slot is never changed while the batch
 * holds a vertex that reads it: uniforms reach the GPU when the batch is drawn. */
#define SLOTS 8
#define LIGHTS 6
static int gpu_transform = 1;  /* SOAL_PICA_TRANSFORM */
static int gpu_ok;             /* the state's lighting is one the shader does */
static int final_at, m_at[3], n_at[3], lpos_at, ldir_at, lcol_at, latt_at, matreg_at, ambreg_at, matsel_at,
           ambsel_at, litmask_at, dsel_at, spot_at, lights_at, anylight_at;
static uint32_t lighting_control, lights_clock, lights_checked;
static int slot_count;
static int8_t slot_of_matrix[64];
static uint32_t slot_clock[SLOTS], slot_checked[64];
static uint32_t gpu_draws, cpu_draws, palette_flushes;

/* SOAL_PICA_CHECK=1: what the shader is given, kept here too, so that its arithmetic can be done again on
 * the CPU and compared with gfx_draw.c's lighting of the same vertex (check_vertex). */
static int check;
/* SOAL_PICA_DEBUG=N changes what the shader is given, to see which part of it a fault is in: 1 no
 * lighting (the material), 2 the ambient only, 3 the first light only, 4 every light white, 5 a white
 * material instead of the vertex's or the register's. */
static int pica_debug;
static struct {
    float material[4], ambient[4], matsel[4], ambsel[4], litmask[4], dsel[4], spot;
    float lpos[LIGHTS][4], ldir[LIGHTS][4], lcol[LIGHTS][4], latt[LIGHTS][4];
    int lights, any;
} mirror;

/* The clock now, and later changes of the memory get a later one (gfx.h). */
static uint32_t look(void)
{
    gfx.xf_written = 0;
    return gfx.xf_clock;
}

static uint32_t stamp_of(unsigned first_word, unsigned words)
{
    unsigned row = first_word >> 2, last = (first_word + words - 1) >> 2;
    uint32_t stamp = gfx.xf_floor;
    for (; row <= last && row < 0x200; row++) {
        if (gfx.xf_row_stamp[row] > stamp) stamp = gfx.xf_row_stamp[row];
    }
    return stamp;
}

static void unpack(uint32_t value, float out[4])
{
    out[0] = (float)(value >> 24), out[1] = (float)(value >> 16 & 0xFF);
    out[2] = (float)(value >> 8 & 0xFF), out[3] = (float)(value & 0xFF);
}

static unsigned light_mask(uint32_t control)
{
    return (control >> 2 & 0xF) | (control >> 11 & 0xF) << 4;
}

static void reset_palette(void)
{
    slot_count = 0;
    memset(slot_of_matrix, -1, sizeof slot_of_matrix);
}

/* The slot of matrix index m, given one now if need be; -1 when the palette is full. */
static int matrix_slot(unsigned m)
{
    const uint32_t *p = &gfx.xf_memory[m * 4], *n = &gfx.xf_memory[0x400 + 3 * (m & 31)];
    int s = slot_of_matrix[m & 63], k;

    if (s >= 0) {
        if (slot_checked[m & 63] == gfx.xf_clock) return s;
        if (stamp_of(m * 4, 12) <= slot_clock[s] && stamp_of(0x400 + 3 * (m & 31), 9) <= slot_clock[s]) {
            slot_checked[m & 63] = gfx.xf_clock;
            return s;
        }
    }
    if (slot_count == SLOTS) return -1;
    s = slot_count++;
    for (k = 0; k < 3; k++) {
        C3D_FVUnifSet(GPU_VERTEX_SHADER, m_at[k] + s, gfx_float(p[4 * k]), gfx_float(p[4 * k + 1]),
                      gfx_float(p[4 * k + 2]), gfx_float(p[4 * k + 3]));
        C3D_FVUnifSet(GPU_VERTEX_SHADER, n_at[k] + s, gfx_float(n[3 * k]), gfx_float(n[3 * k + 1]),
                      gfx_float(n[3 * k + 2]), 0.0f);
    }
    slot_clock[s] = look();
    slot_of_matrix[m & 63] = (int8_t)s;
    slot_checked[m & 63] = slot_clock[s];
    return s;
}

/* A number past the PICA's 24-bit floats (about 2^64) or close to it, logged the first times it is seen. */
static int past_floats(float value) { return !(value > -1e15f && value < 1e15f); }

static void note_too_big(unsigned light, const char *what, const float v[3])
{
    static int logged;
    if (logged++ < 8) port_log("PICA: light %u's %s %g %g %g is past the shader's numbers", light, what, v[0], v[1], v[2]);
}

/* The lights of `lighting_control` (light memory, 0x600 on). A light's position past 1e15 (a directional
 * light, put far away) is brought nearer along the same line from the origin: the vertices are near the
 * origin of view space, so the direction to it stays the same to the last bits, and the shader's floats
 * hold it. */
static void upload_lights(void)
{
    unsigned mask = light_mask(lighting_control), light;
    int count = 0, attenuate = (int)(lighting_control >> 9 & 1);

    for (light = 0; light < 8; light++) {
        const uint32_t *w = &gfx.xf_memory[0x600 + 16 * light];
        float color[4], a[3] = {1.0f, 0.0f, 0.0f}, k[3] = {1.0f, 0.0f, 0.0f};
        int i;
        if (!(mask >> light & 1)) continue;
        if (attenuate) {
            for (i = 0; i < 3; i++) a[i] = gfx_float(w[4 + i]), k[i] = gfx_float(w[7 + i]);
        }
        unpack(w[3], color);
        {
            float pos[3] = {gfx_float(w[10]), gfx_float(w[11]), gfx_float(w[12])}, largest = 0.0f;
            for (i = 0; i < 3; i++) largest = fabsf(pos[i]) > largest ? fabsf(pos[i]) : largest;
            if (past_floats(largest)) {
                note_too_big(light, "position", pos);
                for (i = 0; i < 3; i++) pos[i] = largest > 0.0f && largest < INFINITY ? pos[i] * (1e15f / largest) : 0.0f;
            }
            if (past_floats(a[0]) || past_floats(a[1]) || past_floats(a[2])) note_too_big(light, "angle attenuation", a);
            if (past_floats(k[0]) || past_floats(k[1]) || past_floats(k[2])) note_too_big(light, "distance attenuation", k);
            C3D_FVUnifSet(GPU_VERTEX_SHADER, lpos_at + count, pos[0], pos[1], pos[2], k[0]);
        }
        C3D_FVUnifSet(GPU_VERTEX_SHADER, ldir_at + count, gfx_float(w[13]), gfx_float(w[14]), gfx_float(w[15]), k[1]);
        C3D_FVUnifSet(GPU_VERTEX_SHADER, lcol_at + count, color[0], color[1], color[2], color[3]);
        C3D_FVUnifSet(GPU_VERTEX_SHADER, latt_at + count, a[0], a[1], a[2], k[2]);
        if (check) {
            float *q[4] = {mirror.lpos[count], mirror.ldir[count], mirror.lcol[count], mirror.latt[count]};
            for (i = 0; i < 3; i++) q[0][i] = gfx_float(w[10 + i]), q[1][i] = gfx_float(w[13 + i]), q[3][i] = a[i];
            q[0][3] = k[0], q[1][3] = k[1], q[3][3] = k[2];
            memcpy(q[2], color, sizeof color);
        }
        count++;
    }
    C3D_IVUnifSet(GPU_VERTEX_SHADER, lights_at, count > 0 ? count - 1 : 0, 0, 1, 0);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER, anylight_at, count > 0 && (lighting_control & 2));
    mirror.lights = count, mirror.any = count > 0 && (lighting_control & 2);
    if (pica_debug == 2) C3D_BoolUnifSet(GPU_VERTEX_SHADER, anylight_at, 0);
    if (pica_debug == 3) C3D_IVUnifSet(GPU_VERTEX_SHADER, lights_at, 0, 0, 1, 0);
    if (pica_debug == 4) {
        int i;
        for (i = 0; i < count; i++) C3D_FVUnifSet(GPU_VERTEX_SHADER, lcol_at + i, 255.0f, 255.0f, 255.0f, 255.0f);
    }
    lights_clock = look();
}

/* After apply_state's environment (ras_channel, units): whether the shader can do this state's transform
 * and lighting, and its uniforms when it can. The console's projection (GXSetProjection: six numbers and
 * the type) times the PICA's (set_projection) takes view space to the PICA's clip space. */
static void set_transform(void)
{
    const uint32_t *p = &gfx.xf_register[0x20];
    unsigned channel = (unsigned)ras_channel, channels = gfx.xf_register[0x09] & 3, mask = 0, light;
    uint32_t color = gfx.xf_register[0x0E + channel], alpha = gfx.xf_register[0x10 + channel];
    int color_lit = channel < channels && (color & 2), alpha_lit = channel < channels && (alpha & 2), u, count = 0;
    float material[4], ambient[4], fn;
    C3D_Mtx console, out;

    gpu_ok = 0;
    if (!gpu_transform) return;
    /* the alpha lit with other lights or functions than the colour: the CPU's */
    if (color_lit && alpha_lit && (color & 0x7FBC) != (alpha & 0x7FBC)) return;
    lighting_control = color_lit ? color : alpha_lit ? alpha : 0;
    if (color_lit || alpha_lit) mask = light_mask(lighting_control);
    for (light = 0; light < 8; light++) count += (int)(mask >> light & 1);
    if (count > LIGHTS) return;
    for (u = 0; u < unit_count; u++) { /* coordinates made from a lit colour: the CPU's */
        unsigned type = gfx.xf_register[0x40 + units[u].coord] >> 4 & 7;
        if (type == 2 || type == 3) return;
    }

    Mtx_Zeros(&console);
    console.r[0].x = gfx_float(p[0]);
    console.r[1].y = gfx_float(p[2]);
    console.r[2].z = gfx_float(p[4]);
    console.r[2].w = gfx_float(p[5]);
    if (p[6] & 1) { /* orthographic */
        console.r[0].w = gfx_float(p[1]);
        console.r[1].w = gfx_float(p[3]);
        console.r[3].w = 1.0f;
    } else {
        console.r[0].z = gfx_float(p[1]);
        console.r[1].z = gfx_float(p[3]);
        console.r[3].z = -1.0f;
    }
    Mtx_Multiply(&out, &projection, &console);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, final_at, &out);

    if (channel < channels) {
        unpack(gfx.xf_register[0x0C + channel], material);
        unpack(gfx.xf_register[0x0A + channel], ambient);
        C3D_FVUnifSet(GPU_VERTEX_SHADER, matsel_at, color & 1 ? 1.0f : 0.0f, color & 1 ? 1.0f : 0.0f,
                      color & 1 ? 1.0f : 0.0f, alpha & 1 ? 1.0f : 0.0f);
        C3D_FVUnifSet(GPU_VERTEX_SHADER, ambsel_at, color & 0x40 ? 1.0f : 0.0f, color & 0x40 ? 1.0f : 0.0f,
                      color & 0x40 ? 1.0f : 0.0f, alpha & 0x40 ? 1.0f : 0.0f);
    } else { /* no lit channel: the vertex's colour */
        memset(material, 0, sizeof material);
        memset(ambient, 0, sizeof ambient);
        C3D_FVUnifSet(GPU_VERTEX_SHADER, matsel_at, 1.0f, 1.0f, 1.0f, 1.0f);
        C3D_FVUnifSet(GPU_VERTEX_SHADER, ambsel_at, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    C3D_FVUnifSet(GPU_VERTEX_SHADER, matreg_at, material[0], material[1], material[2], material[3]);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, ambreg_at, ambient[0], ambient[1], ambient[2], ambient[3]);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, litmask_at, color_lit ? 1.0f : 0.0f, color_lit ? 1.0f : 0.0f,
                  color_lit ? 1.0f : 0.0f, alpha_lit ? 1.0f : 0.0f);
    if (pica_debug == 1) C3D_FVUnifSet(GPU_VERTEX_SHADER, litmask_at, 0.0f, 0.0f, 0.0f, 0.0f);
    if (pica_debug == 5) {
        C3D_FVUnifSet(GPU_VERTEX_SHADER, matreg_at, 255.0f, 255.0f, 255.0f, 255.0f);
        C3D_FVUnifSet(GPU_VERTEX_SHADER, matsel_at, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    fn = (float)(lighting_control >> 7 & 3);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, dsel_at, fn == 1.0f || fn == 3.0f ? 1.0f : 0.0f, fn == 2.0f ? 1.0f : 0.0f,
                  fn == 0.0f ? 1.0f : 0.0f, 0.0f);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, spot_at, (lighting_control >> 9 & 1) && (lighting_control >> 10 & 1) ? 1.0f : 0.0f,
                  0.0f, 0.0f, 0.0f);
    if (check) {
        int k;
        for (k = 0; k < 4; k++) {
            int c = k < 3 ? (color & 1) != 0 : (alpha & 1) != 0, a = k < 3 ? (color & 0x40) != 0 : (alpha & 0x40) != 0;
            if (channel >= channels) c = 1, a = 0;
            mirror.material[k] = material[k], mirror.ambient[k] = ambient[k];
            mirror.matsel[k] = (float)c, mirror.ambsel[k] = (float)a;
            mirror.litmask[k] = k < 3 ? (float)color_lit : (float)alpha_lit;
        }
        mirror.dsel[0] = fn == 1.0f || fn == 3.0f ? 1.0f : 0.0f, mirror.dsel[1] = fn == 2.0f ? 1.0f : 0.0f;
        mirror.dsel[2] = fn == 0.0f ? 1.0f : 0.0f;
        mirror.spot = (lighting_control >> 9 & 1) && (lighting_control >> 10 & 1) ? 1.0f : 0.0f;
    }
    upload_lights();
    gpu_ok = 1;
}

/* gfx.h: asked before each draw's vertices. */
unsigned gfx_gl_gpu_draw(unsigned primitive)
{
    unsigned coords = 0;
    int u;

    if (!gpu_transform || primitive > 4) { /* lines and points are widened in clip space (quad) */
        cpu_draws++;
        return 0;
    }
    if (!in_frame) begin_frame();
    if (gfx.state_changed || gfx_state.epoch != gfx.texture_epoch) {
        port_time_push(gfx.in_list ? PORT_TIME_STATE_LIST : PORT_TIME_STATE);
        gfx_gl_flush();
        apply_state();
        port_time_pop();
    }
    if (!gpu_ok) {
        cpu_draws++;
        return 0;
    }
    if (gfx.xf_clock != lights_checked) { /* the light memory changed since its upload? */
        lights_checked = gfx.xf_clock;
        if ((lighting_control & 2 || light_mask(lighting_control)) && stamp_of(0x600, 0x80) > lights_clock) {
            gfx_gl_flush();
            upload_lights();
        }
    }
    look();
    gpu_draws++;
    for (u = 0; u < unit_count; u++) coords |= 1u << units[u].coord;
    return 0x10000 | coords;
}

static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

/* pica.v.pica's untransformed path, step by step, for vertex v; its colour (0..255) compared with the
 * CPU's lighting of the same vertex. The first differences are logged with what went into them. */
static void check_vertex(const GfxVertex *v, const GfxVertex *cpu)
{
    static unsigned logged, agreed, differed;
    const uint32_t *p = &gfx.xf_memory[v->matrix * 4], *n = &gfx.xf_memory[0x400 + 3 * (v->matrix & 31)];
    const float *in = v->color[ras_channel], *want = cpu->color[ras_channel];
    float r1[3], r2[3], r4[4], r5[4], out[4], length;
    int k, i, bad = 0;

    if (!gpu_ok) return;
    for (k = 0; k < 3; k++) {
        r1[k] = gfx_float(p[4 * k]) * v->x + gfx_float(p[4 * k + 1]) * v->y + gfx_float(p[4 * k + 2]) * v->z +
                gfx_float(p[4 * k + 3]);
        r2[k] = gfx_float(n[3 * k]) * v->normal[0] + gfx_float(n[3 * k + 1]) * v->normal[1] +
                gfx_float(n[3 * k + 2]) * v->normal[2];
    }
    length = dot(r2, r2);
    length = length > 0.0f ? 1.0f / sqrtf(length) : 1e18f;
    for (k = 0; k < 3; k++) r2[k] *= length;
    for (k = 0; k < 4; k++) {
        r4[k] = mirror.material[k] + mirror.matsel[k] * (in[k] - mirror.material[k]);
        r5[k] = mirror.ambient[k] + mirror.ambsel[k] * (in[k] - mirror.ambient[k]);
    }
    for (i = 0; mirror.any && i < mirror.lights; i++) {
        const float *lp = mirror.lpos[i], *ld = mirror.ldir[i], *la = mirror.latt[i];
        float l[3], d2, inv, d, nl, la_, nh, cosine, x, num, den, diffuse;
        for (k = 0; k < 3; k++) l[k] = lp[k] - r1[k];
        d2 = dot(l, l);
        inv = d2 > 0.0f ? 1.0f / sqrtf(d2) : 1e18f;
        for (k = 0; k < 3; k++) l[k] *= inv;
        d = d2 * inv;
        nl = dot(r2, l), la_ = dot(l, ld), nh = dot(r2, ld);
        la_ = la_ > 0.0f ? la_ : 0.0f, nh = nh > 0.0f ? nh : 0.0f;
        nh *= nl >= 0.0f ? 1.0f : 0.0f;
        cosine = nh + mirror.spot * (la_ - nh);
        x = cosine + mirror.spot * (d - cosine);
        num = la[0] + (la[1] + la[2] * cosine) * cosine;
        num = num > 0.0f ? num : 0.0f;
        den = lp[3] + (ld[3] + la[3] * x) * x;
        diffuse = mirror.dsel[0] * nl + mirror.dsel[1] * (nl > 0.0f ? nl : 0.0f) + mirror.dsel[2];
        diffuse *= num * (1.0f / den);
        for (k = 0; k < 4; k++) r5[k] += diffuse * mirror.lcol[i][k];
    }
    for (k = 0; k < 4; k++) {
        float sum = r5[k] < 0.0f ? 0.0f : r5[k] > 255.0f ? 255.0f : r5[k];
        float unlit = r4[k] / 255.0f;
        out[k] = 255.0f * (unlit + mirror.litmask[k] * (sum * r4[k] / 65025.0f - unlit));
        if (fabsf(out[k] - want[k]) > 2.0f) bad = 1;
    }
    if (bad) differed++;
    else agreed++;
    if ((agreed + differed) % 100000 == 0) port_log("PICA check: %u vertices agree with the CPU, %u differ", agreed, differed);
    if (!bad && !(agreed == 1 && logged < 40)) return;
    if (logged++ >= 40) return;
    port_log("PICA check %s: retrace %u, channel %d, lights %d%s, control %08X %08X, channels %u", bad ? "DIFFERS" : "agrees",
             port_frame, ras_channel, mirror.lights, mirror.any ? "" : " (off)", gfx.xf_register[0x0E + ras_channel],
             gfx.xf_register[0x10 + ras_channel], gfx.xf_register[0x09] & 3);
    port_log("  shader %.1f %.1f %.1f %.1f, CPU %.1f %.1f %.1f %.1f; vertex colour %.1f %.1f %.1f %.1f", out[0], out[1],
             out[2], out[3], want[0], want[1], want[2], want[3], in[0], in[1], in[2], in[3]);
    port_log("  material %.0f %.0f %.0f %.0f (select %.0f %.0f), ambient %.0f %.0f %.0f %.0f (select %.0f %.0f), sum %.1f %.1f %.1f %.1f, lit %.0f %.0f",
             mirror.material[0], mirror.material[1], mirror.material[2], mirror.material[3], mirror.matsel[0],
             mirror.matsel[3], mirror.ambient[0], mirror.ambient[1], mirror.ambient[2], mirror.ambient[3],
             mirror.ambsel[0], mirror.ambsel[3], r5[0], r5[1], r5[2], r5[3], mirror.litmask[0], mirror.litmask[3]);
    for (i = 0; i < mirror.lights; i++) {
        port_log("  light %d: colour %.0f %.0f %.0f %.0f, position %g %g %g, k %g %g %g, a %g %g %g", i, mirror.lcol[i][0],
                 mirror.lcol[i][1], mirror.lcol[i][2], mirror.lcol[i][3], mirror.lpos[i][0], mirror.lpos[i][1],
                 mirror.lpos[i][2], mirror.lpos[i][3], mirror.ldir[i][3], mirror.latt[i][3], mirror.latt[i][0],
                 mirror.latt[i][1], mirror.latt[i][2]);
    }
}

/* -- triangles --------------------------------------------------------------------------------------- */

void gfx_gl_flush(void)
{
    if (!in_frame || vertex_used == batch_start) return;
    C3D_DrawArrays(GPU_TRIANGLES, (int)batch_start, (int)(vertex_used - batch_start));
    port_count(PORT_COUNT_DRAWS, 1);
    port_count(PORT_COUNT_VERTICES, vertex_used - batch_start);
    gfx.triangles += (vertex_used - batch_start) / 3;
    batch_start = vertex_used;
    if (gpuCmdBufOffset >= split_at) {
        flush_vertices();
        C3D_FrameSplit(GX_CMDLIST_FLUSH);
        if (++splits == MAX_FRAME_SPLITS) split_at = UINT32_MAX;
    }
}

static void put_in(const GfxVertex *v, int slot)
{
    PicaVertex *out = &vertices[vertex_used++];
    const float *color = v->color[ras_channel];
    int u;

    out->x = v->x, out->y = v->y, out->z = v->z;
    if (v->untransformed) {
        out->w = (float)slot;
        out->nx = v->normal[0], out->ny = v->normal[1], out->nz = v->normal[2], out->nw = 1.0f;
    } else {
        out->w = v->w;
        out->nx = out->ny = out->nz = out->nw = 0.0f;
    }
    out->r = color[0], out->g = color[1], out->b = color[2], out->a = color[3];
    for (u = 0; u < UNITS; u++) {
        if (u < unit_count) {
            const float *coord = v->tex[units[u].coord];
            float q = coord[2] != 0.0f ? coord[2] : 1.0f;
            out->st[u][0] = coord[0] / q * units[u].scale[0];
            out->st[u][1] = 1.0f - coord[1] / q * units[u].scale[1]; /* the PICA's rows go from the bottom up */
        } else {
            out->st[u][0] = out->st[u][1] = 0.0f;
        }
    }
}

static void put(const GfxVertex *v)
{
    put_in(v, 0);
}

/* The palette slots of three untransformed vertices, all in the batch being made: when they do not fit,
 * the batch is drawn and the palette starts again. */
static void slots_of(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c, int slot[3])
{
    slot[0] = matrix_slot(a->matrix), slot[1] = slot[0] >= 0 ? matrix_slot(b->matrix) : -1;
    slot[2] = slot[1] >= 0 ? matrix_slot(c->matrix) : -1;
    if (slot[2] >= 0) return;
    gfx_gl_flush();
    reset_palette();
    palette_flushes++;
    slot[0] = matrix_slot(a->matrix), slot[1] = matrix_slot(b->matrix), slot[2] = matrix_slot(c->matrix);
}

void gfx_gl_triangle(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c)
{
    int slot[3] = {0, 0, 0};

    if (!in_frame) begin_frame();
    if (gfx.state_changed || gfx_state.epoch != gfx.texture_epoch) {
        port_time_push(gfx.in_list ? PORT_TIME_STATE_LIST : PORT_TIME_STATE);
        gfx_gl_flush();
        apply_state();
        port_time_pop();
    }
    if (cull_all) return;
    if (vertex_used + 3 > vertex_limit || command_words() > COMMAND_LIMIT) { /* until the frame ends */
        static uint32_t told_frame;
        if (told_frame != frames) { /* once a frame: why */
            told_frame = frames;
            port_log("PICA: frame %lu drops triangles: %lu of %lu vertices used, command buffer %.0f%% full",
                     (unsigned long)frames, (unsigned long)vertex_used, (unsigned long)vertex_limit,
                     command_words() * (100.0f / COMMAND_WORDS));
        }
        dropped++;
        return;
    }
    if (a->untransformed) slots_of(a, b, c, slot);
    put_in(a, slot[0]), put_in(b, slot[1]), put_in(c, slot[2]);
}

/* As gfx_gl.c: a line or a point as two triangles around it, each sent both ways round. */
static void quad(const GfxVertex *a, const GfxVertex *b, float px, float py, float qx, float qy)
{
    float sx = gfx_float(gfx.xf_register[0x1A]), sy = gfx_float(gfx.xf_register[0x1B]);
    GfxVertex corner[4];
    static const float sign[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    int k;

    if (sx == 0.0f || sy == 0.0f) return;
    for (k = 0; k < 4; k++) {
        corner[k] = k < 2 ? *a : *b;
        corner[k].x += (sign[k][0] * px + sign[k][1] * qx) / sx * corner[k].w;
        corner[k].y += (sign[k][0] * py + sign[k][1] * qy) / sy * corner[k].w;
    }
    gfx_gl_triangle(&corner[0], &corner[1], &corner[2]);
    gfx_gl_triangle(&corner[0], &corner[2], &corner[1]);
    gfx_gl_triangle(&corner[0], &corner[2], &corner[3]);
    gfx_gl_triangle(&corner[0], &corner[3], &corner[2]);
}

void gfx_gl_line(const GfxVertex *a, const GfxVertex *b)
{
    float sx = gfx_float(gfx.xf_register[0x1A]), sy = gfx_float(gfx.xf_register[0x1B]);
    float width = (float)(gfx.bp[0x22] & 0xFF) / 12.0f, dx, dy, length;

    if (a->w <= 0.0f || b->w <= 0.0f) return;
    if (width < 0.5f) width = 0.5f;
    dx = (b->x / b->w - a->x / a->w) * sx, dy = (b->y / b->w - a->y / a->w) * sy;
    length = sqrtf(dx * dx + dy * dy);
    if (length <= 0.0f) return;
    quad(a, b, -dy / length * width, dx / length * width, 0.0f, 0.0f);
}

void gfx_gl_point(const GfxVertex *a)
{
    float size = (float)(gfx.bp[0x22] >> 8 & 0xFF) / 12.0f;

    if (a->w <= 0.0f) return;
    if (size < 0.5f) size = 0.5f;
    quad(a, a, size, 0.0f, 0.0f, size);
}

/* -- the frame buffer -------------------------------------------------------------------------------- */

/* GXSetCopyClear's colour and depth into a rectangle, under the colour, alpha and depth write controls:
 * two triangles in pixels, whatever the depth test. */
void gfx_gl_clear(int left, int top, int width, int height)
{
    int colour = (gfx.bp[0x41] >> 3 & 1) != 0, alpha = (gfx.bp[0x41] >> 4 & 1) && (gfx.bp[0x43] & 7) == 1;
    unsigned mask = (colour ? GPU_WRITE_RED | GPU_WRITE_GREEN | GPU_WRITE_BLUE : 0) | (alpha ? GPU_WRITE_ALPHA : 0) |
                    (gfx.bp[0x40] >> 4 & 1 ? GPU_WRITE_DEPTH : 0);
    GfxVertex corner[4];
    int k;

    if (!in_frame) begin_frame();
    gfx_gl_flush();
    if (!mask || vertex_used + 6 > vertex_limit || command_words() > COMMAND_LIMIT) return;
    set_projection(1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f);
    plain_environment();
    C3D_AlphaTest(false, GPU_ALWAYS, 0);
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_DepthTest(true, GPU_ALWAYS, (GPU_WRITEMASK)mask);
    memset(corner, 0, sizeof corner);
    for (k = 0; k < 4; k++) {
        corner[k].x = (float)(k == 1 || k == 2 ? left + width : left);
        corner[k].y = (float)(k >= 2 ? top + height : top);
        corner[k].z = (float)(gfx.bp[0x51] & 0xFFFFFF);
        corner[k].w = 1.0f;
        corner[k].color[0][0] = (float)(gfx.bp[0x4F] & 0xFF);
        corner[k].color[0][1] = (float)(gfx.bp[0x50] >> 8 & 0xFF);
        corner[k].color[0][2] = (float)(gfx.bp[0x50] & 0xFF);
        corner[k].color[0][3] = (float)(gfx.bp[0x4F] >> 8 & 0xFF);
    }
    put(&corner[0]), put(&corner[1]), put(&corner[2]);
    put(&corner[0]), put(&corner[2]), put(&corner[3]);
    gfx_gl_flush();
    gfx.state_changed = 1; /* the next draw sets its own state again */
}

/* Not yet: the frame buffer stays on the GPU, and copies to textures see the software buffer. */
void gfx_gl_read(int left, int top, int width, int height, int depth)
{
    (void)left, (void)top, (void)width, (void)height, (void)depth;
}

/* The display transfer halves the finished target into the top screen's buffer. */
void gfx_gl_present(int left, int top, int width, int height)
{
    float usage;

    (void)left, (void)top, (void)width, (void)height;
    if (!in_frame) begin_frame();
    port_time_push(PORT_TIME_PRESENT);
    gfx_gl_flush();
    usage = end_frame();
    port_count(PORT_COUNT_CMDBUF, usage * 1000.0f);
    port_count(PORT_COUNT_SPLITS, splits);
    port_time_pop();
    __atomic_store_n(&gfx_pica_frames_shown, gfx_pica_frames_shown + 1, __ATOMIC_RELAXED);
    gfx.state_changed = 1;
    if (frames % 600 == 0 && port_trace("time")) {
        port_log("PICA: frame %lu: %lu vertices in the last frame, %d textures, %lu triangles dropped, %lu "
                 "textures too large, command buffer %.0f%% full at the end; %lu environments cut at six "
                 "PICA stages, %lu constant clashes, %lu textures without memory to decode; linear %lu KB free; "
                 "draws transformed on the PICA %lu, on the CPU %lu, batches ended by a full palette %lu",
                 (unsigned long)frames, (unsigned long)vertex_used, texture_count, (unsigned long)dropped,
                 (unsigned long)too_big, usage * 100.0f, (unsigned long)too_many_stages,
                 (unsigned long)constant_clashes, (unsigned long)no_memory, (unsigned long)linearSpaceFree() / 1024,
                 (unsigned long)gpu_draws, (unsigned long)cpu_draws, (unsigned long)palette_flushes);
    }
}

/* Pixels of the 800x480 picture, top row first, with the bounds citro3d's examples give for that;
 * picture_flip 1 turns it upside down, 2 mirrors it. */
static void make_tilt(void)
{
    int flip = picture_flip;

    Mtx_OrthoTilt(&tilt, flip & 2 ? (float)TARGET_WIDTH : 0.0f, flip & 2 ? 0.0f : (float)TARGET_WIDTH,
                  flip & 1 ? 0.0f : (float)TARGET_HEIGHT, flip & 1 ? (float)TARGET_HEIGHT : 0.0f, 0.0f, 1.0f, true);
}

/* For trials on the console (live_3ds.c, the touch screen): 0 turns the picture upside down, 1 the
 * textures' rows, 2 the faces that are culled. Returns a line saying how each stands. */
const char *gfx_pica_toggle(int which)
{
    static char line[96];
    int i;

    if (which == 0) {
        picture_flip ^= 1;
        mirrored ^= 1;
        make_tilt();
    } else if (which == 1) {
        texture_flip ^= 1;
        for (i = 0; i < texture_count; i++) textures[i].version = ~textures[i].owner->version; /* upload again */
    } else if (which == 2) {
        cull_setting = -cull_setting;
    }
    gfx.state_changed = 1;
    snprintf(line, sizeof line, "picture %s, textures %s, faces %s", picture_flip & 1 ? "flipped" : "as made",
             texture_flip & 1 ? "top row first" : "bottom row first", cull_setting > 0 ? "as made" : "other side");
    return line;
}

void gfx_pica_close(void)
{
    if (!started) return;
    if (in_frame) {
        vertex_used = batch_start; /* leave an unfinished batch out of the last submission */
        end_frame();
    }
    if (split_bytes && frames) LightEvent_Wait(&frame_done);
    C3D_Fini();
    free_retired_textures();
    started = 0;
}

int gfx_gl_start(void)
{
    C3D_AttrInfo *attributes;
    C3D_BufInfo *buffers;
    C3D_DEPTHTYPE depth;
    unsigned x, y;
    int flip;
    long split_setting;

    for (y = 0; y < 8; y++) {
        for (x = 0; x < 8; x++) {
            morton[y * 8 + x] = (uint8_t)((x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3);
        }
    }
    with_textures = port_setting_number("SOAL_PICA_TEX", 1) != 0;
    gfx_texture_transient = 1; /* each texture once, in the PICA's copy (gfx_tex.c) */
    texture_flip = (int)port_setting_number("SOAL_PICA_TEXFLIP", 0) ^ 1;
    cull_setting = (int)port_setting_number("SOAL_PICA_CULL", 1);
    split_setting = port_setting_number("SOAL_PICA_SPLIT", 32768);
    split_bytes = split_setting > 0 ? (uint32_t)split_setting : 0;
    heap_flush = !split_bytes || port_setting_number("SOAL_PICA_HEAPFLUSH", 0) != 0;
    if (!C3D_Init(COMMAND_BYTES)) {
        port_log("PICA: citro3d does not start: drawing in software");
        return 0;
    }
    started = 1;
    if (split_bytes) {
        LightLock_Init(&queue_finish_lock);
        LightEvent_Init(&frame_done, RESET_STICKY);
        c3d_queue_finish = c3d_queue->callback;
        c3d_queue->callback = queue_finished;
    }
    /* The target is given in the screen buffer's orientation: 480 across, 800 down. C3D_DEPTHTYPE is a
     * transparent union of an int and an enum, which clang does not take as one with short enums; a
     * union of four bytes is passed as the int is. */
    depth.__i = GPU_RB_DEPTH24_STENCIL8;
    target = C3D_RenderTargetCreate(TARGET_HEIGHT, TARGET_WIDTH, GPU_RB_RGBA8, depth);
    vertex_limit = VERTEX_BYTES / sizeof(PicaVertex);
    vertices = linearAlloc(VERTEX_BYTES);
    if (!target || !vertices) {
        port_log("PICA: no memory for the target or the vertices: drawing in software");
        gfx_pica_close();
        return 0;
    }
    C3D_RenderTargetSetOutput(target, GFX_TOP, GFX_LEFT, TRANSFER_FLAGS);
    shader = DVLB_ParseFile((u32 *)port_pica_shader, port_pica_shader_size);
    shaderProgramInit(&program);
    shaderProgramSetVsh(&program, &shader->DVLE[0]);
    C3D_BindProgram(&program);
    projection_at = shaderInstanceGetUniformLocation(program.vertexShader, "projection");
    {
        static const char *const rows[3][2] = {{"m0", "n0"}, {"m1", "n1"}, {"m2", "n2"}};
        shaderInstance_s *vs = program.vertexShader;
        int k;
        for (k = 0; k < 3; k++) {
            m_at[k] = shaderInstanceGetUniformLocation(vs, rows[k][0]);
            n_at[k] = shaderInstanceGetUniformLocation(vs, rows[k][1]);
        }
        final_at = shaderInstanceGetUniformLocation(vs, "final");
        lpos_at = shaderInstanceGetUniformLocation(vs, "lpos");
        ldir_at = shaderInstanceGetUniformLocation(vs, "ldir");
        lcol_at = shaderInstanceGetUniformLocation(vs, "lcol");
        latt_at = shaderInstanceGetUniformLocation(vs, "latt");
        matreg_at = shaderInstanceGetUniformLocation(vs, "matreg");
        ambreg_at = shaderInstanceGetUniformLocation(vs, "ambreg");
        matsel_at = shaderInstanceGetUniformLocation(vs, "matsel");
        ambsel_at = shaderInstanceGetUniformLocation(vs, "ambsel");
        litmask_at = shaderInstanceGetUniformLocation(vs, "litmask");
        dsel_at = shaderInstanceGetUniformLocation(vs, "dsel");
        spot_at = shaderInstanceGetUniformLocation(vs, "spot");
        lights_at = shaderInstanceGetUniformLocation(vs, "lights");
        anylight_at = shaderInstanceGetUniformLocation(vs, "anylight");
    }
    gpu_transform = port_setting_number("SOAL_PICA_TRANSFORM", 1) != 0;
    check = port_setting_number("SOAL_PICA_CHECK", 0) != 0;
    pica_debug = (int)port_setting_number("SOAL_PICA_DEBUG", 0);
    if (check) gfx_check_vertex = check_vertex;
    reset_palette();
    attributes = C3D_GetAttrInfo();
    AttrInfo_Init(attributes);
    AttrInfo_AddLoader(attributes, 0, GPU_FLOAT, 4); /* v0: position */
    AttrInfo_AddLoader(attributes, 1, GPU_FLOAT, 4); /* v1: colour */
    AttrInfo_AddLoader(attributes, 2, GPU_FLOAT, 2); /* v2: texture coordinate of unit 0 */
    AttrInfo_AddLoader(attributes, 3, GPU_FLOAT, 4); /* v3: those of units 1 and 2 */
    AttrInfo_AddLoader(attributes, 4, GPU_FLOAT, 4); /* v4: the normal; w says untransformed */
    buffers = C3D_GetBufInfo();
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, vertices, sizeof(PicaVertex), 5, 0x43210);
    flip = (int)port_setting_number("SOAL_PICA_FLIP", 0);
    picture_flip = flip & 3;
    mirrored = (flip ^ flip >> 1) & 1; /* a picture shown mirrored turns the faces round */
    make_tilt();
    C3D_DepthMap(true, -1.0f, 0.0f);
    port_log("drawing with the PICA200 (citro3d), %u vertices a frame at most", (unsigned)vertex_limit);
    port_log("PICA: split %lu bytes, heap flush %d", (unsigned long)split_bytes, heap_flush);
    return 1;
}
