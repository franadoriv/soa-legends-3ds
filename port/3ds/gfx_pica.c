/* The port's triangles on a New 3DS's GPU (the PICA200), with citro3d. Built by build_arm.py --3ds in
 * place of port/host/gfx_gl.c, whose functions (gfx.h) it implements; live_3ds.c makes gfx.gl true when the
 * program runs live. The stream and the registers stay the CPU's (gfx_fifo.c), as does vertex decoding
 * (here or in gfx_draw.c). Most vertices come untransformed: the vertex shader (pica.v.pica) does the
 * position matrix, projection and lighting, with the matrices in a palette of uniforms. The others,
 * including lines and points, come transformed and lit by the CPU in the console's clip space;
 * SOAL_PICA_TRANSFORM=0 sends all of them so.
 *
 * A first form, to see the game on the console:
 *   - the texture environment on the PICA's combiner stages, with up to three textures (see "the texture
 *     environment" below for what is approximated);
 *   - depth, blending, logic operations, the alpha compare when one of its two tests decides, culling;
 *   - clears as rectangles drawn with the clear colour and depth, under the write controls;
 *   - fog, by a texture of its curve (or the colour alpha) and a combiner stage after the environment's (set_fog);
 *   - copies of the frame's colour into textures, made by the GPU from its target (gfx_gl_copy);
 *   - not done: the scissor box, projected texture coordinates (divided per vertex), depth and intensity
 *     copies (constants).
 *
 * The picture: the console's 640x480 at the centre of an 800x480 target, the top screen's 400x240 twice
 * over; the display transfer halves it onto the top screen. Like the screen's own buffer the target is
 * turned a quarter, which citro3d's Mtx_OrthoTilt accounts for: the matrix the shader gets is that one,
 * composed with the console's viewport. Depth is GX depth divided by 2^24, complemented on the sky map.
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
#include "../host/ninja_native.h"
#include "bottom_map.h"

extern const uint8_t port_pica_shader[]; /* pica.v.pica, assembled by the build */
extern const uint32_t port_pica_shader_size;

/* The target: the top screen's 400x240 twice over, in the screen's own orientation, the console's 640
 * columns in the middle of the 800, halved by the display transfer. SOAL_PICA_HALF=1: the screen's own
 * 400x240, the console's picture halved as it is drawn, a quarter of the pixels for the GPU to fill (the default;
 * 0 the larger target). */
static int half;
/* Stereoscopic 3D (SOAL_STEREO=1; needs SOAL_PICA_HALF=1 and SOAL_PICA_SPLIT): the target holds both eyes, 400x240
 * each (in its own orientation 240 across, the eyes one after the other down its 800). While the 3D slider is up each
 * draw is made twice, once for each eye: the eye's viewport and a shift of the console's clip x by k (1 - D / w), the
 * eye's k the slider times SOAL_STEREO_PIXELS pixels of the screen at infinity (left eye to the left), D the depth
 * that stays on the screen's plane (SOAL_STEREO_DEPTH, in the game's view-space units); 2D (orthographic
 * projections) and clears stay on the screen's plane. The state is set once for both. The eyes go to the top
 * screen's two buffers by display transfers of our own, and the buffers are swapped when the frame is done
 * (queue_finished). With the slider down, one picture, as without stereo. */
static int stereo, eyes = 1, eye_flat, eye_at = -1, present_eyes;
/* The top screen's 800-pixel mode (SOAL_WIDE=1 or the debug menu; needs SOAL_PICA_HALF=1 and SOAL_PICA_SPLIT; not on
 * the Old 2DS): the target 800x240, the console's 640 columns drawn 1:1 across (FRAME_LEFT 80) and halved down, shown
 * by a display transfer of our own into the top screen's buffer (which libctru makes 800 lines long for the second eye)
 * with the screen in its wide mode (gfxSetWide, at the frame's end). Its lines are half as wide as in the 400-pixel
 * mode, so the console's picture keeps its shape. Exclusive with stereo: a wide frame has one eye. Without stereo the
 * target is made again at the frame that changes the mode (target_remake), so that the 400-pixel mode keeps the VRAM
 * the larger one takes. `wide` changes only between frames. */
static int wide, wide_able = 1, big, present_wide;
static volatile int wide_wanted;
static int shown_wide[4]; /* of the frames shown (shots) */
static float stereo_pixels, stereo_depth, stereo_out, stereo_slider, eye_pixels;
static int gpu_eye = -1; /* the eye whose viewport and scissor the GPU holds, -1 at a frame's start */
static u32 eye_offset(int e);
static void eye_view(int e);
static void eye_go(int e);
static int shown_eyes[4]; /* the eyes of the frames shown (shots) */

/* A draw (citro3d's call), for both eyes while the slider is up: first for the eye the GPU holds, then the draw's own
 * commands are copied after the other eye's viewport, scissor and shift (eye_go: register writes of our own). The
 * draw's commands are the end of what citro3d wrote for the call, from the write of GPUREG_PRIMITIVE_CONFIG before its
 * GPUREG_RESTART_PRIMITIVE (C3D_DrawElements and C3D_DrawArrays begin with the two, after the state
 * C3Di_UpdateContext sent, which holds for both eyes; C3D_DrawElements writes PRIMITIVE_CONFIG again later). The eyes
 * alternate from draw to draw, so the GPU switches once a draw. */
static u32 probe_viewport = ~0u;
static int eye_probe; /* SOAL_STEREO_PROBE (a measuring aid): 1 the second eye's copies left out, 2 the left eye always first, 3 the right, 4 no shift, 5 no limit out of the screen, 6 no depth of the screen's plane, 7 the shifts swapped, 8 as 7 with the right eye moved by its viewport, 9 citro3d's viewport and scissor set to each draw's first eye */

static void eye_again(int first, u32 from)
{
    u32 *buffer, size, to, at = from, before = UINT32_MAX, start = UINT32_MAX;

    GPUCMD_GetBuffer(&buffer, &size, &to);
    while (at + 1 < to) { /* a command: its first parameter, its header, the others, a word to keep 8-byte alignment */
        u32 header = buffer[at + 1], extra = header >> 20 & 0x7FF;
        if ((header & 0x3FF) == GPUREG_RESTART_PRIMITIVE && before < at &&
            (buffer[before + 1] & 0x3FF) == GPUREG_PRIMITIVE_CONFIG)
            start = before;
        before = at;
        at += 2 + extra + (extra & 1);
    }
    if (eye_probe == 1) return;
    eye_go(1 - first);
    GPUCMD_GetBuffer(&buffer, &size, &at);
    if (start < to && at + (to - start) <= size) GPUCMD_AddRawCommands(buffer + start, to - start);
}

static void state_settle(void);
#define EYE_DRAW(call)                                                                                                 \
    do {                                                                                                               \
        state_settle();                                                                                                \
        u32 *eye_buffer_, eye_size_, eye_from_;                                                                        \
        int eye_first_;                                                                                                \
        if (eyes != 2) {                                                                                               \
            call;                                                                                                      \
            break;                                                                                                     \
        }                                                                                                              \
        eye_first_ = eye_probe == 2 || eye_probe == 3 ? eye_probe - 2 : gpu_eye < 0 ? 0 : gpu_eye;                                                   \
        if (eye_probe == 9) eye_view(eye_first_), gpu_eye = -1;                                                        \
        eye_go(eye_first_);                                                                                            \
        GPUCMD_GetBuffer(&eye_buffer_, &eye_size_, &eye_from_);                                                        \
        call;                                                                                                          \
        eye_again(eye_first_, eye_from_);                                                                              \
    } while (0)

/* These read the global `half`: no function here may have a parameter or local of that name (gfx_gl_copy's copy
 * "halved" once was, and took the target for one of 800x480). */
#define TARGET_WIDTH (half ? (wide ? 800 : 400) : 800)
#define TARGET_HEIGHT (half ? 240 : 480)
#define FRAME_LEFT (TARGET_WIDTH / 10)
#define PIXEL_X (half && !wide ? 0.5f : 1.0f) /* the target's pixels in one of the console's, across */
#define PIXEL_Y (half ? 0.5f : 1.0f)          /* and down */
/* The frame's vertices: 116508 of them in 8 MB (65536 did not hold the heaviest frames of the attract demo).
 * The PICA's indices have 16 bits: the attribute buffer is bound at a window of 65536 vertices, moved on
 * when a batch would run past it (room_for). */
#define VERTEX_BYTES (8u << 20)
#define WINDOW_VERTICES 65536u
#define COMMAND_BYTES (1u << 20)
#define COMMAND_WORDS (COMMAND_BYTES / 4)
#define COMMAND_LIMIT (COMMAND_WORDS * 9 / 10)
#define MAX_FRAME_SPLITS (32 - 8 - big) /* clear, final list and display transfers also take queue entries */
/* One for each of gfx_tex.c's cache entries (its CACHE_SIZE), which own them. With fewer, a full table
 * left every texture met after that without one: parts of scenes drawn untextured. */
#define TEXTURE_LIMIT 1024
#define DEPTH_UNITS 16777216.0f
#define TRANSFER_FLAGS                                                                                       \
    (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |                         \
     GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) |           \
     GX_TRANSFER_SCALING(half ? GX_TRANSFER_SCALE_NO : GX_TRANSFER_SCALE_XY))

#define UNITS 3        /* the PICA's texture units that take coordinates of their own */
#define PICA_STAGES 6  /* its combiner stages */

typedef struct PicaVertex {
    float position[4];          /* the console's clip space; untransformed, the position and its palette slot */
    float color[4];          /* 0..255 */
    float st[UNITS][2];        /* 0..1 over each unit's PICA texture */
    float normal[4];      /* untransformed: the normal, and w 1; otherwise w 0 */
} PicaVertex;

_Static_assert(sizeof(PicaVertex) == 72, "PICA vertex stride");
_Static_assert(WINDOW_VERTICES <= UINT16_MAX + 1u, "PICA index range");

typedef struct PicaTexture {
    const GfxTexture *owner; /* the decoded texture it copies (gfx_tex.c's cache entry) */
    uint32_t version;        /* the owner's decoding it holds */
    uint32_t upload;         /* the GPU may have cached earlier pixels at this address */
    uint32_t frame;          /* the last frame that drew with it */
    uint16_t width, height;  /* powers of two, 8 or more */
    uint8_t levels;          /* mipmap levels held (SOAL_PICA_MIPS), 1 or more */
    int ready;
    C3D_Tex tex;
} PicaTexture;

typedef struct RetiredTexture {
    C3D_Tex tex;
    struct RetiredTexture *next;
} RetiredTexture;

/* Textures in VRAM (SOAL_PICA_VRAM, default 1). The GPU reads the textures in linear memory over the same bus as
 * the CPU: in the heavy window of the attract demo that cost the game thread about 1.5 ms a retrace, and the GPU
 * itself 3.5 of its 4.8 ms a frame (measured with every texture made an 8x8 one). A texture goes to VRAM while
 * there is room, else to linear memory; for room, the VRAM texture drawn longest ago, not in the last
 * VRAM_IDLE_FRAMES, is given up. The CPU cannot write VRAM: a texture is converted into a buffer in linear memory
 * that the GPU copies (a texture copy), in the frame's command queue, before the draws that use it (which go in
 * later); the buffer is freed when the frame is done. The queue has room for a few such copies a frame (VRAM_COPIES): a
 * texture met past them goes to linear memory (a scene's first frame meets dozens), and is moved to VRAM later when
 * it is drawn in two frames running and a copy fits (vram_move). */
#define VRAM_IDLE_FRAMES 60
#define VRAM_COPIES 4
typedef struct Staging {
    void *data;
    struct Staging *next;
} Staging;
static Staging *staging_list;
static int vram_on = -1;
static unsigned vram_copies; /* this frame's */
static uint32_t vram_full_frame = ~0u; /* the frame a move found no room */
static struct {
    uint32_t uploads, kilobytes, given_up, linear, no_copy, moved, moved_kilobytes;
} vram_stats;

static inline int in_vram(const void *p)
{
    return (uintptr_t)p >= 0x1F000000u && (uintptr_t)p < 0x1F600000u;
}

/* citro3d has no queue getter. Its installed library passes the context itself to libctru. */
extern char __C3D_Context[];
static gxCmdQueue_s *const c3d_queue = (gxCmdQueue_s *)__C3D_Context;
static void (*c3d_queue_finish)(gxCmdQueue_s *);
static LightLock queue_finish_lock;
static LightEvent frame_done;
static int frame_pending;
static int eyes_shown = 1; /* of the last frame shown: 2 with the right eye's buffer too */
/* The opening's title (SOAL_INTRO_3DS, default 1; intro_3ds.c): the last frame that drew with its texture (512x512
 * RGB5A3 whose bytes sum to C0DF7C8D), and for the frame made, the retraces since the first frame of the run that did
 * (-1 when it did not); the frame passed to the drain with its eyes' shift. The letters' sound (SOAL_INTRO_3DS_SOUND,
 * default 1) starts once a run, port_intro_sound_lead retraces before their flash (SOAL_INTRO_3DS_SOUND_LEAD). */
static int intro_on = -1, intro_sound = -1;
static uint32_t intro_frame, intro_start, intro_last, intro_sounded = ~0u;
static int intro_seen, frame_intro = -1, pending_intro = -1;
static float pending_eye_pixels;

/* The letters are drawn by the CPU into the buffers before they are shown: up to tens of milliseconds a frame in stereo.
 * The drain's callback runs on the GSP thread, on the game's core above the game's thread, which then fell behind and let
 * the sound run dry; so a frame with them is finished by a thread of their own on the third core (intro_main), above the
 * drawing thread, which waits for that frame anyway. 0 when there is none (no third core): the drain draws them. */
static Thread intro_thread;
static LightEvent intro_go;
static gxCmdQueue_s *intro_queue;
static volatile int intro_quit;

void port_3ds_overlay(int eyes); /* screens_3ds.c: the frames a second, before the buffers are shown */
void port_3ds_intro(int t, int eyes, float eye_pixels, int width); /* intro_3ds.c: the opening title's "3D" */
void port_intro_sound_start(void);
extern int port_intro_at, port_intro_sound_lead;

static C3D_RenderTarget *target;
static DVLB_s *shader;
static shaderProgram_s program;
static int projection_at;
static C3D_Mtx projection; /* the last set_projection */
static C3D_Mtx tilt; /* pixels of the target (800x480, or 400x240 halved), top row first, to its clip space */
static PicaVertex *vertices;
static uint32_t vertex_limit, vertex_used, batch_start;
static uint32_t window; /* the vertex the attribute buffer is bound at, which indices count from */
static uint32_t split_bytes, split_at, splits, flushed_vertex;
static uint16_t *indices;
static uint32_t index_used, batch_index, flushed_index;
static int heap_flush, grouped;
int (*gfx_pica_draw)(unsigned primitive, unsigned count, const GfxLayout *layout, const uint8_t *data,
                     const uint8_t *indexed);
static int state_emitted;
static uint32_t prepared_bp, prepared_floor, prepared_frame;
static uint32_t texture_upload;
static int started, in_frame, cull_all, with_textures = 1, cull_setting = 1;
static int mirrored;     /* the picture is shown mirrored once (SOAL_PICA_FLIP, the touch screen) */
static int picture_flip; /* SOAL_PICA_FLIP: 1 upside down, 2 mirrored */
/* The picture's width on the top screen, 320 (the console's 4:3) to 400 of its pixels (SOAL_PICTURE_WIDTH, default 400;
 * the debug menu, live_3ds.c: gfx_pica_picture_width). The GPU clips at the target's edges, not at the console's picture:
 * only the scissor kept the sides out, so a wider scissor shows more of the scene to the left and right at the same
 * scale, as a wider camera would. What the console draws in two dimensions stays 4:3 in the middle, but for flat draws
 * that span the console's whole width without a picture on them (no texture, or textures of at most FLAT_TEXELS a side:
 * backgrounds, fades, the bars of the story scenes, the shadows' quads; gfx_gl_span) and the clears of its whole width:
 * those are stretched across. Flat draws with a picture on them that reach the wider picture's edges as well (layers
 * larger than the screen: clouds, smoke) keep their scale and get the picture's scissor, so they show across it. A draw
 * of the console's whole width that reads a copy of the frame (scene changes) is stretched too, its coordinates
 * scaled back about the middle column (span_extend), so that it shows the whole copy at its own scale: the copy holds
 * the wider picture. So is one whose pictures repeat both ways and show one whole repeat across it at least (a pattern
 * that scrolls over the screen: Bleigock's bile in battle): what the wider picture adds is more of the same pattern.
 * A draw of the console's width whose pictures are plain at its edges gets bands of its edge columns beyond them
 * (gfx_gl_span, gfx_draw.c edge_draw); one that goes on a little past the console's width (GfxSpan.beyond: the
 * spyglass's mask) is drawn whole, with the picture's scissor, and its bands start from its own edges. A mesh of the console's width (more than 8 vertices) whose pictures
 * all repeat both ways is stretched across: the sky map's haze, a grid of triangles over the screen. The other flat draws keep the console's scissor, the 4:3 middle: menus
 * park their panels and icons just outside the console's picture, where the wider one would show them. */
static volatile int picture_width_wanted = 400;
static int picture_side;            /* the target's columns left out on each side this frame */
static float span_stretch = 1.0f;   /* this frame's picture width over the console's */
static int span_draw;               /* gfx_gl_span: the next draws span the console's whole width (1), the picture's (2) */
static GfxSpan span;                /* gfx_gl_span: the draw's coordinates square to the screen, their middle */
static int span_units;              /* the span changed: the units' coordinates are made again (find_units) */
static int span_extend;             /* find_units: the draw shows more of its pictures at their scale (see above) */
static int span_edges;              /* gfx_gl_span: the draw's pictures are plain at the console's edges (see below) */
static int span_whole;              /* gfx_gl_span: such a draw goes on past the console's width: drawn whole */
static int span_glow;               /* gfx_gl_span: a flash over the console's edge (GfxSpan.glow): drawn whole */
/* The log names the first few pictures each rule above takes (a texture once, sixteen in all). */
static void span_note(const char *what, uint32_t address)
{
    static uint32_t named[16];
    static unsigned count;
    unsigned i;
    for (i = 0; i < count; i++)
        if (named[i] == address) return;
    if (count == 16) return;
    named[count++] = address;
    port_log("PICA: %s %08lX at retrace %lu", what, (unsigned long)address, (unsigned long)gfx_frame_made_at());
}

int gfx_pica_spans;                 /* gfx.h: span_stretch is not 1, gfx_draw.c asks about each flat draw */
float gfx_pica_span_reach = 320.0f; /* gfx.h: the console's pixels from the middle column to the picture's edge */
static int scissor_side;            /* the columns left out for the draws now: picture_side, or FRAME_LEFT (flat ones) */
static int gpu_side = -1;           /* stereo: the side of the scissor eye_go last wrote */
static uint32_t frames, dropped, too_big, no_memory;
uint32_t gfx_pica_frames_shown; /* read by the remote server's status (remote_3ds.c), from another thread */

/* A screenshot of an exact frame (remote_3ds.c, "shot top RETRACE"): the first frame shown that the game made at that
 * retrace or later, whatever the network's delays, so that runs can be compared picture for picture. The top screen's
 * buffers are two: when a frame begins, the GPU has finished the last one, which is on the screen, and the buffer the
 * next transfer will write holds the one before it; that one is copied then if it is the frame asked for. */
static uint32_t shown_at[4];            /* the retrace each of the last frames was made at, by frames % 4 */
static uint32_t shot_wanted;            /* the remote thread's request, 0 when none */
static int shot_taken;                  /* 1 when shot_copy holds it */
static uint8_t *shot_copy;
static uint32_t shot_bytes, shot_made_at;
static u16 shot_columns, shot_rows;

/* remote_3ds.c: asks for the frame made at `retrace` or later; 0 when no memory. */
int gfx_pica_shot_ask(uint32_t retrace)
{
    if (!shot_copy) {
        shot_copy = malloc(400 * 240 * 4 * 2); /* stereo: the right eye after the left; wide: 800 lines */
        if (!shot_copy) return 0;
    }
    __atomic_store_n(&shot_taken, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&shot_wanted, retrace ? retrace : 1, __ATOMIC_RELEASE);
    return 1;
}

/* remote_3ds.c: the copy once taken (its size and the retrace its frame was made at), else NULL. */
const uint8_t *gfx_pica_shot_get(uint32_t *bytes, uint16_t *columns, uint16_t *rows, uint32_t *made_at)
{
    if (!__atomic_load_n(&shot_taken, __ATOMIC_ACQUIRE)) return NULL;
    *bytes = shot_bytes, *columns = shot_columns, *rows = shot_rows, *made_at = shot_made_at;
    return shot_copy;
}

/* begin_frame, the GPU idle: the buffer the next transfer writes holds frame frames - 1. */
static void shot_take(void)
{
    uint32_t wanted = __atomic_load_n(&shot_wanted, __ATOMIC_ACQUIRE), at;
    u16 columns = 0, rows = 0;
    u8 *buffer;
    size_t size;

    if (!wanted || frames < 2) return;
    at = shown_at[(frames - 1) % 4];
    if ((int32_t)(at - wanted) < 0) return;
    buffer = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL);
    columns = 240, rows = shown_wide[(frames - 1) % 4] ? 800 : 400; /* the frame's mode, not the screen's now */
    {
        GSPGPU_FramebufferFormat format = gfxGetScreenFormat(GFX_TOP);
        size = (size_t)columns * rows * (format == GSP_RGBA8_OES ? 4 : format == GSP_BGR8_OES ? 3 : 2);
    }
    if (!buffer || size > 400 * 240 * 4 * (shown_eyes[(frames - 1) % 4] == 2 ? 1 : 2)) return;
    GSPGPU_InvalidateDataCache(buffer, size); /* the GPU wrote it, behind the CPU's cache */
    memcpy(shot_copy, buffer, size);
    if (shown_eyes[(frames - 1) % 4] == 2) { /* the right eye after the left */
        u8 *right = buffer + size; /* the buffer's second half (libctru: half its size; wide mode answers the left) */
        GSPGPU_InvalidateDataCache(right, size);
        memcpy(shot_copy + size, right, size);
        size *= 2;
    }
    shot_bytes = (uint32_t)size, shot_columns = columns, shot_rows = rows, shot_made_at = at;
    __atomic_store_n(&shot_wanted, 0, __ATOMIC_RELAXED);
    __atomic_store_n(&shot_taken, 1, __ATOMIC_RELEASE);
}
/* The frames shown by the time since the one before (the status): up to 35 ms (on time at 30 a second), to 51, to 68,
 * more. */
uint32_t gfx_pica_gaps[4];
static PicaTexture textures[TEXTURE_LIMIT];
static int texture_count;
static RetiredTexture *retired_textures;
/* The textures of the batch being made: unit u reads the console's map units[u].map with coordinate
 * units[u].coord, taken to the PICA texture by `st`: s' = st[0] . (s, t, 1), t' = st[1] . (s, t, 1). For a texture of
 * the game's that is (s scaled to 0..1, 1 - t scaled: the PICA's rows go from the bottom up); for a copy of the frame
 * (screen_copy) the target's quarter turn too. */
typedef struct Unit {
    int map, coord;
    unsigned order; /* the channels' order it is read in (stage_order) */
    float st[2][3];
} Unit;
#define UNIT_ST(out, unit, s, t)                                                                                     \
    ((out)[0] = (unit)->st[0][0] * (s) + (unit)->st[0][1] * (t) + (unit)->st[0][2],                                  \
     (out)[1] = (unit)->st[1][0] * (s) + (unit)->st[1][1] * (t) + (unit)->st[1][2])
static Unit units[UNITS];
static int unit_count;
static unsigned unit_coords;
static int unit_retry;
static int units_flat;              /* every texture bound is at most FLAT_TEXELS a side: a colour, not a picture */
static int units_repeat;            /* every picture bound repeats both ways (a layer of haze or clouds) */
static int sides_on;                /* gfx_gl_sides_on: map 0 is the picture of the sides (sides_art) */
static PicaTexture sides_art;       /* gfx_gl_sides: the picture of the sides, both of them side by side */
static uint32_t sides_sum;          /* the texture it goes with; 0 before it was looked for */
static int sides_state;             /* 0 not looked for, 1 loaded, -1 none */
static unsigned sides_width, sides_height; /* the picture's, within sides_art's powers of two */
static const GfxBinding sides_sampler = {NULL, 0, 0, 1, 1, 0, 0, 0, 0}; /* clamped, linear, no mipmaps */
#define FLAT_TEXELS 16
static int ras_channel;             /* the lit channel the vertices carry as their colour */
/* A last stage that only adds the other channel's colour (PREV + RAS): drawn as a second pass (second_pass). The
 * channel + 1, 0 for none; the passes drawn and those left out, and why (the vertices lit on the CPU, the state). */
static int second_channel, batch_cpu_colours, second_setting = 1; /* SOAL_PICA_SECOND */
/* SOAL_PICA_IDIOMS: 1 the overbright idioms planned as one stage (rewrite_stages), 0 not, 2 also each environment so
 * planned logged once (its stages as stale_log writes them). */
static int idiom_setting = 1;
static uint32_t second_passes, second_cpu, second_other;
/* The transform unit's registers the transform and lighting are taken from (set_transform, native_batch): its own, or
 * those an NM_STATE stands for (native_state_batch, below). */
static uint32_t native_xf[0x58];
static const uint32_t *lit_xf = gfx.xf_register;
static int pica_native; /* the PICA holds an NM_STATE's state: prepare_pica applies the registers' again */
static uint32_t too_many_stages, constant_clashes; /* approximations, counted */
/* the texture environment's other approximations, counted per environment planned: registers read as their starting
 * value, a console PREV the PICA's buffer could not keep; and the overbright idioms planned as one stage */
static uint32_t stale_reads, prevs_lost, excess_idioms;
static uint8_t morton[64];

/* -- frames ------------------------------------------------------------------------------------------ */

static void set_transform(void); /* the transform on the PICA, below */

/* Setters affect the pending draw, so send the old batch before the first one. */
static void change_state(void)
{
    if (!state_emitted) gfx_gl_flush();
    state_emitted = 1;
}

enum { PIXEL_BLEND, PIXEL_ALPHA, PIXEL_DEPTH, PIXEL_CULL, PIXEL_STENCIL, PIXEL_GROUPS };
static unsigned pixel_values[PIXEL_GROUPS], pixel_known;
static int stencil_mode; /* ninja_native.h, NM_STENCIL (gfx_gl_stencil, below) */

static int pixel_changed(unsigned group, unsigned value)
{
    if (grouped && (pixel_known >> group & 1) && pixel_values[group] == value) return 0;
    change_state();
    pixel_known |= 1u << group;
    pixel_values[group] = value;
    return 1;
}

static void free_retired_textures(void)
{
    while (retired_textures) {
        RetiredTexture *old = retired_textures;
        retired_textures = old->next;
        C3D_TexDelete(&old->tex);
        free(old);
    }
    while (staging_list) { /* the last frame's copies into VRAM are done */
        Staging *old = staging_list;
        staging_list = old->next;
        linearFree(old->data);
        free(old);
    }
    vram_copies = 0;
}

static inline uint32_t command_words(void)
{
    return COMMAND_WORDS - gpuCmdBufSize + gpuCmdBufOffset;
}

static void flush_buffers(void)
{
    if (flushed_vertex != batch_start) {
        GSPGPU_FlushDataCache(vertices + flushed_vertex, (batch_start - flushed_vertex) * sizeof *vertices);
        flushed_vertex = batch_start;
    }
    if (flushed_index != batch_index) {
        GSPGPU_FlushDataCache(indices + flushed_index, (batch_index - flushed_index) * sizeof *indices);
        flushed_index = batch_index;
    }
}

/* The drained queue handed to citro3d (its swaps), and a frame armed by end_frame shown. Under queue_finish_lock. */
static void queue_done(gxCmdQueue_s *queue)
{
    c3d_queue_finish(queue);
    if (frame_pending) {
        frame_pending = 0;
        if (present_eyes) gfxScreenSwapBuffers(GFX_TOP, present_eyes == 2); /* stereo, wide: our own transfers */
        present_eyes = 0, present_wide = 0;
        LightEvent_Signal(&frame_done);
    }
}

/* A drain can arrive before FrameEnd has armed the swap, or after another list was added. */
static void queue_finished(gxCmdQueue_s *queue)
{
    LightLock_Lock(&queue_finish_lock);
    if (queue->lastEntry == queue->numEntries) {
        if (frame_pending) { /* the frame's transfers are done, its buffers not yet shown */
            eyes_shown = present_eyes ? present_eyes : 1;
            if (pending_intro >= 0 && intro_thread) { /* nothing is queued until frame_done: the queue waits */
                intro_queue = queue;
                LightEvent_Signal(&intro_go);
                LightLock_Unlock(&queue_finish_lock);
                return;
            }
            if (pending_intro >= 0) port_3ds_intro(pending_intro, eyes_shown, pending_eye_pixels, picture_width_wanted);
            port_3ds_overlay(eyes_shown);
        }
        queue_done(queue);
    }
    LightLock_Unlock(&queue_finish_lock);
}

/* The frames with the opening's "3D" (intro_thread): drawn, then shown as the drain would. */
static void intro_main(void *unused)
{
    (void)unused;
    for (;;) {
        LightEvent_Wait(&intro_go);
        if (intro_quit) break;
        port_3ds_intro(pending_intro, eyes_shown, pending_eye_pixels, picture_width_wanted);
        LightLock_Lock(&queue_finish_lock);
        port_3ds_overlay(eyes_shown);
        queue_done(intro_queue);
        LightLock_Unlock(&queue_finish_lock);
    }
}

/* The attributes of the frame's vertices (PicaVertex) and of a kept mesh's (KeptVertex, native_batch): the second
 * has no colour (a fixed white; a mesh of fn_80287C14's models has its vertices' colours, mesh_colour_attributes) and
 * the first texture coordinate only, from which the shader makes the units' (fromuv). mesh_bound: 1 the white ones,
 * 2 the coloured ones. */
static C3D_AttrInfo frame_attributes, mesh_attributes, mesh_colour_attributes;
static int mesh_bound, fromuv_at, texgen_at, mesh_color_attribute, mesh_coords_attribute, mesh_colour_coords_attribute;

static void bind_window(void)
{
    C3D_BufInfo *buffers = C3D_GetBufInfo(); /* marks the buffers to be sent again before the next draw */

    if (mesh_bound) {
        C3D_SetAttrInfo(&frame_attributes);
        C3D_BoolUnifSet(GPU_VERTEX_SHADER, fromuv_at, false);
        mesh_bound = 0;
    }
    BufInfo_Init(buffers);
    BufInfo_Add(buffers, vertices + window, sizeof(PicaVertex), 5, 0x43210);
}

static void copy_check(void);
static void mode_begin(void);
static void screen_mode(void);
static void make_tilt(void);

/* The picture's width for the frame that begins (picture_width_wanted). */
static void picture_begin(void)
{
    int width = picture_width_wanted, extra;

    if (width < 320) width = 320;
    if (width > 400) width = 400;
    extra = (width - 320) / 2 * (TARGET_WIDTH / 400); /* target columns each side */
    if (picture_side != FRAME_LEFT - extra) gfx.state_changed = 1;
    picture_side = FRAME_LEFT - extra;
    span_stretch = (float)(TARGET_WIDTH - 2 * picture_side) / (float)(TARGET_WIDTH - 2 * FRAME_LEFT);
    gfx_pica_span_reach = 320.0f * span_stretch;
    gfx_pica_spans = extra != 0;
}

/* The debug menu's (live_3ds.c) and the setting's: the picture `width` pixels wide on the top screen, 320 to 400. On the
 * game thread: the test of Ninja's batches (ninja_native.c) widens at once, the picture at the drawing thread's next
 * frame. */
void gfx_pica_picture_width(int width)
{
    if (width < 320) width = 320;
    if (width > 400) width = 400;
    picture_width_wanted = width;
    port_nm_cull_wide = (float)(width - 320); /* the console's pixels each side: twice the top screen's half */
}

int gfx_pica_picture_width_now(void)
{
    return picture_width_wanted;
}

/* The debug menu's (live_3ds.c) and SOAL_WIDE's: the top screen's 800-pixel mode, from the drawing thread's next frame.
 * Returns the mode now asked for: 0 where there is none (the Old 2DS, SOAL_PICA_HALF=0, SOAL_PICA_SPLIT=0). */
int gfx_pica_wide(int on)
{
    wide_wanted = on && wide_able;
    return wide_wanted;
}

int gfx_pica_wide_now(void)
{
    return wide_wanted;
}

/* The scissor's columns left out on each side for the draws that follow (stereo: eye_go writes it with the eye's). */
static void scissor_for(int side)
{
    if (side == scissor_side) return;
    scissor_side = side;
    if (eyes == 1) C3D_SetScissor(GPU_SCISSOR_NORMAL, 0, side, TARGET_HEIGHT, TARGET_WIDTH - side);
}

/* A picture of the console's width (not a copy of the frame) is "plain at its edges" when, on every row the draw shows,
 * the texels from its first column (and from its last) inward for EDGE_PIXELS of the console's pixels differ by at most
 * EDGE_LEVELS in each of red, green, blue and alpha from that column's: one colour, or colours that change only down
 * the screen (the emblem of the new game's opening: blue all round). gfx_draw.c then draws the draw itself the GPU's
 * way with the console's scissor, so that its depths are the GPU's, and after it (edge_draw), beyond the console's
 * columns, bands of its edge columns out to the picture's edges, with the picture's scissor (gfx_gl_span_edges). A
 * picture with more at its edges keeps the console's 4:3 middle (what is behind shows at the sides). The answers are
 * kept by texture, its decoding and the texels looked at. */
static int copy_at(uint32_t address); /* a copy of the frame may be there (below) */
#define EDGE_PIXELS 16
#define EDGE_LEVELS 12
#define EDGE_KEPT 8

typedef struct EdgeAnswer {
    const GfxTexture *texture;
    uint32_t version, sum;
    int left, right, top, bottom, strip;
    int plain;
} EdgeAnswer;

static int strip_plain(const GfxTexture *t, int edge, int inward, int top, int rows)
{
    int left = inward > 0 ? edge : edge + inward, width = (inward > 0 ? inward : -inward) + 1, x, y, c;
    const int at = inward > 0 ? 0 : width - 1; /* the edge column in the strip */
    uint32_t *texels;
    int plain = 1;

    if (left < 0 || top < 0) return 0;
    texels = malloc((size_t)width * (size_t)rows * sizeof *texels);
    if (!texels) return 0;
    if (!gfx_texture_region(t, (unsigned)left, (unsigned)top, (unsigned)width, (unsigned)rows, texels)) plain = 0;
    for (y = 0; plain && y < rows; y++) {
        const uint32_t *row = texels + y * width, edge_texel = row[at];
        for (x = 0; plain && x < width; x++) {
            for (c = 0; c < 32; c += 8) {
                int d = (int)(row[x] >> c & 0xFF) - (int)(edge_texel >> c & 0xFF);
                if (d > EDGE_LEVELS || d < -EDGE_LEVELS) plain = 0;
            }
        }
    }
    free(texels);
    return plain;
}

static int edges_plain(const GfxTexture *t, const GfxSpan *s, unsigned k)
{
    static EdgeAnswer kept[EDGE_KEPT];
    static unsigned next;
    float w = (float)t->width, h = (float)t->height, step = (s->s_right[k] - s->s_left[k]) * w / (s->x_right - s->x_left);
    float top_t = s->t_top[k] < s->t_bottom[k] ? s->t_top[k] : s->t_bottom[k];
    float bottom_t = s->t_top[k] < s->t_bottom[k] ? s->t_bottom[k] : s->t_top[k];
    EdgeAnswer a;
    unsigned i;

    if (!(step > 0.0f || step < 0.0f)) return 0;
    a.texture = t, a.version = t->version, a.sum = t->sum;
    a.left = (int)floorf(s->s_left[k] * w), a.right = (int)floorf(s->s_right[k] * w);
    a.top = (int)floorf(top_t * h), a.bottom = (int)floorf(bottom_t * h);
    a.strip = (int)ceilf(step * EDGE_PIXELS); /* towards the other edge */
    if (a.strip == 0) a.strip = step > 0.0f ? 1 : -1;
    for (i = 0; i < EDGE_KEPT; i++) {
        const EdgeAnswer *e = &kept[i];
        if (e->texture == t && e->version == a.version && e->sum == a.sum && e->left == a.left &&
            e->right == a.right && e->top == a.top && e->bottom == a.bottom && e->strip == a.strip)
            return e->plain;
    }
    a.plain = a.bottom >= a.top && strip_plain(t, a.left, a.strip, a.top, a.bottom - a.top + 1) &&
              strip_plain(t, a.right, -a.strip, a.top, a.bottom - a.top + 1);
    kept[next++ % EDGE_KEPT] = a;
    return a.plain;
}

/* Whether the draw's textures, those larger than FLAT_TEXELS a side, are all plain at the console's edges, and it has
 * one at least; the other textures' coordinates square to the screen too. No indirect stages. */
static int plain_edges(const GfxSpan *s)
{
    unsigned stages = (gfx.bp[0x00] >> 10 & 15) + 1, i;
    int pictures = 0;

    if (s->kind != 1 || !s->rect || (gfx.bp[0x00] >> 16 & 7)) return 0;
    for (i = 0; i < stages; i++) {
        uint32_t order = gfx.bp[0x28 + i / 2] >> (i & 1 ? 12 : 0), image, palette, base, w, h, coord;
        GfxTexture *t;
        if (!(order >> 6 & 1)) continue;
        coord = order >> 3 & 7;
        if (!(s->square >> coord & 1)) return 0;
        base = (order & 7) < 4 ? (order & 7) : 0x20 + (order & 7) - 4;
        image = gfx.bp[0x88 + base], palette = gfx.bp[0x98 + base];
        w = (image & 0x3FF) + 1, h = (image >> 10 & 0x3FF) + 1;
        if (w <= FLAT_TEXELS && h <= FLAT_TEXELS) continue;
        t = gfx_texture((gfx.bp[0x94 + base] & 0xFFFFFF) << 5, w, h, image >> 20 & 15, palette & 0x3FF,
                        palette >> 10 & 3);
        if (!t || copy_at(t->address) || !edges_plain(t, s, coord)) return 0;
        pictures++;
    }
    return pictures > 0;
}

static unsigned power_of_two(unsigned size);
static int texture_flip;

/* Pictures of the port's own for the sides (gfx.h). romfs:/textures/sides-SUM-WxH.rgba (or SOAL_TEXTURES's folder):
 * RGBA bytes, the left side's W/2 columns then the right side's, H rows from the top of the console's picture; each
 * side as wide as what the 400-pixel picture adds on that side. Made from the game's art (build/art), so only in the
 * program's RomFS, never in the repository. */
int gfx_gl_sides(uint32_t sum)
{
    static const uint32_t known[] = {0x627427C9u}; /* the parchment's atlas (battle results, menus) */
    char path[160];
    unsigned width = 80, height = 240, w2, h2, x, y, tiles_across;
    uint8_t *pixels;
    uint32_t *out;
    FILE *f;
    size_t i;

    if (sides_state) return sides_state > 0 && sum == sides_sum;
    for (i = 0; i < sizeof known / sizeof known[0] && known[i] != sum; i++) {
    }
    if (i == sizeof known / sizeof known[0]) return 0;
    sides_state = -1;
    snprintf(path, sizeof path, "%s/sides-%08lX-%ux%u.rgba", port_setting("SOAL_TEXTURES", "romfs:/textures"),
             (unsigned long)sum, width, height);
    f = fopen(path, "rb");
    if (!f) return 0;
    pixels = malloc((size_t)width * height * 4);
    if (!pixels || fread(pixels, 4, (size_t)width * height, f) != (size_t)width * height) {
        fclose(f);
        free(pixels);
        port_log("PICA: %s is not %ux%u RGBA", path, width, height);
        return 0;
    }
    fclose(f);
    w2 = power_of_two(width), h2 = power_of_two(height), tiles_across = w2 >> 3;
    if (!C3D_TexInit(&sides_art.tex, (u16)w2, (u16)h2, GPU_RGBA8)) {
        free(pixels);
        return 0;
    }
    out = (uint32_t *)sides_art.tex.data;
    memset(out, 0, (size_t)w2 * h2 * 4);
    for (y = 0; y < height; y++) {
        unsigned row = texture_flip & 1 ? y : h2 - 1 - y;
        size_t row_base = (size_t)(row >> 3) * tiles_across * 64;
        for (x = 0; x < width; x++) {
            unsigned column = texture_flip & 2 ? w2 - 1 - x : x;
            const uint8_t *c = &pixels[(y * width + x) * 4];
            out[row_base + (column >> 3) * 64 + morton[(row & 7) * 8 + (column & 7)]] =
                (uint32_t)c[0] << 24 | (uint32_t)c[1] << 16 | (uint32_t)c[2] << 8 | c[3];
        }
    }
    free(pixels);
    GSPGPU_FlushDataCache(out, (u32)w2 * h2 * 4);
    C3D_TexSetFilter(&sides_art.tex, GPU_LINEAR, GPU_LINEAR);
    C3D_TexSetWrap(&sides_art.tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
    sides_art.owner = NULL, sides_art.version = 0, sides_art.upload = ++texture_upload, sides_art.frame = frames;
    sides_art.width = (uint16_t)w2, sides_art.height = (uint16_t)h2, sides_art.levels = 1, sides_art.ready = 1;
    sides_width = width, sides_height = height, sides_sum = sum, sides_state = 1;
    port_log("PICA: the sides beside texture %08lX from %s", (unsigned long)sum, path);
    return 1;
}

void gfx_gl_sides_on(int on)
{
    if (on == sides_on) return;
    gfx_gl_flush();
    sides_on = on;
    span_units = 1;
    gfx.state_changed = 1;
}

/* gfx.h: the bands beside a draw with plain edges (1: the picture's scissor) or the draw itself (0: the console's). */
void gfx_gl_span_edges(int on)
{
    gfx_gl_flush(); /* what was drawn keeps its scissor */
    span_edges = on;
    gfx.state_changed = 1;
}

/* gfx.h: asked by gfx_draw.c before each draw while the picture is wider than the console's (gfx_pica_spans). */
int gfx_gl_span(const GfxSpan *given)
{
    static int extend_on = -1; /* SOAL_SPAN_EXTEND=0: neither layers, copies nor plain edges shown wider (comparisons) */
    GfxSpan plain;
    const GfxSpan *s = given;
    int edges;
    if (extend_on < 0) extend_on = port_setting_number("SOAL_SPAN_EXTEND", 1) != 0;
    if (!extend_on && s->kind) {
        plain = *s;
        plain.kind = 1, plain.square = 0, plain.rect = 0;
        s = &plain;
    }
    edges = with_textures && plain_edges(s);
    if (edges != span_edges) span_edges = edges, gfx.state_changed = 1;
    if ((edges && s->beyond) != span_whole) span_whole = edges && s->beyond, gfx.state_changed = 1;
    if (span_whole) span_note("a draw past the console's width drawn whole, its pictures plain at its edges: draw", 0);
    if ((given->glow && gfx_pica_span_more()) != span_glow) span_glow = !span_glow, gfx.state_changed = 1;
    if (s->kind == span_draw &&
        (!s->kind || (s->square == span.square && s->mesh == span.mesh &&
                      !memcmp(s->s_middle, span.s_middle, sizeof span.s_middle))))
        return edges;
    if (s->kind) span = *s;
    span_draw = s->kind;
    span_units = 1;
    gfx.state_changed = 1;
    return edges;
}

/* A frame the GPU did not finish (wait_frame_done), for a look afterwards: the command queue in the log, the frame's
 * command lists, vertices and indices into sdmc:/3ds/soal/hang-*.bin; with SOAL_PICA_HANG_REGISTERS=1 also the GPU's
 * registers (read last: on the console, reading a hung GPU's took the whole system with it, the network included). */
static void hang_write(const char *name, const void *data, size_t bytes)
{
    char path[64];
    FILE *f;

    snprintf(path, sizeof path, "sdmc:/3ds/soal/hang-%s.bin", name);
    if (!(f = fopen(path, "wb"))) return;
    fwrite(data, 1, bytes, f);
    fclose(f);
    port_log("PICA hang: %s, %u bytes, in %s", name, (unsigned)bytes, path);
}

static void hang_report(void)
{
    static u32 registers[0x300], outer[0x40];
    const gxCmdQueue_s *q = c3d_queue;
    unsigned i, lists = 0;

    port_log("PICA hang: frame %lu, armed %d; queue %u entries of %u, next %u, done %u", (unsigned long)frames,
             frame_pending, q->numEntries, q->maxEntries, q->curEntry, q->lastEntry);
    for (i = 0; i < q->numEntries && i < q->maxEntries; i++) {
        const u32 *e = q->entries[i].data;
        port_log("PICA hang: entry %u: %08lX %08lX %08lX %08lX %08lX %08lX %08lX %08lX", i, (unsigned long)e[0],
                 (unsigned long)e[1], (unsigned long)e[2], (unsigned long)e[3], (unsigned long)e[4], (unsigned long)e[5],
                 (unsigned long)e[6], (unsigned long)e[7]);
    }
    port_log("PICA hang: vertices at %08lX (physical %08lX), %lu, window %lu; indices at %08lX (physical %08lX), %lu; "
             "mesh bound %d, eyes %d, splits %d",
             (unsigned long)(uintptr_t)vertices, (unsigned long)osConvertVirtToPhys(vertices), (unsigned long)vertex_used,
             (unsigned long)window, (unsigned long)(uintptr_t)indices, (unsigned long)osConvertVirtToPhys(indices),
             (unsigned long)index_used, mesh_bound, eyes, (int)splits);
    for (i = 0; i < q->numEntries && i < q->maxEntries; i++) { /* the command lists (type 1: address, bytes) */
        const u32 *e = q->entries[i].data;
        char name[16];
        if ((e[0] & 0xFF) != 1 || !osConvertVirtToPhys((const void *)e[1]) || e[2] > COMMAND_BYTES) continue;
        snprintf(name, sizeof name, "commands-%u", lists++);
        hang_write(name, (const void *)e[1], e[2]);
    }
    hang_write("vertices", vertices, vertex_used * sizeof *vertices);
    hang_write("indices", indices, index_used * sizeof *indices);
    if (!port_setting_number("SOAL_PICA_HANG_REGISTERS", 0)) return;
    for (i = 0; i < 0x40; i += 32) GSPGPU_ReadHWRegs(0x400000 + i * 4, outer + i, 128);
    for (i = 0; i < 0x40; i += 8)
        port_log("PICA hang: outer %03X: %08lX %08lX %08lX %08lX %08lX %08lX %08lX %08lX", i * 4,
                 (unsigned long)outer[i], (unsigned long)outer[i + 1], (unsigned long)outer[i + 2],
                 (unsigned long)outer[i + 3], (unsigned long)outer[i + 4], (unsigned long)outer[i + 5],
                 (unsigned long)outer[i + 6], (unsigned long)outer[i + 7]);
    for (i = 0; i < 0x300; i += 32) GSPGPU_ReadHWRegs(0x401000 + i * 4, registers + i, 128);
    hang_write("registers", registers, sizeof registers);
    for (i = 0; i < 0x300; i += 8)
        port_log("PICA hang: register %03X: %08lX %08lX %08lX %08lX %08lX %08lX %08lX %08lX", i,
                 (unsigned long)registers[i], (unsigned long)registers[i + 1], (unsigned long)registers[i + 2],
                 (unsigned long)registers[i + 3], (unsigned long)registers[i + 4], (unsigned long)registers[i + 5],
                 (unsigned long)registers[i + 6], (unsigned long)registers[i + 7]);
}

/* Until the GPU has drawn the last frame. A hang of the GPU leaves a report (hang_report). While HOME, sleep or the
 * close has the console (screens_3ds.c port_3ds_away) the GPU is the system's: the frame waits without a report (it
 * wrote some 600 KB to the SD card each time HOME stayed open for 2 s). */
extern int port_3ds_away;

static void wait_frame_done(void)
{
    int waits = 0;
    while (LightEvent_WaitTimeout(&frame_done, 2000000000LL)) {
        if (__atomic_load_n(&port_3ds_away, __ATOMIC_ACQUIRE)) continue;
        if (++waits <= 3) port_log("PICA: frame %lu not finished by the GPU after %d s", (unsigned long)frames, 2 * waits);
        if (waits == 1) hang_report();
    }
}

/* SOAL_PICA_SKY_DEPTH: the cliff and its translucent layer can be less than
 * 128 GX depth units apart near 1, a single float24 step. Adding w to the GX
 * clip z before dividing by w loses that separation on the PICA.
 * Keep distant depths near zero instead. All draws sharing a depth buffer,
 * including the HUD and GX clears, must agree on which end is near.
 * The ship battles too: their clouds at the horizon are layers as close, and
 * went whole from one frame to the next. The HUD's layers, at the other end,
 * are spread (gfx.h gfx_layer_z). */
static int reverse_z, reverse_at, sky_depth;
static int projection_flip = -1;

static void begin_frame(void)
{
    if (in_frame) return;
    /* Waits until the GPU has drawn the last frame, whose vertices are then written over; not for the
     * screen's next refresh (C3D_FRAME_SYNCDRAW): the retraces keep the time (live_3ds.c). */
    port_time_push(PORT_TIME_GPU_WAIT);
    if (split_bytes && frames) wait_frame_done();
    mode_begin();
    C3D_FrameBegin(0);
    port_time_pop();
    if (frames) port_count(PORT_COUNT_GPU_US, C3D_GetDrawingTime() * 1000.0f); /* the last frame's, now done */
    shot_take();
    copy_check();
    free_retired_textures();
    int reverse = sky_depth && port_sky_frame();
    if (reverse != reverse_z) {
        reverse_z = reverse;
        projection_flip = -1;
        C3D_BoolUnifSet(GPU_VERTEX_SHADER, reverse_at, reverse_z);
    }
    C3D_RenderTargetClear(target, C3D_CLEAR_ALL, 0x000000FF, reverse_z ? 0 : 0x00FFFFFF);
    C3D_FrameDrawOn(target);
    picture_begin();
    scissor_side = picture_side;
    gpu_side = -1;
    /* Only the picture's columns (in the target's own orientation, rows; the console's 640 are 80 to 720 of the 800);
     * after C3D_FrameDrawOn, whose viewport turns the scissor off. */
    C3D_SetScissor(GPU_SCISSOR_NORMAL, 0, picture_side, TARGET_HEIGHT, TARGET_WIDTH - picture_side);
    if (stereo && wide) { /* one picture, the target's whole */
        eyes = 1;
        eye_pixels = 0.0f;
        gpu_eye = -1;
        eye_go(-1);
    } else if (stereo) {
        float slider = stereo_slider >= 0.0f ? stereo_slider : osGet3DSliderState();
        eyes = slider > 0.0f ? 2 : 1;
        eye_pixels = slider * stereo_pixels;
        eye_view(0); /* citro3d's own record: the left eye */
        gpu_eye = -1;
        probe_viewport = ~0u;
        if (eyes == 1) eye_go(-1); /* no shift */
    }
    { /* A measuring aid (SOAL_PICA_PROBE=1): every pixel but a corner's 16x16 left out by the scissor, so the
       * GPU does its vertex and command work but almost no pixel work. Pictures wrong while on. */
        static int probe = -1;
        if (probe < 0) probe = port_setting_number("SOAL_PICA_PROBE", 0);
        if (probe == 1) C3D_SetScissor(GPU_SCISSOR_NORMAL, 0, FRAME_LEFT, 16, FRAME_LEFT + 16);
    }
    in_frame = 1;
    vertex_used = batch_start = flushed_vertex = splits = 0;
    index_used = batch_index = flushed_index = 0;
    window = 0;
    bind_window();
    /* With both eyes a draw's commands are about half as long again: lists of twice the bytes (one run each, heavy
     * window: 64 KB 37.8 retraces a second, 32 KB 37.0, 16 KB 36.2, 8 KB 35.8; each submission costs the drawing
     * thread, and the GPU's work a frame is the same). */
    split_at = split_bytes ? (split_bytes * (unsigned)eyes - 1) / 4 + 1 : UINT32_MAX;
    if (split_bytes) gxCmdQueueRun(c3d_queue);
    frames++;
    gfx.state_changed = 1;
    stencil_mode = NM_STENCIL_OFF; /* shadows are begun and ended within a frame (ninja_native.c) */
}

static float end_frame(void)
{
    float usage;
    int final_list;

    flush_buffers();
    /* FrameEnd flushes the heap after queuing its final list, which may already be running. */
    if (split_bytes && heap_flush) C3D_FrameSplit(GX_CMDLIST_FLUSH);
    /* An empty final list leaves citro3d's usage at the last split's value. */
    final_list = gpuCmdBufOffset != 0;
    usage = (float)command_words() / COMMAND_WORDS;
    if (split_bytes) {
        LightLock_Lock(&queue_finish_lock);
        LightEvent_Clear(&frame_done);
        frame_pending = 1;
        pending_intro = frame_intro;
        pending_eye_pixels = stereo && eyes == 2 ? eye_pixels : 0.0f;
    }
    screen_mode(); /* the last frame is shown (begin_frame waited for it): the mode this one is shown in */
    if (big) { /* the frame's last list, then each eye into its buffer; armed above, so the drain swaps them */
        u32 dim = GX_BUFFER_DIM(TARGET_HEIGHT, TARGET_WIDTH);
        u32 *color = (u32 *)target->frameBuf.colorBuf;
        C3D_FrameSplit(GX_CMDLIST_FLUSH);
        GX_DisplayTransfer(color + (wide ? 0 : eye_offset(0)), dim,
                           (u32 *)gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL), dim, TRANSFER_FLAGS);
        if (eyes == 2) {
            u32 *right = (u32 *)gfxGetFramebuffer(GFX_TOP, GFX_RIGHT, NULL, NULL);
            GX_DisplayTransfer(color + eye_offset(1), dim, right, dim, TRANSFER_FLAGS);
        }
        present_eyes = eyes;
        present_wide = wide;
    }
    C3D_FrameEnd(heap_flush ? 0 : GX_CMDLIST_FLUSH);
    if (split_bytes) LightLock_Unlock(&queue_finish_lock);
    in_frame = 0;
    return final_list ? C3D_GetCmdBufUsage() : usage;
}

/* The console's clip space to the target's: the viewport (pixels = scale * clip + offset * w, depth in
 * 2^24ths), then the tilted orthographic projection over the target (halved with SOAL_PICA_HALF). */
static uint32_t projection_stamp;
static float projection_input[8];

/* `stretch`: the console's columns spread across that many times the width of its 4:3 picture, about the middle. */
static void set_projection(float sx, float sy, float ox, float oy, float sz, float oz, float stretch)
{
    const float input[8] = {sx, sy, ox, oy, sz, oz, stretch, (float)wide};
    const float kx = PIXEL_X * stretch, cx = (float)TARGET_WIDTH * 0.5f - 320.0f * kx; /* target x = kx x + cx */
    C3D_Mtx m;
    int i;

    if (grouped && projection_flip == picture_flip &&
        !memcmp(projection_input, input, sizeof input)) return;
    projection_flip = picture_flip;
    memcpy(projection_input, input, sizeof input);
    Mtx_Zeros(&m);
    for (i = 0; i < 2; i++) {
        const C3D_FVec *row = &tilt.r[i];
        m.r[i].x = row->x * sx * kx;
        m.r[i].y = row->y * sy * PIXEL_Y;
        m.r[i].w = row->x * (ox * kx + cx) + row->y * oy * PIXEL_Y + row->w;
    }
    /* The PICA keeps 0 >= z >= -w and takes depth = -z / w (C3D_DepthMap below), from 24-bit floats (16 bits of
     * fraction): only depths near 0 keep the console's precision.
     * For 1 - Z (the sky map's field), subtract w in the matrix so the viewport offset cancels before conversion to
     * float24. The shader recovers the original z for fog only.
     * For Z, the positions carry z + w, not the console's clip z (put_in; set_final_projection's rows likewise): a
     * layer near the near plane has a clip z near -w, which as a 24-bit float lost all but 2^-17 of it, 128 of the
     * console's depth units. The battle HUD's sprites lie that near and some 17 units apart: the PICA drew them at one
     * depth, the last drawn on top (the command ring over the weapon's colour selector). Its own z + w keeps them. */
    m.r[2].z = reverse_z ? sz / DEPTH_UNITS : -sz / DEPTH_UNITS;
    m.r[2].w = reverse_z ? oz / DEPTH_UNITS - 1.0f : (sz - oz) / DEPTH_UNITS;
    m.r[3].w = 1.0f;
    if (grouped && projection_stamp && !memcmp(&projection, &m, sizeof m)) return;
    change_state();
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, projection_at, &m);
    projection_stamp++;
    projection = m;
}

/* Stereo: the eye's place in the target (in 32-bit words from its start) and its viewport and scissor there. The PICA's
 * y goes up from the end of the buffer's memory: the left eye (viewport y 0 to 400) is its second half (seen in the
 * console's shots: with the halves the other way round, the eyes' pictures were swapped). */
static u32 eye_offset(int e)
{
    return (u32)(1 - e) * TARGET_HEIGHT * TARGET_WIDTH;
}

static void eye_view(int e)
{
    u32 y = (u32)e * TARGET_WIDTH;
    C3D_SetViewport(0, y, TARGET_HEIGHT, TARGET_WIDTH);
    C3D_SetScissor(GPU_SCISSOR_NORMAL, 0, y + picture_side, TARGET_HEIGHT, y + TARGET_WIDTH - picture_side);
}

/* Before a draw while the slider is up: the GPU's viewport, scissor and the shader's `eye` set for eye e (-1: no
 * shift), written straight into the command list where they change; citro3d's record of the uniform kept the same, and its
 * viewport and scissor (the left eye's, set at the frame's start) never sent again within the frame. The console's
 * clip x moves by k (1 - D / w): in the PICA's clip space k times column 0 of `projection` times (w - D). */
/* Stereo: the projection type (GXSetProjection's, 1 orthographic) of the vertices in the batch being made. A batch is
 * drawn when the next draw's state comes, after the registers already hold that draw's projection: with the type read
 * from them, the last batch before an orthographic draw went unshifted in both eyes. In the attract demo's intro
 * (retraces 6750 to 8100) that was the right half of the sky, whose left half moved: a dark strip as wide as the
 * shift opened at the middle column in the left eye. So a batch keeps its own type, and ends when the type changes. */
static int batch_type = -1;

static void batch_type_now(void)
{
    int type = (int)(gfx.xf_register[0x26] & 1);
    if (type == batch_type) return;
    gfx_gl_flush();
    batch_type = type;
}

static void eye_go(int e)
{
    static uint32_t stamp;
    static int type = -1, flat = -1;
    static float pixels = -1.0f, shift[2][2];
    int now_type = batch_type >= 0 ? batch_type : (int)(gfx.xf_register[0x26] & 1);
    C3D_FVec *held = &C3D_FVUnif[GPU_VERTEX_SHADER][eye_at];
    float x = 0.0f, y = 0.0f;

    if (e >= 0) {
        if (stamp != projection_stamp || type != now_type || flat != eye_flat || pixels != eye_pixels) {
            float k = 0.0f;
            int i, r;
            stamp = projection_stamp, type = now_type, flat = eye_flat, pixels = eye_pixels;
            /* a pixel of the target is 1 / (sx * PIXEL_X) of the console's clip x at w = 1 */
            if (!type && !flat && projection_input[0] != 0.0f) {
                k = eye_pixels / (fabsf(projection_input[0]) * PIXEL_X);
            }
            for (i = 0; i < 2; i++) {
                for (r = 0; r < 2; r++) shift[i][r] = (i ? k : -k) * projection.r[r].x; /* rows 2 and 3 have no x */
            }
        }
        x = shift[e][0], y = shift[e][1];
        if (eye_probe == 4) x = y = 0.0f;
        if (eye_probe == 7 || eye_probe == 8) x = -x, y = -y;
        if (eye_probe == 8) { /* the right eye moved by its viewport, not in the shader */
            static int logged;
            int vx = e ? (int)lroundf(x * TARGET_HEIGHT * 0.5f) : 0, vy = e ? (int)lroundf(y * TARGET_WIDTH * 0.5f) : 0;
            u32 at = ((u32)(e * TARGET_WIDTH + vy) & 0x3FF) << 16 | ((u32)vx & 0x3FF);
            if (e && !logged && (vx || vy)) logged = 1, port_log("stereo probe 8: viewport moved by %d, %d", vx, vy);
            if (e) x = y = 0.0f;
            if (at != probe_viewport) probe_viewport = at, GPUCMD_AddWrite(GPUREG_VIEWPORT_XY, at), gpu_eye = -2;
        }
        if (gpu_eye != e || gpu_side != scissor_side) {
            u32 top = (u32)e * TARGET_WIDTH;
            u32 scissor[3] = {GPU_SCISSOR_NORMAL, (top + (u32)scissor_side) << 16,
                              (top + TARGET_WIDTH - (u32)scissor_side - 1) << 16 | (TARGET_HEIGHT - 1)};
            if (eye_probe != 8) GPUCMD_AddWrite(GPUREG_VIEWPORT_XY, top << 16);
            GPUCMD_AddIncrementalWrites(GPUREG_SCISSORTEST_MODE, scissor, 3);
            gpu_eye = e;
            gpu_side = scissor_side;
        }
    }
    float out = eye_probe == 5 ? 1e30f : stereo_out;
    float depth = eye_probe == 6 ? 0.0f : stereo_depth;
    if (held->x != x || held->y != y || held->z != -depth || held->w != -out) {
        held->x = x, held->y = y, held->z = -depth, held->w = -out;
        C3D_FVUnifDirty[GPU_VERTEX_SHADER][eye_at] = false;
        GPUCMD_AddWrite(GPUREG_VSH_FLOATUNIFORM_CONFIG, 0x80000000u | (u32)eye_at);
        GPUCMD_AddWrites(GPUREG_VSH_FLOATUNIFORM_DATA, (u32 *)held, 4);
    }
}

/* -- textures ---------------------------------------------------------------------------------------- */

static unsigned power_of_two(unsigned size)
{
    unsigned p = 8;
    while (p < size) p <<= 1;
    return p;
}

/* The slot drawn with longest ago, among those no draw of the frame being made uses (the GPU is done with
 * the earlier frames), holding a texture in linear memory if `ready`; -1 when there is none. */
static int oldest_texture(int ready)
{
    int i, oldest = -1;

    for (i = 0; i < texture_count; i++) {
        const PicaTexture *p = &textures[i];
        if (p->frame == frames || (ready && (!p->ready || in_vram(p->tex.data)))) continue;
        if (oldest < 0 || p->frame < textures[oldest].frame) oldest = i;
    }
    return oldest;
}

/* Texture uploads and what caused them, logged every TEXTURE_LOG_FRAMES frames that upload many
 * (texture_log): uploads of a slot given to a new texture (fresh), of one whose texture was freed for memory
 * (lost) or whose source changed (changed); slots taken from another texture (evicted) or freed for memory
 * (freed), hot when that one was drawn with in the last two frames; and the textures uploaded most. */
#define TEXTURE_LOG_FRAMES 120
#define TEXTURE_SEEN 8
static struct {
    uint32_t uploads, fresh, lost, changed, kilobytes, evicted, evicted_hot, freed, freed_hot, retired;
    GfxTextureCounts cache; /* gfx_tex.c's, at the window's start */
    struct {
        uint32_t address, count;
        uint16_t width, height;
        uint8_t format, reason;
    } seen[TEXTURE_SEEN];
    uint32_t others;
} texture_counts;

static unsigned texel_bits(GPU_TEXCOLOR format);
static uint32_t texture_bytes(const C3D_Tex *tex);
static int texture_make(C3D_Tex *tex, unsigned width, unsigned height, GPU_TEXCOLOR format, unsigned levels, bool vram);

static void note_upload(const GfxTexture *t, const PicaTexture *p, int reason)
{
    int k;

    texture_counts.uploads++;
    if (reason == 0) texture_counts.fresh++;
    else if (reason == 1) texture_counts.lost++;
    else texture_counts.changed++;
    texture_counts.kilobytes += texture_bytes(&p->tex) / 1024;
    for (k = 0; k < TEXTURE_SEEN; k++) {
        if (!texture_counts.seen[k].count) {
            texture_counts.seen[k].address = t->address;
            texture_counts.seen[k].width = (uint16_t)t->width, texture_counts.seen[k].height = (uint16_t)t->height;
            texture_counts.seen[k].format = (uint8_t)t->format, texture_counts.seen[k].reason = (uint8_t)reason;
        }
        if (texture_counts.seen[k].address == t->address && texture_counts.seen[k].width == t->width &&
            texture_counts.seen[k].height == t->height && texture_counts.seen[k].format == t->format) {
            texture_counts.seen[k].count++;
            return;
        }
    }
    texture_counts.others++;
}

static void texture_log(void)
{
    char line[512];
    size_t used;
    int k;

    if (frames % TEXTURE_LOG_FRAMES) return;
    if (texture_counts.uploads >= TEXTURE_LOG_FRAMES / 2) {
        const GfxTextureCounts *now = &gfx_texture_counts, *then = &texture_counts.cache;
        used = (size_t)snprintf(line, sizeof line, "PICA: frames %lu-%lu: %lu uploads (%lu KB): fresh %lu, lost %lu, "
                                "changed %lu; slots evicted %lu (hot %lu), freed %lu (hot %lu), retired %lu; cache: made %lu, "
                                "evicted %lu (hot %lu), changed %lu (indexed %lu); most:",
                                (unsigned long)(frames - TEXTURE_LOG_FRAMES + 1), (unsigned long)frames,
                                (unsigned long)texture_counts.uploads, (unsigned long)texture_counts.kilobytes,
                                (unsigned long)texture_counts.fresh, (unsigned long)texture_counts.lost,
                                (unsigned long)texture_counts.changed, (unsigned long)texture_counts.evicted,
                                (unsigned long)texture_counts.evicted_hot, (unsigned long)texture_counts.freed,
                                (unsigned long)texture_counts.freed_hot, (unsigned long)texture_counts.retired,
                                (unsigned long)(now->created - then->created), (unsigned long)(now->evicted - then->evicted),
                                (unsigned long)(now->evicted_hot - then->evicted_hot),
                                (unsigned long)(now->changed - then->changed),
                                (unsigned long)(now->changed_indexed - then->changed_indexed));
        for (k = 0; k < TEXTURE_SEEN && texture_counts.seen[k].count && used < sizeof line; k++) {
            used += (size_t)snprintf(line + used, sizeof line - used, " %08lX %ux%u f%X r%u x%lu",
                                     (unsigned long)texture_counts.seen[k].address, texture_counts.seen[k].width,
                                     texture_counts.seen[k].height, texture_counts.seen[k].format,
                                     texture_counts.seen[k].reason, (unsigned long)texture_counts.seen[k].count);
        }
        if (used < sizeof line) snprintf(line + used, sizeof line - used, "; others %lu", (unsigned long)texture_counts.others);
        port_log("%s", line);
    }
    memset(&texture_counts, 0, sizeof texture_counts);
    texture_counts.cache = gfx_texture_counts;
}

/* Frees the texture drawn with longest ago, for memory; 0 when none can go. One at a time: freeing every
 * texture the frame did not use, as before, made the next frames upload again those they still used. */
static int free_oldest_texture(void)
{
    int i = oldest_texture(1);

    if (i < 0) return 0;
    texture_counts.freed++;
    if (textures[i].frame + 2 > frames) texture_counts.freed_hot++;
    C3D_TexDelete(&textures[i].tex);
    textures[i].ready = 0;
    return 1;
}

/* Whether a copy into VRAM can still go in this frame's queue: a full queue stops the program (gxCmdQueueAdd calls
 * svcBreak). Room is kept for the splits still to come, the final list and the display transfer. */
static int vram_copy_room(void)
{
    return in_frame && vram_copies < VRAM_COPIES &&
           c3d_queue->numEntries + 1u + (MAX_FRAME_SPLITS - splits) + 3u + (unsigned)big <= c3d_queue->maxEntries;
}

/* Gives up the VRAM texture drawn longest ago, not in the last VRAM_IDLE_FRAMES; 0 when there is none. */
static int vram_give_up_oldest(void)
{
    int i, oldest = -1;

    for (i = 0; i < texture_count; i++) {
        const PicaTexture *p = &textures[i];
        if (!p->ready || !in_vram(p->tex.data) || p->frame + VRAM_IDLE_FRAMES > frames) continue;
        if (oldest < 0 || p->frame < textures[oldest].frame) oldest = i;
    }
    if (oldest < 0) return 0;
    vram_stats.given_up++;
    C3D_TexDelete(&textures[oldest].tex);
    textures[oldest].ready = 0;
    return 1;
}

/* A texture in linear memory, drawn in the last frame and now again, copied by the GPU into VRAM; its linear storage
 * freed when the frame is done (the copy reads it; no draw of this frame used it yet). */
static void vram_move(PicaTexture *p)
{
    C3D_Tex moved;
    RetiredTexture *old;
    int made = texture_make(&moved, p->width, p->height, p->tex.fmt, p->levels, true), tries;

    for (tries = 0; !made && tries < 2 && vram_give_up_oldest(); tries++) {
        made = texture_make(&moved, p->width, p->height, p->tex.fmt, p->levels, true);
    }
    if (!made) {
        vram_full_frame = frames;
        return;
    }
    old = malloc(sizeof *old);
    if (!old) {
        C3D_TexDelete(&moved);
        return;
    }
    GX_TextureCopy((u32 *)p->tex.data, 0, (u32 *)moved.data, 0, texture_bytes(&p->tex), 8);
    vram_copies++;
    vram_stats.moved++;
    vram_stats.moved_kilobytes += texture_bytes(&p->tex) / 1024;
    old->tex = p->tex;
    old->next = retired_textures;
    retired_textures = old;
    p->tex = moved;
    p->upload = ++texture_upload; /* the units bind it again */
}

/* The screen's mode for the frame being ended: wide, 3D (stereo: an eye or two), or plain. Read at the frame's swap
 * (queue_finished, citro3d's), which for the last frame is done. */
static void screen_mode(void)
{
    static int set = -1;
    int mode = wide ? 2 : stereo;
    if (mode == set) return;
    set = mode;
    if (wide) gfxSetWide(true);
    else gfxSet3D(stereo != 0);
}

/* Gives up the VRAM texture drawn longest ago, however recently (between frames: the GPU idle); 0 when there is none. */
static int vram_give_up_any(void)
{
    int i, oldest = -1;

    for (i = 0; i < texture_count; i++) {
        const PicaTexture *p = &textures[i];
        if (!p->ready || !in_vram(p->tex.data)) continue;
        if (oldest < 0 || p->frame < textures[oldest].frame) oldest = i;
    }
    if (oldest < 0) return 0;
    vram_stats.given_up++;
    C3D_TexDelete(&textures[oldest].tex);
    textures[oldest].ready = 0;
    return 1;
}

static C3D_RenderTarget *target_make(int lines)
{
    C3D_RenderTarget *made;
    C3D_DEPTHTYPE depth;
    depth.__i = GPU_RB_DEPTH24_STENCIL8; /* as gfx_gl_start */
    while (!(made = C3D_RenderTargetCreate(TARGET_HEIGHT, lines, GPU_RB_RGBA8, depth)) && vram_give_up_any()) {}
    return made;
}

/* Without stereo, the target made again between frames (the GPU idle): 800 lines for the wide mode, else 400, the
 * textures in VRAM given up while it does not fit. 1 when made at that size; else the other again, 0. */
static int target_remake(int to_wide)
{
    int made = 1;

    C3D_RenderTargetDelete(target); /* citro3d waits for its queue and stops it: begin_frame runs it again */
    target = target_make(to_wide ? 800 : 400);
    if (!target) {
        made = 0;
        target = target_make(to_wide ? 400 : 800);
        if (!target) svcBreak(USERBREAK_PANIC); /* the size it had before no longer fits: cannot happen */
        to_wide = !to_wide;
    }
    if (!to_wide) C3D_RenderTargetSetOutput(target, GFX_TOP, GFX_LEFT, TRANSFER_FLAGS); /* citro3d shows it */
    return made;
}

/* Between frames: the mode the debug menu or the setting asks for (gfx_pica_wide). */
static void mode_begin(void)
{
    int now = wide_able && wide_wanted;

    if (now == wide) return;
    if (!stereo && !target_remake(now)) {
        port_log("PICA: frame %lu: no room in VRAM for the %d-pixel target: kept at %d", (unsigned long)frames,
                 now ? 800 : 400, now ? 400 : 800);
        wide_wanted = now = wide;
        if (now == wide) return;
    }
    wide = now;
    big = stereo || wide;
    make_tilt();
    gfx.state_changed = 1;
    port_log("PICA: frame %lu: the top screen %d pixels wide", (unsigned long)frames, wide ? 800 : 400);
}

/* A texture's storage: in VRAM when it fits and a copy can still go in this frame's queue, else in linear memory
 * (the textures drawn longest ago freed for it). */
/* A texture's storage with `levels` mipmap levels, in VRAM or linear memory. */
static int texture_make(C3D_Tex *tex, unsigned width, unsigned height, GPU_TEXCOLOR format, unsigned levels, bool vram)
{
    C3D_TexInitParams params = {.width = (u16)width, .height = (u16)height, .maxLevel = (u8)(levels - 1),
                                .format = format, .type = GPU_TEX_2D, .onVram = vram};
    return C3D_TexInitWithParams(tex, NULL, params);
}

/* Its bytes, the levels together. */
static uint32_t texture_bytes(const C3D_Tex *tex)
{
    return C3D_TexCalcTotalSize(tex->size, tex->maxLevel);
}

static int texture_init(C3D_Tex *tex, unsigned width, unsigned height, GPU_TEXCOLOR format, unsigned levels)
{
    int tries;

    if (vram_on < 0) vram_on = port_setting_number("SOAL_PICA_VRAM", 1) != 0;
    if (vram_on) {
        if (vram_copy_room()) {
            if (texture_make(tex, width, height, format, levels, true)) return 1;
            for (tries = 0; tries < 8 && vram_give_up_oldest(); tries++) {
                if (texture_make(tex, width, height, format, levels, true)) return 1;
            }
        } else {
            vram_stats.no_copy++;
        }
        vram_stats.linear++;
    }
    if (texture_make(tex, width, height, format, levels, false)) return 1;
    while (free_oldest_texture()) {
        if (texture_make(tex, width, height, format, levels, false)) return 1;
    }
    return 0;
}


/* The console's texture formats go to the PICA's own, converted straight from the game's tiles (no 32-bit
 * copy in between): I4 to LA4 and I8 to LA8 (the console reads intensity as both colour and alpha), IA4 to
 * LA4, IA8 to LA8, RGB565 as it is, RGB5A3 to RGBA5551 when every alpha is 0 or full and to RGBA4 otherwise,
 * RGBA8 as it is, the palette formats to their palette's format, CMPR to RGB565 (RGBA5551 when a block has
 * a transparent texel). A 16-bit texel holds its components from the high bits down in the order named.
 * This is a step for now: the textures are to be cooked once from the disc into data ready for the PICA. */
/* The game's bytes of a texture's first `levels` levels, one after the other in its memory as the console reads them;
 * NULL when they are not all in its memory. */
static uint32_t source_bytes(const GfxTexture *t, unsigned levels)
{
    uint32_t bytes = 0;
    unsigned l;
    for (l = 0; l < levels; l++) bytes += gfx_texture_bytes(t->width >> l, t->height >> l, t->format);
    return bytes;
}

static const uint8_t *texture_source(const GfxTexture *t, unsigned levels)
{
    return gfx_ram(t->address, source_bytes(t, levels));
}

static uint16_t rgb5a3_to(unsigned v, GPU_TEXCOLOR to)
{
    if (v & 0x8000) return to == GPU_RGBA5551 ? (uint16_t)((v & 0x7FFF) << 1 | 1)
                                              : (uint16_t)((v >> 11 & 15) << 12 | (v >> 6 & 15) << 8 | (v >> 1 & 15) << 4 | 15);
    if (to == GPU_RGBA5551) { /* alpha 0 or full here */
        unsigned r = v >> 8 & 15, g = v >> 4 & 15, b = v & 15;
        return (uint16_t)((r << 1 | r >> 3) << 11 | (g << 1 | g >> 3) << 6 | (b << 1 | b >> 3) << 1 | (v >> 14 & 1));
    }
    return (uint16_t)((v & 0xFFF) << 4 | (v >> 12 & 7) << 1 | (v >> 14 & 1));
}

/* 1 when an RGB5A3 texel has an alpha other than 0 or full. */
static int partial_alpha(unsigned v)
{
    return !(v & 0x8000) && (v >> 12 & 7) != 0 && (v >> 12 & 7) != 7;
}

static const uint8_t *palette_entry(const GfxTexture *t, unsigned index)
{
    return gfx.tlut + ((t->tlut_offset << 9) + index * 2) % GFX_TLUT_BYTES;
}

static unsigned palette_entries(const GfxTexture *t)
{
    return t->format == 8 ? 16 : t->format == 9 ? 256 : 16384;
}

static GPU_TEXCOLOR pica_format(const GfxTexture *t, const uint8_t *source, unsigned levels)
{
    uint32_t bytes = source_bytes(t, levels), i;
    unsigned k;

    switch (t->format) {
    case 0x0: case 0x2: return GPU_LA4;
    case 0x1: case 0x3: return GPU_LA8;
    case 0x4: return GPU_RGB565;
    case 0x5:
        for (i = 0; i < bytes; i += 2) {
            if (partial_alpha(be16(source + i))) return GPU_RGBA4;
        }
        return GPU_RGBA5551;
    case 0x6: return GPU_RGBA8;
    case 0x8: case 0x9: case 0xA:
        if (t->tlut_format == 0) return GPU_LA8;
        if (t->tlut_format == 1) return GPU_RGB565;
        for (k = 0; k < palette_entries(t); k++) {
            if (partial_alpha(be16(palette_entry(t, k)))) return GPU_RGBA4;
        }
        return GPU_RGBA5551;
    case 0xE:
        for (i = 0; i + 8 <= bytes; i += 8) {
            const uint8_t *b = source + i;
            if (be16(b) > be16(b + 2)) continue;
            for (k = 0; k < 16; k++) {
                if ((b[4 + k / 4] >> (6 - 2 * (k & 3)) & 3) == 3) return GPU_RGBA5551;
            }
        }
        return GPU_RGB565;
    default: return GPU_RGBA8;
    }
}

static unsigned texel_bits(GPU_TEXCOLOR format)
{
    return format == GPU_RGBA8 ? 32 : format == GPU_LA4 ? 8 : 16;
}

static uint16_t pack565(unsigned r, unsigned g, unsigned b, unsigned a, GPU_TEXCOLOR to)
{
    if (to == GPU_RGB565) return (uint16_t)((r * 31 + 127) / 255 << 11 | (g * 63 + 127) / 255 << 5 | (b * 31 + 127) / 255);
    return (uint16_t)((r * 31 + 127) / 255 << 11 | (g * 31 + 127) / 255 << 6 | (b * 31 + 127) / 255 << 1 | (a ? 1 : 0));
}

/* A CMPR block's four colours in the PICA's format (the last transparent when the first two are in rising order). */
static void cmpr_colors(const uint8_t *q, GPU_TEXCOLOR to, uint16_t colors[4])
{
    unsigned c0 = be16(q), c1 = be16(q + 2), rgb[4][3], c, k;

    for (c = 0; c < 2; c++) {
        unsigned v = c ? c1 : c0, r = v >> 11 & 31, g = v >> 5 & 63, b = v & 31;
        rgb[c][0] = r << 3 | r >> 2, rgb[c][1] = g << 2 | g >> 4, rgb[c][2] = b << 3 | b >> 2;
    }
    for (k = 0; k < 3; k++) {
        unsigned a = rgb[0][k], b = rgb[1][k];
        rgb[2][k] = c0 > c1 ? (a * 5 + b * 3) >> 3 : (a + b) >> 1;
        rgb[3][k] = c0 > c1 ? (b * 5 + a * 3) >> 3 : rgb[2][k];
    }
    for (c = 0; c < 4; c++) colors[c] = pack565(rgb[c][0], rgb[c][1], rgb[c][2], 1, to);
    if (c0 <= c1 && to == GPU_RGBA5551) colors[3] = (uint16_t)(colors[3] & ~1u);
}

/* The texture into the PICA's layout: 8x8 tiles in Z order; its rows from the top down (texture_flip 1) or
 * from the bottom up (0, as citro2d is read); the coordinates count rows from the bottom (put()). Padding to
 * a power of two stays transparent black. Which is right is not settled: on the user's New 3DS (2026-12-03)
 * the opening's lines of text appeared from the bottom up and the 3D scenes upside down with the picture
 * turned and these rows bottom up, so the first guess is the picture as citro3d's examples make it and these
 * rows top down. SOAL_PICA_TEXFLIP turns the rows (1) or the columns (2) round from that. */
static int texture_flip;

/* One level of a texture converted the general way: each of the game's tiles decoded into `tile`, then its texels put
 * one by one in their places among the PICA's 8x8 tiles. Returns where the next level's bytes start. */
static const uint8_t *convert_level(const GfxTexture *t, const uint8_t *source, unsigned w, unsigned h,
                                    unsigned level_width, unsigned level_height, GPU_TEXCOLOR to, const uint16_t *palette,
                                    uint8_t *level_out)
{
    unsigned bits = texel_bits(to), tw, th, bytes, tx, ty, x, y, i, n, tiles_across = level_width >> 3;
    uint32_t tile[64];

    gfx_texture_tile(t->format, &tw, &th, &bytes);
    n = tw * th;
    for (ty = 0; ty < h; ty += th) {
        for (tx = 0; tx < w; tx += tw, source += bytes) {
            const uint8_t *q = source;
            switch (t->format) {
            case 0x0:
                for (i = 0; i < n; i++) {
                    unsigned v = q[i / 2] >> (i & 1 ? 0 : 4) & 15;
                    tile[i] = v << 4 | v;
                }
                break;
            case 0x1: for (i = 0; i < n; i++) tile[i] = (uint32_t)q[i] << 8 | q[i]; break;
            case 0x2: for (i = 0; i < n; i++) tile[i] = (uint32_t)(q[i] & 15) << 4 | q[i] >> 4; break;
            case 0x3: for (i = 0; i < n; i++) tile[i] = (uint32_t)q[2 * i + 1] << 8 | q[2 * i]; break;
            case 0x4: for (i = 0; i < n; i++) tile[i] = be16(q + 2 * i); break;
            case 0x5: for (i = 0; i < n; i++) tile[i] = rgb5a3_to(be16(q + 2 * i), to); break;
            case 0x6:
                for (i = 0; i < n; i++) {
                    tile[i] = (uint32_t)q[2 * i + 1] << 24 | (uint32_t)q[32 + 2 * i] << 16 |
                              (uint32_t)q[33 + 2 * i] << 8 | q[2 * i];
                }
                break;
            case 0x8: for (i = 0; i < n; i++) tile[i] = palette[q[i / 2] >> (i & 1 ? 0 : 4) & 15]; break;
            case 0x9: for (i = 0; i < n; i++) tile[i] = palette[q[i]]; break;
            case 0xA: for (i = 0; i < n; i++) tile[i] = palette[be16(q + 2 * i) & 0x3FFF]; break;
            case 0xE: { /* four 4x4 blocks of two colours and sixteen 2-bit choices */
                unsigned block, k;
                for (block = 0; block < 4; block++, q += 8) {
                    unsigned bx = (block & 1) * 4, by = (block >> 1) * 4;
                    uint16_t colors[4];
                    cmpr_colors(q, to, colors);
                    for (k = 0; k < 16; k++) {
                        tile[(by + k / 4) * 8 + bx + (k & 3)] = colors[q[4 + k / 4] >> (6 - 2 * (k & 3)) & 3];
                    }
                }
                break;
            }
            default: for (i = 0; i < n; i++) tile[i] = 0xFF00FFFF; break;
            }
            for (y = 0; y < th && ty + y < h; y++) {
                unsigned row = texture_flip & 1 ? ty + y : level_height - 1 - (ty + y);
                size_t row_base = (size_t)(row >> 3) * tiles_across * 64;
                const uint8_t *order = &morton[(row & 7) * 8];
                for (x = 0; x < tw && tx + x < w; x++) {
                    unsigned column = texture_flip & 2 ? level_width - 1 - (tx + x) : tx + x;
                    size_t at = row_base + (column >> 3) * 64 + order[column & 7];
                    uint32_t v = tile[y * tw + x];
                    if (bits == 32) ((uint32_t *)level_out)[at] = v;
                    else if (bits == 16) ((uint16_t *)level_out)[at] = (uint16_t)v;
                    else level_out[at] = (uint8_t)v;
                }
            }
        }
    }
    return source;
}

/* CMPR to a 16-bit format when the level is made of whole 8x8 tiles, as the game's textures are: the console's tile
 * and the PICA's cover the same texels, so each block's texels go straight to their places in the PICA's tile
 * (cmpr_place, made for the rows' and columns' turns) with no tile in between. About ten instructions a texel against
 * some forty: the scenes' first frames convert a hundred and more textures at once, and the game's thread waited for
 * that (2026-12-08: up to 250 ms at a scene change of the attract demo). `SOAL_PICA_CMPR_CHECK=1` converts each such
 * level the general way too and compares (a testing aid, logged every 600 frames). */
static uint8_t cmpr_place[4][16]; /* by block of the console's tile and texel of the block: the texel in the PICA's */
static int cmpr_check = -1;
static uint32_t cmpr_levels, cmpr_checked, cmpr_differ;

static void cmpr_places(void)
{
    unsigned block, k;
    for (block = 0; block < 4; block++) {
        for (k = 0; k < 16; k++) {
            unsigned x = (block & 1) * 4 + (k & 3), y = (block >> 1) * 4 + k / 4;
            unsigned row = texture_flip & 1 ? y : 7 - y, column = texture_flip & 2 ? 7 - x : x;
            cmpr_place[block][k] = morton[row * 8 + column];
        }
    }
}

static const uint8_t *cmpr_level(const uint8_t *source, unsigned w, unsigned h, unsigned level_width,
                                 unsigned level_height, GPU_TEXCOLOR to, uint16_t *out)
{
    unsigned tiles_across = level_width >> 3, tiles_down = level_height >> 3, tx, ty, block, k;

    for (ty = 0; ty < h >> 3; ty++) {
        unsigned row_tile = texture_flip & 1 ? ty : tiles_down - 1 - ty;
        for (tx = 0; tx < w >> 3; tx++) {
            unsigned column_tile = texture_flip & 2 ? tiles_across - 1 - tx : tx;
            uint16_t *tile = out + ((size_t)row_tile * tiles_across + column_tile) * 64;
            for (block = 0; block < 4; block++, source += 8) {
                const uint8_t *place = cmpr_place[block];
                uint32_t choices = be32(source + 4);
                uint16_t colors[4];
                cmpr_colors(source, to, colors);
                for (k = 0; k < 16; k++) tile[place[k]] = colors[choices >> (30 - 2 * k) & 3];
            }
        }
    }
    return source;
}

/* 0 when the texture is not in the game's memory. */
static int upload(GfxTexture *t, PicaTexture *p)
{
    uint8_t *out = p->tex.data;
    const uint8_t *source = texture_source(t, p->levels);
    GPU_TEXCOLOR to = p->tex.fmt;
    unsigned i, level;
    uint32_t size = texture_bytes(&p->tex);
    static uint16_t palette[16384];
    Staging *staging = NULL;

    if (!source) return 0;
    if (in_vram(out)) { /* converted into linear memory, copied by the GPU (texture_init) */
        void *data;
        while (!(data = linearAlloc(size)) && free_oldest_texture()) {}
        staging = data ? malloc(sizeof *staging) : NULL;
        if (!staging) {
            if (data) linearFree(data);
            return 0;
        }
        staging->data = out = data;
    }
    /* padding (one level: mipmaps need powers of two) */
    if (t->width != p->width || t->height != p->height) memset(out, 0, size);
    if (t->format >= 8 && t->format <= 10) {
        for (i = 0; i < palette_entries(t); i++) {
            unsigned v = be16(palette_entry(t, i));
            palette[i] = t->tlut_format == 0 ? (uint16_t)((v & 0xFF) << 8 | v >> 8)
                       : t->tlut_format == 1 ? (uint16_t)v : rgb5a3_to(v, to);
        }
    }
    if (cmpr_check < 0) cmpr_check = port_setting_number("SOAL_PICA_CMPR_CHECK", 0) != 0;
    /* Each level after the one before, in the game's memory as in the PICA's (C3D_TexGetImagePtr). */
    for (level = 0; level < p->levels; level++) {
        unsigned level_width = p->width >> level, level_height = p->height >> level;
        uint8_t *level_out = C3D_TexGetImagePtr(&p->tex, out, (int)level, NULL);
        const uint8_t *next;
        unsigned w = t->width >> level, h = t->height >> level;
        if (t->format == 0xE && texel_bits(to) == 16 && w >= 8 && h >= 8 && !(w & 7) && !(h & 7)) {
            next = cmpr_level(source, w, h, level_width, level_height, to, (uint16_t *)level_out);
            cmpr_levels++;
            if (cmpr_check) {
                uint32_t level_bytes = level_width * level_height * 2;
                uint8_t *other = calloc(1, level_bytes);
                if (other) { /* the padding: zeros in both (upload's memset, calloc) */
                    convert_level(t, source, w, h, level_width, level_height, to, palette, other);
                    cmpr_checked++;
                    if (memcmp(other, level_out, level_bytes)) {
                        if (cmpr_differ++ < 10) {
                            port_log("PICA: CMPR %08X %ux%u level %u converted otherwise by the direct way",
                                     t->address, t->width, t->height, level);
                        }
                    }
                    free(other);
                }
            }
        } else {
            next = convert_level(t, source, w, h, level_width, level_height, to, palette, level_out);
        }
        source = next;
    }
    GSPGPU_FlushDataCache(out, size);
    if (staging) {
        /* A raw texture copy, as citro3d's C3D_SyncTextureCopy (a DMA request stopped the queue: the program hung
         * at its first frame). */
        GX_TextureCopy((u32 *)out, 0, (u32 *)p->tex.data, 0, size, 8);
        staging->next = staging_list;
        staging_list = staging;
        vram_copies++;
        vram_stats.uploads++;
        vram_stats.kilobytes += size / 1024;
    }
    return 1;
}

/* The largest block linear memory can give now, in bytes, to 64 KB (a measuring aid for the log). */
static uint32_t largest_linear(void)
{
    uint32_t low = 0, high = linearSpaceFree() / 65536 + 1;
    while (low + 1 < high) {
        uint32_t mid = (low + high) / 2;
        void *block = linearAlloc((size_t)mid * 65536);
        if (block) linearFree(block), low = mid;
        else high = mid;
    }
    return low * 65536;
}

/* A texture a draw wants that the PICA cannot have: the draw samples white in its place (as the console does with no
 * texture), so a model shows lit but blank. Logged, at most 40 times a run and once a texture a second. */
static PicaTexture *texture_failed(const GfxTexture *t, const char *why)
{
    static unsigned logged;
    static uint32_t last_address, last_frame;
    if (logged < 40 && (t->address != last_address || frames > last_frame + 60)) {
        logged++;
        last_address = t->address, last_frame = frames;
        port_log("PICA: frame %lu (retrace %lu): texture %08lX %ux%u format %u not drawn (white): %s; linear %lu KB free "
                 "(largest block %lu KB), %d textures held",
                 (unsigned long)frames, (unsigned long)gfx_frame_made_at(), (unsigned long)t->address,
                 (unsigned)t->width, (unsigned)t->height, (unsigned)t->format, why,
                 (unsigned long)linearSpaceFree() / 1024, (unsigned long)largest_linear() / 1024, texture_count);
    }
    return NULL;
}

/* SOAL_TEX_PROBE=ADDRESS (hex, a measuring aid): the PICA's storage of the texture there, logged at its uploads and
 * every 60 frames: where it is and a sum of its bytes (linear memory only: the CPU cannot read VRAM). */
static void texture_probe(const GfxTexture *t, const PicaTexture *p, const char *what)
{
    static long probe = -1;
    uint32_t sum = 0, i, size;
    if (probe < 0) probe = strtol(port_setting("SOAL_TEX_PROBE", "0"), NULL, 16);
    if (!probe || t->address != (uint32_t)probe) return;
    size = p->ready ? texture_bytes(&p->tex) : 0;
    {   /* its storage and the game's bytes written once to the SD card */
        static int dumped;
        const uint8_t *source = texture_source(t, 1);
        FILE *f;
        if (!dumped && what[0] == 'd' && p->ready && !in_vram(p->tex.data) && source) {
            dumped = 1;
            if ((f = fopen("sdmc:/3ds/soal/probe-pica.bin", "wb"))) fwrite(p->tex.data, 1, size, f), fclose(f);
            if ((f = fopen("sdmc:/3ds/soal/probe-source.bin", "wb")))
                fwrite(source, 1, source_bytes(t, 1), f), fclose(f);
            port_log("PICA probe: written, %ux%u format %d, param %08lX, lod %08lX, levels %u-%u", (unsigned)p->tex.width,
                     (unsigned)p->tex.height, (int)p->tex.fmt, (unsigned long)p->tex.param,
                     (unsigned long)p->tex.lodParam, (unsigned)p->tex.minLevel, (unsigned)p->tex.maxLevel);
        }
    }
    if (what[0] == 'd' && frames % 60) return;
    if (p->ready && !in_vram(p->tex.data)) {
        for (i = 0; i + 4 <= size; i += 4) sum = sum * 31 + *(const uint32_t *)((const uint8_t *)p->tex.data + i);
    }
    port_log("PICA probe: frame %lu %s: %08lX version %lu/%lu, slot %d, storage %p (%s) %u bytes, format %d, levels %u, "
             "sum %08lX", (unsigned long)frames, what, (unsigned long)t->address, (unsigned long)p->version,
             (unsigned long)t->version, (int)(p - textures), p->tex.data, in_vram(p->tex.data) ? "VRAM" : "linear",
             (unsigned)size, (int)p->tex.fmt, (unsigned)p->levels, (unsigned long)sum);
}

static PicaTexture *texture_for(GfxTexture *t, unsigned levels)
{
    PicaTexture *p = NULL;
    unsigned width, height;
    int i, reason = 2; /* why an upload is made: note_upload */
    const uint8_t *source;
    GPU_TEXCOLOR format;

    if (t->gl_name && t->gl_name <= (uint32_t)texture_count && textures[t->gl_name - 1].owner == t) {
        p = &textures[t->gl_name - 1];
    } else {
        /* gfx_tex.c cleared its entry for another texture, or this one is new */
        for (i = 0; i < texture_count; i++) {
            if (textures[i].owner == t) break;
        }
        if (i == texture_count) {
            if (texture_count < TEXTURE_LIMIT) {
                texture_count++;
            } else { /* the table is full: the slot drawn with longest ago */
                i = oldest_texture(0);
                if (i < 0) return texture_failed(t, "the table full of this frame's textures");
                texture_counts.evicted++;
                if (textures[i].frame + 2 > frames) texture_counts.evicted_hot++;
                if (textures[i].ready) C3D_TexDelete(&textures[i].tex);
                textures[i].ready = 0;
            }
        }
        p = &textures[i];
        p->owner = t; /* the slot may be gfx_tex.c's old one, refilled with another texture: upload again */
        p->version = ~t->version;
        t->gl_name = (uint32_t)i + 1;
        reason = 0;
    }
    if (reason && !p->ready) reason = 1;
    if (p->ready && p->levels > levels) levels = p->levels; /* the storage it has is used again */
    if (p->ready && p->version == t->version && p->levels == levels) {
        if (vram_on > 0 && p->frame + 1 == frames && vram_full_frame != frames && !in_vram(p->tex.data) &&
            vram_copy_room()) {
            vram_move(p);
        }
        texture_probe(t, p, "drawn");
        p->frame = frames;
        return p;
    }
    width = power_of_two(t->width), height = power_of_two(t->height);
    if (width > 1024 || height > 1024) {
        too_big++;
        return texture_failed(t, "too large");
    }
    gfx_texture_replace_again(t); /* the bytes about to be read may be the game's again */
    source = texture_source(t, levels);
    if (!source && levels > 1) source = texture_source(t, levels = 1); /* levels past the game's memory */
    if (!source) return texture_failed(t, "not in the console's memory");
    port_time_push(PORT_TIME_TEXTURE);
    format = pica_format(t, source, levels);
    port_time_pop();
    if (p->ready && p->frame == frames && (p->width != width || p->height != height || p->tex.fmt != format ||
                                           p->version != t->version || p->levels != levels)) {
        RetiredTexture *old = malloc(sizeof *old);
        if (!old) {
            no_memory++;
            return texture_failed(t, "no heap for the old storage");
        }
        /* Earlier draws still hold this address, even when the new decoding fits in the old storage. */
        old->tex = p->tex;
        old->next = retired_textures;
        retired_textures = old;
        texture_counts.retired++;
        p->ready = 0;
        p->frame = frames - 1;
    }
    /* A texture in VRAM is written again through a copy, which may no longer fit in this frame's queue: it then goes
     * to linear memory (no draw of the frame uses the old storage: those that did retired it above). */
    if (!p->ready || p->width != width || p->height != height || p->tex.fmt != format || p->levels != levels ||
        (in_vram(p->tex.data) && !vram_copy_room())) {
        if (p->ready) C3D_TexDelete(&p->tex);
        p->ready = texture_init(&p->tex, width, height, format, levels);
        if (!p->ready) return texture_failed(t, "no linear memory or VRAM for it");
        p->width = (uint16_t)width, p->height = (uint16_t)height, p->levels = (uint8_t)levels;
        p->version = ~t->version;
    }
    if (p->version != t->version) {
        int done;
        port_time_push(PORT_TIME_TEXTURE);
        done = upload(t, p);
        port_time_pop();
        if (done) note_upload(t, p, reason);
        if (!done) {
            no_memory++;
            return texture_failed(t, "the upload failed");
        }
        p->version = t->version;
        p->upload = ++texture_upload;
        texture_probe(t, p, "uploaded");
    }
    p->frame = frames;
    return p;
}

/* Texture swap tables (GXSetTevSwapModeTable): a stage may read its texture's channels in another order, which the
 * PICA's units cannot (the sky map's clouds: one texture sampled twice and added, the second time as blue, red, red
 * and green; without it the clouds and the sea came out cyan). A texture read in such an order is drawn from a variant
 * of its own: its first level decoded from the game's memory (gfx_texture_region), the channels moved, as RGBA8 in
 * linear memory. Kept by texture, decoding and order, SWAP_LIMIT of them; for room the one drawn with longest ago that
 * the frame being made does not use is given up. SOAL_PICA_SWAPS=0 reads every texture in its own order. */
#define SWAP_LIMIT 16
#define SWAP_IDENTITY 0xE4u /* 0, 1, 2, 3 in two bits each from the low end: red, green, blue, alpha */
typedef struct SwapTexture {
    PicaTexture p;
    uint32_t address;
    unsigned order, format, width, height;
} SwapTexture;
static SwapTexture swap_textures[SWAP_LIMIT];
static int swaps_on = -1;
static struct { uint32_t made, failed, drawn; } swap_stats;

/* The order a stage reads its texture's channels in, as far as it reads them: SWAP_IDENTITY for the texture as it is. */
static unsigned stage_order(const GfxStage *stage)
{
    unsigned order = SWAP_IDENTITY, k;
    int colour = 0, alpha = 0;

    if (swaps_on <= 0) return order;
    for (k = 0; k < 4; k++) {
        if (stage->color_in[k] == 8) colour = 1;
        if (stage->color_in[k] == 9 || stage->alpha_in[k] == 4) alpha = 1;
    }
    if (colour) order = (order & 0xC0u) | stage->tex_swap[0] | stage->tex_swap[1] << 2 | stage->tex_swap[2] << 4;
    if (alpha) order = (order & 0x3Fu) | (unsigned)stage->tex_swap[3] << 6;
    return order;
}

static PicaTexture *swapped_texture(GfxTexture *t, unsigned order)
{
    SwapTexture *s = NULL;
    unsigned width = power_of_two(t->width), height = power_of_two(t->height), x, y, k, tiles_across = width >> 3;
    uint32_t *pixels, *out;
    int i;

    for (i = 0; i < SWAP_LIMIT; i++) {
        SwapTexture *e = &swap_textures[i];
        if (e->p.ready && e->p.owner == t && e->p.version == t->version && e->order == order &&
            e->address == t->address && e->format == t->format && e->width == t->width && e->height == t->height) {
            e->p.frame = frames;
            swap_stats.drawn++;
            return &e->p;
        }
        if (!e->p.ready) {
            if (!s || s->p.ready) s = e;
        } else if (e->p.frame < frames && (!s || (s->p.ready && e->p.frame < s->p.frame))) {
            s = e;
        }
    }
    if (!s || width > 1024 || height > 1024) {
        swap_stats.failed++;
        return NULL;
    }
    pixels = malloc((size_t)t->width * t->height * sizeof *pixels);
    if (!pixels || !gfx_texture_region(t, 0, 0, t->width, t->height, pixels)) {
        free(pixels);
        swap_stats.failed++;
        return NULL;
    }
    if (s->p.ready) C3D_TexDelete(&s->p.tex);
    s->p.ready = 0;
    while (!C3D_TexInit(&s->p.tex, (u16)width, (u16)height, GPU_RGBA8)) {
        if (!free_oldest_texture()) {
            free(pixels);
            swap_stats.failed++;
            return NULL;
        }
    }
    out = (uint32_t *)s->p.tex.data;
    memset(out, 0, (size_t)width * height * 4);
    for (y = 0; y < t->height; y++) {
        unsigned row = texture_flip & 1 ? y : height - 1 - y;
        size_t row_base = (size_t)(row >> 3) * tiles_across * 64;
        for (x = 0; x < t->width; x++) {
            unsigned column = texture_flip & 2 ? width - 1 - x : x;
            uint32_t v = pixels[y * t->width + x], c[4];
            for (k = 0; k < 4; k++) c[k] = v >> (8 * k) & 0xFF;
            out[row_base + (column >> 3) * 64 + morton[(row & 7) * 8 + (column & 7)]] =
                c[order & 3] << 24 | c[order >> 2 & 3] << 16 | c[order >> 4 & 3] << 8 | c[order >> 6 & 3];
        }
    }
    free(pixels);
    GSPGPU_FlushDataCache(out, (u32)width * height * 4);
    s->p.owner = t;
    s->p.version = t->version;
    s->p.upload = ++texture_upload;
    s->p.frame = frames;
    s->p.width = (uint16_t)width, s->p.height = (uint16_t)height, s->p.levels = 1;
    s->p.ready = 1;
    s->order = order, s->address = t->address, s->format = t->format, s->width = t->width, s->height = t->height;
    swap_stats.made++;
    return &s->p;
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

static void set_blend(GPU_BLENDEQUATION equation, GPU_BLENDFACTOR source, GPU_BLENDFACTOR dest)
{
    unsigned key = (unsigned)equation << 8 | (unsigned)source << 4 | (unsigned)dest;
    if (pixel_changed(PIXEL_BLEND, key)) C3D_AlphaBlend(equation, equation, source, dest, source, dest);
}

static void set_alpha(int test, int reference)
{
    static int alpha_tests = -1; /* SOAL_PICA_ALPHA_TEST=0 (a measuring aid): no alpha test */
    if (alpha_tests < 0) alpha_tests = port_setting_number("SOAL_PICA_ALPHA_TEST", 1) != 0;
    if (!alpha_tests) test = 7;
    if (test == 7 || (grouped && test == 0)) reference = 0;
    if (pixel_changed(PIXEL_ALPHA, (unsigned)(test << 8 | reference)))
        C3D_AlphaTest(test != 7, compare[test], reference);
}

static void set_depth(int enabled, GPU_TESTFUNC test, unsigned mask)
{
    if (pixel_changed(PIXEL_DEPTH, (unsigned)enabled << 12 | (unsigned)test << 8 | mask))
        C3D_DepthTest(enabled != 0, test, (GPU_WRITEMASK)mask);
}

static void set_cull(GPU_CULLMODE mode)
{
    if (pixel_changed(PIXEL_CULL, mode)) C3D_CullFace(mode);
}

/* Ninja's shadows in the stencil buffer (ninja_native.h, NM_STENCIL): the mode of the draws that follow
 * (stencil_mode, above), and what a draw of that mode does to the stencil (GPU_STENCIL_INCR or _DECR in the
 * volumes). The frame's clear sets the stencil to 0, so a frame whose shadows were not begun with
 * NM_STENCIL_CLEAR shows none. */
void gfx_gl_stencil(int mode)
{
    if (mode == stencil_mode) return;
    stencil_mode = mode;
    gfx.state_changed = 1; /* the next draw sets its pixel state again (apply_state) */
}

static void set_stencil(int mode, GPU_STENCILOP op)
{
    if (!pixel_changed(PIXEL_STENCIL, (unsigned)mode << 8 | (unsigned)op)) return;
    switch (mode) {
    case NM_STENCIL_CLEAR:
        C3D_StencilTest(true, GPU_ALWAYS, 0x80, 0xFF, 0xFF);
        C3D_StencilOp(GPU_STENCIL_REPLACE, GPU_STENCIL_REPLACE, GPU_STENCIL_REPLACE);
        break;
    case NM_STENCIL_VOLUMES:
        C3D_StencilTest(true, GPU_ALWAYS, 0, 0xFF, 0xFF);
        C3D_StencilOp(GPU_STENCIL_KEEP, GPU_STENCIL_KEEP, op);
        break;
    case NM_STENCIL_SHADOW: /* the reference less than the stencil */
        C3D_StencilTest(true, GPU_LESS, 0x80, 0xFF, 0);
        C3D_StencilOp(GPU_STENCIL_KEEP, GPU_STENCIL_KEEP, GPU_STENCIL_KEEP);
        break;
    default:
        C3D_StencilTest(false, GPU_ALWAYS, 0, 0xFF, 0);
        C3D_StencilOp(GPU_STENCIL_KEEP, GPU_STENCIL_KEEP, GPU_STENCIL_KEEP);
        break;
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
    set_alpha(test, reference);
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
 *     stage just before, otherwise as its starting value (an approximation, counted);
 *   - the console's PREV, colour and alpha apart: the previous result while the stages since wrote it; when a
 *     stage writes another register instead, the PICA's buffer takes PREV from the PICA stage before it (the
 *     buffer gives a stage's output from two stages on) and later stages read it there;
 *   - the texture of the stage: one of three units (more are read as white, as an absent texture is);
 *   - the rasterized colour: the vertices' colour, of the channel the first stage that reads one names.
 * Not done: the bias of +1/2 (and of -1/2 but where an addition takes it), a scale of 1/2, the clamps
 * (the PICA clamps every stage to 0..1), the compare modes (they give d), the swap tables, more than six
 * PICA stages (the rest are left out, counted). One idiom that needs a value past 1 is planned another way
 * (rewrite_stages). */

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

/* Where the console's PREV is, on a side: its starting value (the buffer's colour), the output of the PICA stage
 * before the console's stage being planned, the buffer, or lost (read as the previous result, an approximation). */
enum { AT_START, AT_PREVIOUS, AT_BUFFER, AT_LOST };

typedef struct Environment {
    const GfxStage *stage;
    int index;              /* of the console's stage */
    int base;               /* its first PICA stage */
    int unit;               /* the stage's texture unit, or -1 */
    int written_by[2][4];   /* colour and alpha: the console's stage that last wrote each register, or -1 */
    int prev_at[2];         /* colour and alpha: where the console's PREV is */
    int captured[2];        /* colour and alpha: the PICA stage whose output the buffer takes last, or -1 */
    Combiner combiner[PICA_STAGES];
    int count, buffer_mask[2];
    int second;             /* the second pass's channel + 1, 0 for none (second_channel) */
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
        if (e->written_by[alpha][kind - K_C0 + 1] >= 0) return 0;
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
/* The buffer made to give the output of PICA stage j (on side `alpha`) from stage j + 2 on; 0 when it cannot (only the
 * outputs of stages 0 to 3 go into it, and not after a later one). A PREV it was keeping is lost. */
static int capture(Environment *e, int alpha, int j)
{
    if (e->captured[alpha] == j) return 1;
    if (j < 0 || j > 3 || e->captured[alpha] > j) return 0;
    if (e->prev_at[alpha] == AT_BUFFER) {
        e->prev_at[alpha] = AT_LOST;
        prevs_lost++;
    }
    e->buffer_mask[alpha] |= 1 << j;
    e->captured[alpha] = j;
    return 1;
}

static void resolve(Environment *e, int side, int code, int invert, int second, int at, GPU_TEVSRC *source,
                    int *operand)
{
    Combiner *cb = &e->combiner[at];
    int kind = code >> 1, alpha = code & 1, where = -1; /* -1: not the previous result, PREV or the buffer */
    uint8_t value[3];

    if (kind >= K_C0 && kind <= K_C2 && e->written_by[alpha][kind - K_C0 + 1] >= 0) {
        if (e->written_by[alpha][kind - K_C0 + 1] == e->index - 1) where = AT_PREVIOUS;
        else stale_reads++; /* written two or more stages before: its starting value */
    } else if (kind == K_PREV) {
        where = e->prev_at[alpha];
        /* its starting value: the buffer's colour while no stage has written the buffer, else a constant */
        if (where == AT_START) where = at == 0 || !e->buffer_mask[alpha] ? AT_BUFFER : -1;
        else if (where == AT_LOST) where = AT_PREVIOUS;
    }
    if (where == AT_PREVIOUS) {
        /* The PICA stage before this console stage: in its second PICA stage, through the buffer. */
        if (!second) *source = GPU_PREVIOUS;
        else if (capture(e, alpha, e->base - 1)) *source = GPU_PREVIOUS_BUFFER;
        else *source = GPU_PREVIOUS, prevs_lost++;
    } else if (where == AT_BUFFER) {
        *source = GPU_PREVIOUS_BUFFER;
    } else if (kind == K_STEP) {
        *source = GPU_PREVIOUS;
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

typedef struct UnitBinding {
    PicaTexture *texture;
    const GfxBinding *sampler;
} UnitBinding;

/* Mipmaps (SOAL_PICA_MIPS, default 1): the levels a binding samples, as many as its largest level of detail names (GXInitTexObj
 * sets every level down to 1x1, GXInitTexObjLOD those the game's texture holds), down to 8x8 (the PICA's least), for a
 * texture whose sides are powers of two (the console's rule for mipmaps). */
static int mips_on = -1;

static unsigned wanted_levels(const GfxBinding *b)
{
    const GfxTexture *t = b->texture;
    unsigned levels = 1, most = 1u + b->max_lod / 16u;

    if (mips_on <= 0 || !b->mip || t->width != power_of_two(t->width) || t->height != power_of_two(t->height)) return 1;
    while (levels < most && (t->width >> levels) >= 8 && (t->height >> levels) >= 8) levels++;
    return levels;
}

/* Copies of the frame into a texture (GXCopyTex; SOAL_PICA_COPIES, default 1): the GPU copies the target as the draws
 * so far left it into a texture of its own (gfx_gl_copy), and draws that sample the copy's texture of the game's sample
 * that one, their coordinates taken through the target's quarter turn (screen_map). Only colour copies; one at a time
 * (the change to a battle copies the whole screen once, into a 1024x512 RGB5A3). The game's memory gets a stamp in the
 * copy's first 32 bytes (gfx_copy_to_texture wrote a constant there): while it is there, the texture is the copy. */
typedef struct ScreenCopy {
    uint32_t address, serial, frame;
    int left, top, step; /* the console's pixels copied: from left, top, every step-th */
    int wide;            /* made in the 800-pixel mode: drawn only in that mode */
    unsigned across, down; /* the texels the copy wrote, from the texture's first */
} ScreenCopy;
static ScreenCopy screen_copy;
/* A texture may hold a copy in one corner and pictures of the game's beside it: the pause menus copy the screen into the
 * first 640x480 texels of the 1024x512 atlas their own pieces are in. gfx_draw.c says before each draw of the copy's
 * texture whether all of its coordinates fall outside the copied texels (gfx_gl_copy_outside): such a draw samples the
 * game's texture. */
static int copy_outside, copy_outside_used;

int gfx_gl_copy_texels(uint32_t address, unsigned *across, unsigned *down)
{
    if (!screen_copy.serial || address != screen_copy.address || frames - screen_copy.frame > 600) return 0;
    *across = screen_copy.across, *down = screen_copy.down;
    return 1;
}

void gfx_gl_copy_outside(int outside)
{
    copy_outside = outside;
}

static int copy_at(uint32_t address)
{
    return screen_copy.serial && address == screen_copy.address;
}
static PicaTexture screen_texture; /* the target's pixels, turned as the target is: a power of two over each side */
static int copies_on = -1;
static struct { uint32_t made, refused, drawn; } copy_stats;

static void copy_stamp(uint32_t serial, uint8_t out[32])
{
    static const char magic[16] = "port frame copy";
    memset(out, 0, 32);
    memcpy(out, magic, sizeof magic);
    memcpy(out + 16, &serial, 4);
}

static const ScreenCopy *screen_copy_of(const GfxTexture *t)
{
    uint8_t stamp[32];
    const uint8_t *at;

    if (!screen_copy.serial || t->address != screen_copy.address || frames - screen_copy.frame > 600 ||
        screen_copy.wide != wide)
        return NULL;
    at = gfx_ram(t->address, 32);
    copy_stamp(screen_copy.serial, stamp);
    if (!at || memcmp(at, stamp, 32) != 0) return NULL;
    copy_stats.drawn++;
    return &screen_copy;
}

/* The game's texel (s scale[0], t scale[1]) is the console's pixel (left + step x, top + step y); that is the target's
 * column FRAME_LEFT + PIXEL_X x' across the screen and row PIXEL_Y y' down it, which the turned target keeps as
 * the copy's row X (from its memory's start: t' = 1 - X / height) and its column TARGET_HEIGHT - Y (s' = column / width;
 * a line of the screen's buffer goes from the bottom up). */
static void screen_map(Unit *n, const ScreenCopy *c, const float scale[2])
{
    float w = (float)screen_texture.width, h = (float)screen_texture.height;
    float kx = PIXEL_X * (float)c->step, ky = PIXEL_Y * (float)c->step;

    n->st[0][0] = 0.0f;
    n->st[0][1] = -ky * scale[1] / w;
    n->st[0][2] = ((float)TARGET_HEIGHT - PIXEL_Y * (float)c->top) / w;
    n->st[1][0] = -kx * scale[0] / h;
    n->st[1][1] = 0.0f;
    n->st[1][2] = 1.0f - ((float)FRAME_LEFT + PIXEL_X * (float)c->left) / h;
}

/* A unit's coordinates scaled by k about s (span_extend): a stretched draw shows them at the console's scale. */
static void span_compose(Unit *n, float k, float s)
{
    int r;
    for (r = 0; r < 2; r++) {
        n->st[r][2] += n->st[r][0] * (1.0f - k) * s;
        n->st[r][0] *= k;
    }
}

/* Whether a unit's picture (not a copy of the frame) repeats both ways, as the GPU's does too (no padding to a power of
 * two), and a rectangle of the console's width with its coordinates square to the screen (span) shows one whole repeat
 * of it across at least: then more of it on either side is more of the same pattern (Bleigock's bile: a 32x32 texture
 * scrolled across the screen). A part of an atlas (the menus' noise: 64 texels of 1024) is not stretched so. */
int gfx_pica_span_more(void)
{
    static int on = -1;
    if (on < 0) on = port_setting_number("SOAL_SPAN_MORE", 1) != 0;
    return on;
}

static int repeat_shown(const Unit *n, const GfxBinding *binding, const PicaTexture *p)
{
    float across;
    if (!gfx_pica_span_more() || !span.rect || span.beyond || !binding->wrap_s || !binding->wrap_t) return 0;
    if (p->width != binding->texture->width || p->height != binding->texture->height) return 0;
    across = (span.s_right[n->coord] - span.s_left[n->coord]) * 640.0f / (span.x_right - span.x_left) * n->st[0][0];
    return across >= 0.999f || across <= -0.999f;
}

/* The textures the stages read, on up to three units, in the order the stages first read them. */
static void find_units(const GfxState *state, UnitBinding bound[UNITS])
{
    const ScreenCopy *copy;
    const float *scale;
    unsigned i;
    int u, extended = 0, pictures = 0;
    uint8_t extend[UNITS];

    unit_count = 0;
    unit_coords = 0;
    unit_retry = 0;
    copy_outside_used = copy_outside;
    units_flat = 1;
    units_repeat = 1;
    span_units = 0;
    for (i = 0; with_textures && i < state->stage_count; i++) {
        const GfxStage *stage = &state->stage[i];
        const GfxBinding *binding = &state->map[stage->tex_map & 7];
        PicaTexture *p;
        unsigned order;
        if (!stage->tex_enable || !binding->texture) continue;
        order = stage_order(stage);
        for (u = 0; u < unit_count; u++) {
            if (units[u].map == (stage->tex_map & 7) && units[u].coord == (stage->tex_coord & 7) &&
                units[u].order == order)
                break;
        }
        if (u < unit_count || unit_count == UNITS) continue;
        if (sides_on && (stage->tex_map & 7) == 0 && sides_state > 0) {
            Unit *n = &units[unit_count];
            n->map = 0, n->coord = stage->tex_coord & 7, n->order = SWAP_IDENTITY;
            n->st[0][0] = (float)sides_width / sides_art.width, n->st[0][1] = n->st[0][2] = 0.0f;
            n->st[1][0] = 0.0f, n->st[1][1] = -(float)sides_height / sides_art.height, n->st[1][2] = 1.0f;
            bound[unit_count] = (UnitBinding){&sides_art, &sides_sampler};
            units_flat = 0, units_repeat = 0;
            unit_coords |= 1u << n->coord;
            unit_count++;
            continue;
        }
        copy = copy_outside ? NULL : screen_copy_of(binding->texture);
        p = copy ? &screen_texture
                 : order != SWAP_IDENTITY ? swapped_texture(binding->texture, order)
                                          : texture_for(binding->texture, wanted_levels(binding));
        if (!copy && intro_on > 0 && binding->texture->format == 5 && binding->texture->width == 512 &&
            binding->texture->height == 512 && binding->texture->sum == 0xC0DF7C8Du)
            intro_frame = frames;
        if (!p) {
            unit_retry = 1;
            continue;
        }
        units[unit_count].map = stage->tex_map & 7;
        units[unit_count].coord = stage->tex_coord & 7;
        units[unit_count].order = order;
        scale = state->coord_scale[stage->tex_coord & 7];
        if (copy) {
            screen_map(&units[unit_count], copy, scale);
        } else {
            Unit *n = &units[unit_count];
            n->st[0][0] = scale[0] / (float)p->width, n->st[0][1] = n->st[0][2] = 0.0f;
            n->st[1][0] = 0.0f, n->st[1][1] = -scale[1] / (float)p->height, n->st[1][2] = 1.0f;
        }
        bound[unit_count] = (UnitBinding){p, binding};
        extend[unit_count] = 0;
        if (copy || binding->texture->width > FLAT_TEXELS || binding->texture->height > FLAT_TEXELS) {
            units_flat = 0;
            pictures++;
            if (copy || !binding->wrap_s || !binding->wrap_t) units_repeat = 0;
            if (span.square >> (stage->tex_coord & 7) & 1) {
                if (copy) extend[unit_count] = 1, extended++;
                else if (repeat_shown(&units[unit_count], binding, p)) {
                    extend[unit_count] = 1, extended++;
                    span_note("a pattern stretched across the picture: texture", binding->texture->address);
                }
            }
        }
        unit_coords |= 1u << units[unit_count].coord;
        unit_count++;
    }
    /* A draw of the console's width whose pictures are all copies of the frame (the copy holds the wider picture) or
     * patterns shown whole across it (repeat_shown). */
    span_extend = span_draw == 1 && pictures && extended == pictures;
    for (u = 0; span_extend && u < unit_count; u++) {
        if (extend[u]) span_compose(&units[u], span_stretch, span.s_middle[units[u].coord]);
    }
}

static C3D_Tex unit_texture[UNITS];
static uint32_t unit_upload[UNITS];
static unsigned unit_known;

/* A measuring aid (gfx_draw.c's SOAL_PICA_ONLY): the PICA's state as the last draw left it. */
void gfx_gl_log_state(void)
{
    int u, k;
    port_log("PICA state: units %d (coords %X, flat %d), pixels: blend %04X alpha %04X depth %04X cull %X stencil %X, "
             "known %X; stencil mode %d", unit_count, unit_coords, units_flat, pixel_values[PIXEL_BLEND],
             pixel_values[PIXEL_ALPHA], pixel_values[PIXEL_DEPTH], pixel_values[PIXEL_CULL], pixel_values[PIXEL_STENCIL],
             pixel_known, stencil_mode);
    for (u = 0; u < unit_count; u++) {
        port_log("PICA state: unit %d: map %d coord %d, st %g %g %g / %g %g %g; bound %p %ux%u fmt %d param %08lX lod %08lX "
                 "levels %u-%u, upload %lu", u, units[u].map, units[u].coord, units[u].st[0][0], units[u].st[0][1],
                 units[u].st[0][2], units[u].st[1][0], units[u].st[1][1], units[u].st[1][2], unit_texture[u].data,
                 (unsigned)unit_texture[u].width, (unsigned)unit_texture[u].height, (int)unit_texture[u].fmt,
                 (unsigned long)unit_texture[u].param, (unsigned long)unit_texture[u].lodParam,
                 (unsigned)unit_texture[u].minLevel, (unsigned)unit_texture[u].maxLevel, (unsigned long)unit_upload[u]);
    }
    for (k = 0; k < 3; k++) {
        const C3D_TexEnv *e = C3D_GetTexEnv(k);
        port_log("PICA state: combiner %d: sources %04X/%04X operands %08lX funcs %X/%X colour %08lX scale %X/%X", k,
                 (unsigned)e->srcRgb, (unsigned)e->srcAlpha, (unsigned long)e->opAll, (unsigned)e->funcRgb,
                 (unsigned)e->funcAlpha, (unsigned long)e->color, (unsigned)e->scaleRgb, (unsigned)e->scaleAlpha);
    }
}

/* A texture changed right before a draw could lose that draw: when the draw before was still being worked on and the
 * list's fetch happened to fall so (measured: the same list again and again, moved by a few words, failed for some of
 * its places in memory), a mountain of the sky map was gone for a frame, a wrong triangle in its place. The lists, the
 * indices and the vertices were right in memory. Three or more writes that do nothing between the texture's registers
 * and the draw's set-up were enough at every place; before the texture's registers they were not. SOAL_PICA_SETTLE: how
 * many (default 8, 0 none, at most 32). citro3d writes its state at each draw, so it is made to write it here first. */
#define SETTLE_MOST 32
extern void C3Di_UpdateContext(void);
static int texture_changed;
static void state_settle(void)
{
    static u32 writes[2 * SETTLE_MOST];
    static int count = -1;

    if (count < 0) {
        int i;
        count = (int)port_setting_number("SOAL_PICA_SETTLE", 8);
        if (count < 0) count = 0;
        if (count > SETTLE_MOST) count = SETTLE_MOST;
        for (i = 0; i < count; i++) writes[2 * i] = 0, writes[2 * i + 1] = GPUCMD_HEADER(0, 0x8, GPUREG_PRIMITIVE_CONFIG);
    }
    if (!texture_changed || !count) return;
    texture_changed = 0;
    C3Di_UpdateContext();
    GPUCMD_AddRawCommands(writes, (u32)count * 2);
}

static void bind_units(const UnitBinding bound[UNITS], unsigned used)
{
    static const GPU_TEXTURE_WRAP_PARAM wrap[4] = {GPU_CLAMP_TO_EDGE, GPU_REPEAT, GPU_MIRRORED_REPEAT, GPU_REPEAT};
    int u, i;

    for (u = 0; u < unit_count; u++) {
        const GfxBinding *binding = bound[u].sampler;
        C3D_Tex tex = bound[u].texture->tex;
        GPU_TEXTURE_FILTER_PARAM filter;
        if (grouped && !(used >> u & 1)) continue;
        /* A shared texture used the sampler of its last binding in the environment. */
        for (i = u + 1; i < unit_count; i++) {
            if (bound[i].texture == bound[u].texture) binding = bound[i].sampler;
        }
        filter = binding->linear ? GPU_LINEAR : GPU_NEAREST;
        { /* SOAL_PICA_PROBE=3 (a measuring aid): every texture an 8x8 grey one, so the GPU reads almost no texture
           * memory. Pictures wrong while on. */
            static int probe = -1;
            static C3D_Tex tiny;
            if (probe < 0) {
                probe = port_setting_number("SOAL_PICA_PROBE", 0) == 3;
                if (probe && C3D_TexInit(&tiny, 8, 8, GPU_RGBA8)) {
                    for (i = 0; i < 64; i++) ((uint32_t *)tiny.data)[i] = 0xA0A0A0FFu;
                    GSPGPU_FlushDataCache(tiny.data, 256);
                } else {
                    probe = 0;
                }
            }
            if (probe) tex.data = tiny.data, tex.width = 8, tex.height = 8, tex.fmt = GPU_RGBA8;
        }
        C3D_TexSetWrap(&tex, wrap[binding->wrap_s & 3], wrap[binding->wrap_t & 3]);
        if (bound[u].texture == &screen_texture) { /* its axes are the other way round: no repeats, one level */
            C3D_TexSetWrap(&tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
            C3D_TexSetFilter(&tex, filter, filter);
            tex.maxLevel = 0;
        } else if (mips_on > 0) {
            /* The console's minifying filter, and its levels when the texture has them: the range (whole levels) and
             * the bias. The PICA picks its level from its own pixels, which are half the console's across. */
            /* A flat draw (an orthographic projection) sampled without levels gets a linear minifying filter
             * (SOAL_PICA_FLAT_MIN, default 1): pictures the console draws 1:1 are shrunk here (400 pixels for its
             * 640), and lines one texel wide (the world map's grid) fell between nearest samples. Magnified
             * pictures (the letters) keep the console's filter: the PICA minifies only where a texel is smaller. */
            static int flat_min = -1;
            int min_linear = binding->min_linear;
            if (flat_min < 0) flat_min = port_setting_number("SOAL_PICA_FLAT_MIN", 1) != 0;
            if (flat_min && (gfx.xf_register[0x26] & 1) && !(tex.maxLevel && binding->mip)) min_linear = 1;
            C3D_TexSetFilter(&tex, filter, min_linear ? GPU_LINEAR : GPU_NEAREST);
            if (tex.maxLevel && binding->mip) {
                unsigned top = binding->max_lod / 16u, bottom = binding->min_lod / 16u;
                C3D_TexSetFilterMipmap(&tex, binding->mip == 2 ? GPU_LINEAR : GPU_NEAREST);
                if (top < tex.maxLevel) tex.maxLevel = (u8)top;
                tex.minLevel = (u8)(bottom < tex.maxLevel ? bottom : tex.maxLevel);
                C3D_TexSetLodBias(&tex, binding->lod_bias / 32.0f);
            } else {
                tex.maxLevel = 0;
            }
        } else {
            C3D_TexSetFilter(&tex, filter, filter);
        }
        if (grouped && (unit_known >> u & 1) && unit_upload[u] == bound[u].texture->upload &&
            unit_texture[u].param == tex.param && unit_texture[u].lodParam == tex.lodParam) continue;
        change_state();
        unit_known |= 1u << u;
        unit_upload[u] = bound[u].texture->upload;
        unit_texture[u] = tex;
        C3D_TexBind(u, &unit_texture[u]);
        texture_changed = 1;
    }
}

static int unit_of(const GfxState *state, const GfxStage *stage)
{
    int u;
    unsigned order;

    if (!stage->tex_enable || !state->map[stage->tex_map & 7].texture) return -1;
    order = stage_order(stage);
    for (u = 0; u < unit_count; u++) {
        if (units[u].map == (stage->tex_map & 7) && units[u].coord == (stage->tex_coord & 7) &&
            units[u].order == order)
            return u;
    }
    return -1;
}

static C3D_TexEnv emitted_tev[PICA_STAGES];
static unsigned tev_known, tev_units;
static int emitted_buffer_mask = -1;
static uint32_t emitted_buffer_color;
static int buffer_color_known;

static void commit(Environment *e)
{
    uint32_t prev = GFX_RGBA(clamp_byte(gfx.tev_register[0][0]), clamp_byte(gfx.tev_register[0][1]),
                             clamp_byte(gfx.tev_register[0][2]), clamp_byte(gfx.tev_register[0][3]));
    unsigned units_read = 0;
    int k, side, reads_buffer = 0;

    for (k = 0; k < PICA_STAGES; k++) {
        C3D_TexEnv env = {0};
        C3D_TexEnvInit(&env);
        if (k < e->count) {
            Combiner *cb = &e->combiner[k];
            for (side = 0; side < 2; side++) {
                C3D_TexEnvMode mode = side ? C3D_Alpha : C3D_RGB;
                GPU_COMBINEFUNC func = cb->func[side];
                int inputs = func == GPU_REPLACE ? 1 : func == GPU_INTERPOLATE || func == GPU_MULTIPLY_ADD ? 3 : 2;
                int j;
                for (j = 0; j < inputs; j++) {
                    GPU_TEVSRC src = cb->source[side][j];
                    if (src >= GPU_TEXTURE0 && src < GPU_TEXTURE0 + UNITS) units_read |= 1u << (src - GPU_TEXTURE0);
                    if (src == GPU_PREVIOUS_BUFFER) reads_buffer = 1;
                }
                if (grouped) {
                    for (j = inputs; j < 3; j++) cb->source[side][j] = 0, cb->operand[side][j] = 0;
                }
                C3D_TexEnvSrc(&env, mode, cb->source[side][0], cb->source[side][1], cb->source[side][2]);
                C3D_TexEnvFunc(&env, mode, func);
                C3D_TexEnvScale(&env, mode, cb->scale[side]);
            }
            C3D_TexEnvOpRgb(&env, (GPU_TEVOP_RGB)cb->operand[0][0], (GPU_TEVOP_RGB)cb->operand[0][1],
                           (GPU_TEVOP_RGB)cb->operand[0][2]);
            C3D_TexEnvOpAlpha(&env, (GPU_TEVOP_A)cb->operand[1][0], (GPU_TEVOP_A)cb->operand[1][1],
                             (GPU_TEVOP_A)cb->operand[1][2]);
            C3D_TexEnvColor(&env, GFX_RGBA(cb->constant[0], cb->constant[1], cb->constant[2], cb->constant[3]));
        } else if (grouped) {
            C3D_TexEnvColor(&env, 0); /* no constant source */
        }
        if (grouped && (tev_known >> k & 1) && !memcmp(&emitted_tev[k], &env, sizeof env)) continue;
        change_state();
        *C3D_GetTexEnv(k) = emitted_tev[k] = env;
        tev_known |= 1u << k;
    }
    tev_units = units_read;
    if (!grouped || emitted_buffer_mask != (e->buffer_mask[0] | e->buffer_mask[1] << 4)) {
        change_state();
        C3D_TexEnvBufUpdate(C3D_RGB, e->buffer_mask[0]);
        C3D_TexEnvBufUpdate(C3D_Alpha, e->buffer_mask[1]);
        emitted_buffer_mask = e->buffer_mask[0] | e->buffer_mask[1] << 4;
    }
    if (!grouped || (reads_buffer && (!buffer_color_known || emitted_buffer_color != prev))) {
        change_state();
        C3D_TexEnvBufColor(prev);
        buffer_color_known = 1;
        emitted_buffer_color = prev;
    }
}

/* Keep the inputs to the planner apart from the registers it produces. Swaps and clamps
 * are ignored by the approximation, and a stage only needs to know its assigned unit. */
typedef struct TevInput {
    uint32_t color, alpha;
    int unit;
    uint8_t ras, konst_color, konst_alpha;
} TevInput;

static struct TevCache {
    TevInput stage[16];
    int regs[4][4], konst[4][4];
    unsigned count;
} tev_slots[2], *tev_cache = &tev_slots[0];
#define tev_input (*tev_cache)

static int tev_changed(const GfxState *state, const TevInput *stages)
{
    unsigned count = state->stage_count;
    if (grouped && tev_input.count == count &&
        !memcmp(tev_input.stage, stages, count * sizeof *stages) &&
        !memcmp(tev_input.regs, gfx.tev_register, sizeof tev_input.regs) &&
        !memcmp(tev_input.konst, gfx.tev_konst, sizeof tev_input.konst)) return 0;
    tev_input.count = count;
    memcpy(tev_input.stage, stages, count * sizeof *stages);
    memcpy(tev_input.regs, gfx.tev_register, sizeof tev_input.regs);
    memcpy(tev_input.konst, gfx.tev_konst, sizeof tev_input.konst);
    return 1;
}

/* The environment of a state: of the registers' (slot 0, `tev` the registers from 0xC0 on) or of an NM_STATE's (slot
 * 1, its stage's two words). Each slot keeps its inputs and plan, so draws that go from one to the other commit the
 * plan again without making it again. */
static Environment env_slots[2];
static int env_committed = -1, env_ras[2];

/* A stage whose alpha leaves APREV as it is. */
static int alpha_passes(const GfxStage *s)
{
    return s->alpha_in[0] == 7 && s->alpha_in[1] == 7 && s->alpha_in[2] == 7 && s->alpha_in[3] == 0 &&
           s->alpha_bias == 0 && s->alpha_op == 0 && s->alpha_scale == 0 && (s->alpha_dest & 3) == 0;
}

/* A stage whose colour is twice one input that is not a register, into C0, C1 or C2. */
static int doubles(const GfxStage *s)
{
    return s->color_in[0] >= 8 && s->color_in[1] == 15 && s->color_in[2] == 15 && s->color_in[3] == 15 &&
           s->color_bias == 0 && s->color_op == 0 && s->color_scale == 1 && (s->color_dest & 3) != 0;
}

/* Whether stages from `from` on read register r (1 to 3) before writing it again. */
static int read_later(const GfxStage *stage, unsigned from, unsigned count, unsigned r)
{
    unsigned i, k;

    for (i = from; i < count; i++) {
        const GfxStage *s = &stage[i];
        for (k = 0; k < 4; k++) {
            if ((s->color_in[k] & ~1u) == 2 * r || (s->alpha_in[k] & 7) == r) return 1;
        }
        if ((s->color_dest & 3) == r && (s->alpha_dest & 3) == r) return 0;
    }
    return 0;
}

/* The console's stages as planned. The overbright idiom of the battles' models: Cj = 2x not clamped, Cm = 2x clamped,
 * then Cn = Cj - Cm, the part of 2x past 1 (added to PREV after). The PICA clamps every stage to 1, so Cj would be Cm
 * and the part 0: the three stages are planned as one, Cn = 2 (x - 1/2) clamped (a half of 128/255). The texture's
 * unit and swap need to agree only when x is the texture, the rasterized swap only when x is the rasterized colour
 * (the first battle's characters at times choose another texture swap for Cj than for Cm, the colour being x). */
static unsigned rewrite_stages(const GfxState *state, GfxStage *out)
{
    unsigned i, n = 0, count = state->stage_count;

    for (i = 0; i < count; i++) {
        const GfxStage *a = &state->stage[i], *b = a + 1, *c = a + 2;
        if (i + 2 < count && idiom_setting && doubles(a) && doubles(b) && a->color_in[0] == b->color_in[0] && !a->color_clamp &&
            b->color_clamp && (a->color_dest & 3) != (b->color_dest & 3) && a->ras_channel == b->ras_channel &&
            (a->color_in[0] >= 10 || (a->tex_enable == b->tex_enable && a->tex_map == b->tex_map &&
                                      a->tex_coord == b->tex_coord && !memcmp(a->tex_swap, b->tex_swap, 4))) &&
            (a->color_in[0] < 10 || a->color_in[0] > 11 || !memcmp(a->ras_swap, b->ras_swap, 4)) &&
            (a->color_in[0] != 14 || a->konst_color == b->konst_color) &&
            c->color_in[0] == 2 * (b->color_dest & 3) && c->color_in[1] == 15 && c->color_in[2] == 15 &&
            c->color_in[3] == 2 * (a->color_dest & 3) && c->color_op == 1 && c->color_bias == 0 &&
            c->color_scale == 0 && alpha_passes(a) && alpha_passes(b) && alpha_passes(c) &&
            !read_later(state->stage, i + 3, count, b->color_dest & 3) &&
            ((a->color_dest & 3) == (c->color_dest & 3) || !read_later(state->stage, i + 3, count, a->color_dest & 3))) {
            GfxStage t = *a;
            t.color_in[0] = 13, t.color_in[1] = 15, t.color_in[2] = 15, t.color_in[3] = a->color_in[0];
            t.color_op = 1, t.color_clamp = 1, t.color_dest = c->color_dest;
            out[n++] = t;
            excess_idioms++;
            i += 2;
            continue;
        }
        out[n++] = *a;
    }
    return n;
}

/* A material that lights its colour with two channels and adds the second last: stage n - 1 is PREV + RAS of a channel
 * the stages before do not read, every side but that colour passing PREV through, and no stage's alpha reads the
 * rasterized alpha (Ninja's metallic models, Cupil's among them: a texture made from the normal times the diffuse
 * channel, then the specular channel added). The PICA's vertices carry one colour: the stages before are drawn with the
 * first channel and the sum made by a second pass of the second channel, added by the blending (second_pass). Returns
 * that channel + 1, or 0. */
static int second_stage(const GfxStage *stages, unsigned count)
{
    static const uint8_t add_ras[4] = {10, 15, 15, 0}, pass_alpha[4] = {7, 7, 7, 0};
    const GfxStage *last, *before;
    int first = -1;
    unsigned i, k;

    if (count < 2 || second_setting == 0) return 0;
    last = &stages[count - 1], before = &stages[count - 2];
    if (memcmp(last->color_in, add_ras, 4) || memcmp(last->alpha_in, pass_alpha, 4) ||
        last->ras_channel > 1)
        return 0;
    if (last->color_bias || last->color_op || last->color_scale || (last->color_dest & 3) || last->alpha_bias ||
        last->alpha_op || last->alpha_scale || (last->alpha_dest & 3) || (before->color_dest & 3) ||
        (before->alpha_dest & 3))
        return 0;
    for (i = 0; i + 1 < count; i++) {
        for (k = 0; k < 4; k++) {
            if (stages[i].alpha_in[k] == 5) return 0;
        }
        if (stages[i].ras_channel < 2 && first < 0) first = stages[i].ras_channel;
    }
    if (first < 0 || first == last->ras_channel) return 0;
    return last->ras_channel + 1;
}

/* A measuring aid: the stages of each environment planned with a stale register read (a register a stage wrote two or
 * more stages before, read as its starting value), or with an overbright idiom (SOAL_PICA_IDIOMS=2), logged once each
 * (up to 24 of each): the console's TEV words (colour, alpha), the stages' order (texture coordinate, map, enable,
 * rasterized channel), the registers' starting values. */
static uint32_t stale_before, idioms_before;

static void stages_log(const char *what, uint32_t *seen, unsigned *seen_count, const GfxState *state,
                       const uint32_t *tev, uint32_t reads)
{
    uint32_t hash = 2166136261u;
    unsigned i, k;
    char line[1024];
    int at;

    for (i = 0; i < state->stage_count; i++) {
        hash = (hash ^ tev[2 * i]) * 16777619u;
        hash = (hash ^ (tev[2 * i + 1] & ~0xFu)) * 16777619u;
    }
    for (i = 0; i < *seen_count; i++) {
        if (seen[i] == hash) return;
    }
    if (*seen_count == 24) return;
    seen[(*seen_count)++] = hash;
    at = snprintf(line, sizeof line, "PICA: %s (%lu) at frame %lu, retrace %lu, %u stages:", what, (unsigned long)reads,
                  (unsigned long)frames, (unsigned long)gfx_frame_made_at(), (unsigned)state->stage_count);
    for (i = 0; i < state->stage_count && at < (int)sizeof line - 80; i++) {
        const GfxStage *g = &state->stage[i];
        at += snprintf(line + at, sizeof line - at, " [%06lX %06lX t%u m%u e%u r%u]", (unsigned long)(tev[2 * i] & 0xFFFFFF),
                       (unsigned long)(tev[2 * i + 1] & 0xFFFFFF), (unsigned)g->tex_coord, (unsigned)g->tex_map,
                       (unsigned)g->tex_enable, (unsigned)g->ras_channel);
    }
    for (k = 1; k < 4 && at < (int)sizeof line - 40; k++) {
        at += snprintf(line + at, sizeof line - at, " C%u=%d,%d,%d,%d", k - 1, gfx.tev_register[k][0], gfx.tev_register[k][1],
                       gfx.tev_register[k][2], gfx.tev_register[k][3]);
    }
    port_log("%s", line);
}

static void stale_log(const GfxState *state, const uint32_t *tev, uint32_t reads)
{
    static uint32_t seen[24];
    static unsigned seen_count;
    stages_log("stale reads", seen, &seen_count, state, tev, reads);
}

static void idiom_log(const GfxState *state, const uint32_t *tev, uint32_t idioms)
{
    static uint32_t seen[24];
    static unsigned seen_count;
    stages_log("overbright idioms", seen, &seen_count, state, tev, idioms);
}

static void environment(const GfxState *state, const uint32_t *tev, int slot)
{
    static GfxStage stage_slots[2][16];
    Environment *ep = &env_slots[slot];
    GfxStage *stages = stage_slots[slot];
    UnitBinding bound[UNITS];
    TevInput input[16] = {0};
    unsigned i, count;
    int k, side;

    tev_cache = &tev_slots[slot];
    find_units(state, bound);
    for (i = 0; i < state->stage_count; i++) {
        const GfxStage *stage = &state->stage[i];
        input[i].color = tev[2 * i] & 0xF7FFFF;
        input[i].alpha = tev[2 * i + 1] & 0xF7FFF0;
        input[i].unit = unit_of(state, stage);
        input[i].ras = stage->ras_channel;
        input[i].konst_color = stage->konst_color;
        input[i].konst_alpha = stage->konst_alpha;
    }
    if (!tev_changed(state, input)) {
        if (env_committed != slot) {
            commit(ep);
            env_committed = slot;
        }
        ras_channel = env_ras[slot];
        second_channel = ep->second;
        bind_units(bound, tev_units);
        return;
    }
    stale_before = stale_reads, idioms_before = excess_idioms;
    memset(ep, 0, sizeof *ep);
    for (k = 0; k < 4; k++) ep->written_by[0][k] = ep->written_by[1][k] = -1;
    ep->captured[0] = ep->captured[1] = -1;
    count = rewrite_stages(state, stages);
    ep->second = second_channel = second_stage(stages, count);
    if (second_channel) count--;
    ras_channel = 0;
    for (i = 0; i < count; i++) {
        if (stages[i].ras_channel < 2) {
            ras_channel = stages[i].ras_channel;
            break;
        }
    }
    for (i = 0; i < count; i++) {
        Plan plan[2];
        int steps, base = ep->count;
        ep->stage = &stages[i];
        ep->index = (int)i;
        ep->base = base;
        ep->unit = unit_of(state, &stages[i]);
        plan_side(ep, 0, &plan[0]);
        plan_side(ep, 1, &plan[1]);
        steps = plan[0].steps > plan[1].steps ? plan[0].steps : plan[1].steps;
        if (base + steps > PICA_STAGES) {
            too_many_stages++;
            break;
        }
        for (k = 0; k < steps; k++) {
            Combiner *cb = &ep->combiner[base + k];
            for (side = 0; side < 2; side++) {
                int n = k - (steps - plan[side].steps), j;
                if (n < 0) { /* this side is done in the last stage: anything goes through (nothing reads it) */
                    cb->source[side][0] = cb->source[side][1] = cb->source[side][2] = GPU_PREVIOUS;
                    cb->operand[side][0] = side ? GPU_TEVOP_A_SRC_ALPHA : GPU_TEVOP_RGB_SRC_COLOR;
                    cb->operand[side][1] = cb->operand[side][2] = 0;
                    cb->func[side] = GPU_REPLACE;
                    cb->scale[side] = GPU_TEVSCALE_1;
                    continue;
                }
                for (j = 0; j < 3; j++) {
                    resolve(ep, side, plan[side].step[n].code[j], plan[side].step[n].invert[j], k > 0, base + k,
                            &cb->source[side][j], &cb->operand[side][j]);
                }
                cb->func[side] = plan[side].step[n].func;
                cb->scale[side] = n == plan[side].steps - 1 ? (GPU_TEVSCALE)plan[side].scale : GPU_TEVSCALE_1;
            }
        }
        ep->count = base + steps;
        for (side = 0; side < 2; side++) {
            int dest = (side ? ep->stage->alpha_dest : ep->stage->color_dest) & 3;
            if (dest == 0) {
                ep->prev_at[side] = AT_PREVIOUS;
                continue;
            }
            ep->written_by[side][dest] = (int)i;
            if (ep->prev_at[side] == AT_PREVIOUS) { /* PREV is the output of the PICA stage before: keep it */
                if (capture(ep, side, base - 1)) ep->prev_at[side] = AT_BUFFER;
                else ep->prev_at[side] = AT_LOST, prevs_lost++;
            }
        }
    }
    if (ep->count == 0) { /* no stage: the vertex colour */
        Combiner *cb = &ep->combiner[0];
        for (side = 0; side < 2; side++) {
            cb->source[side][0] = cb->source[side][1] = cb->source[side][2] = GPU_PRIMARY_COLOR;
            cb->func[side] = GPU_REPLACE;
            cb->scale[side] = GPU_TEVSCALE_1;
        }
        cb->operand[0][0] = GPU_TEVOP_RGB_SRC_COLOR;
        ep->count = 1;
    }
    if (stale_reads != stale_before) stale_log(state, tev, stale_reads - stale_before);
    if (idiom_setting == 2 && excess_idioms != idioms_before) idiom_log(state, tev, excess_idioms - idioms_before);
    commit(ep);
    env_committed = slot;
    env_ras[slot] = ras_channel;
    bind_units(bound, tev_units);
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
    tev_slots[0].count = tev_slots[1].count = 0;
    env_committed = -1;
    unit_count = 0;
    unit_coords = 0;
    ras_channel = 0;
    second_channel = 0;
}

static void apply_with(const GfxState *state, const uint32_t *tev, int slot, int planned);
static void set_fog(const GfxState *state, const Environment *e); /* the fog, below the transform */

static void apply_state(void)
{
    int prepare_raster = !grouped || prepared_bp != gfx.bp_clock || prepared_floor != gfx.xf_floor ||
                         prepared_frame != frames || gfx_state.epoch != gfx.texture_epoch;

    if (!grouped) gfx_gl_flush();
    if (prepare_raster) {
        gfx_prepare_state();
        prepared_bp = gfx.bp_clock;
        prepared_floor = gfx.xf_floor;
        prepared_frame = frames;
    } else {
        gfx.state_changed = 0;
    }
    lit_xf = gfx.xf_register;
    apply_with(&gfx_state, &gfx.bp[0xC0], 0, prepare_raster);
    pica_native = 0;
}

/* A prepared state onto the PICA, its environment's inputs `tev` (slot: environment); `planned`: the state was prepared
 * again, its environment must be looked at. */
static void apply_with(const GfxState *state, const uint32_t *tev, int slot, int planned)
{
    static const GPU_LOGICOP logic[16] = {
        GPU_LOGICOP_CLEAR, GPU_LOGICOP_AND, GPU_LOGICOP_AND_REVERSE, GPU_LOGICOP_COPY,
        GPU_LOGICOP_AND_INVERTED, GPU_LOGICOP_NOOP, GPU_LOGICOP_XOR, GPU_LOGICOP_OR,
        GPU_LOGICOP_NOR, GPU_LOGICOP_EQUIV, GPU_LOGICOP_INVERT, GPU_LOGICOP_OR_REVERSE,
        GPU_LOGICOP_COPY_INVERTED, GPU_LOGICOP_OR_INVERTED, GPU_LOGICOP_NAND, GPU_LOGICOP_SET};
    const uint32_t *viewport = &gfx.xf_register[0x1A];
    unsigned mask = 0;
    int anchored;
    float stretch, shift;
    GPU_TESTFUNC depth;
    GPU_BLENDFACTOR source = GPU_ONE, dest = GPU_ZERO;
    GPU_BLENDEQUATION equation = GPU_BLEND_ADD;

    if (planned || !tev_slots[slot].count || unit_retry || env_committed != slot || span_units ||
        copy_outside != copy_outside_used)
        environment(state, tev, slot);
    /* after the environment, which says whether the draw reads a texture (unit_count) */
    stretch = span_draw && (!unit_count || units_flat || span_extend || stencil_mode == NM_STENCIL_CLEAR ||
                            stencil_mode == NM_STENCIL_SHADOW || (span_draw == 1 && span.mesh && units_repeat))
                  ? span_stretch
                  : 1.0f;
    /* a widget anchored to an edge of the picture (gfx_anchor): its flat draws moved by a share of what the picture
     * adds on a side, in the console's pixels, and seen across the picture */
    anchored = gfx_anchor && stretch == 1.0f && (gfx.xf_register[0x26] & 1);
    shift = anchored ? (float)gfx_anchor * 0.01f * (float)(FRAME_LEFT - picture_side) / PIXEL_X : 0.0f;
    set_projection(gfx_float(viewport[0]), gfx_float(viewport[1]),
                   gfx_float(viewport[3]) - (float)state->offset_x + shift, gfx_float(viewport[4]) - (float)state->offset_y,
                   gfx_float(viewport[2]), gfx_float(viewport[5]), stretch);
    scissor_for(stretch == 1.0f && (gfx.xf_register[0x26] & 1) && span_draw != 2 && !span_edges && !span_whole && !span_glow &&
                        !anchored && !sides_on
                    ? FRAME_LEFT
                    : picture_side);
    set_transform();

    if (state->logic >= 0) {
        if (pixel_changed(PIXEL_BLEND, 1u << 16 | (unsigned)logic[state->logic & 15]))
            C3D_ColorLogicOp(logic[state->logic & 15]);
    } else {
        if (state->subtract) equation = GPU_BLEND_REVERSE_SUBTRACT, dest = GPU_ONE;
        else if (state->blend) source = blend_factor(state->source_factor, 1), dest = blend_factor(state->dest_factor, 0);
        set_blend(equation, source, dest);
    }
    alpha_compare(state);
    if (state->color_write) mask |= GPU_WRITE_RED | GPU_WRITE_GREEN | GPU_WRITE_BLUE;
    if (state->alpha_write && state->frame_has_alpha) mask |= GPU_WRITE_ALPHA;
    if (state->depth_test && state->depth_write) mask |= GPU_WRITE_DEPTH;
    static const GPU_TESTFUNC reversed[8] = {GPU_NEVER, GPU_GREATER, GPU_EQUAL, GPU_GEQUAL,
                                             GPU_LESS, GPU_NOTEQUAL, GPU_LEQUAL, GPU_ALWAYS};
    depth = state->depth_test ? (reverse_z ? reversed : compare)[state->depth_function & 7] : GPU_ALWAYS;
    {   /* SOAL_PICA_FLAT_DEPTH=0 (a measuring aid): flat draws (an orthographic projection) pass the depth test */
        static int flat_depth = -1;
        if (flat_depth < 0) flat_depth = port_setting_number("SOAL_PICA_FLAT_DEPTH", 1) != 0;
        if (!flat_depth && (gfx.xf_register[0x26] & 1)) depth = GPU_ALWAYS;
    }
    if (stencil_mode == NM_STENCIL_CLEAR || stencil_mode == NM_STENCIL_VOLUMES) {
        GPU_STENCILOP op = GPU_STENCIL_KEEP;
        mask &= ~(unsigned)GPU_WRITE_COLOR;
        if (stencil_mode == NM_STENCIL_CLEAR) {
            mask &= ~(unsigned)GPU_WRITE_DEPTH;
            depth = GPU_ALWAYS;
        } else if (state->logic < 0 && state->subtract) {
            op = GPU_STENCIL_INCR;
        } else if (state->logic < 0 && state->blend && state->source_factor == 1 && state->dest_factor == 1) {
            op = GPU_STENCIL_DECR;
        }
        set_depth(stencil_mode == NM_STENCIL_CLEAR || state->depth_test, depth, mask);
        set_stencil(stencil_mode, op);
    } else {
        set_depth(state->depth_test, depth, mask);
        set_stencil(stencil_mode, GPU_STENCIL_KEEP);
    }
    /* The console's front faces go clockwise on its screen; citro3d's examples keep faces that go
     * counter-clockwise on the 3DS's screen with GPU_CULL_BACK_CCW. So culling the console's back faces
     * (its mode 1) is culling those that go counter-clockwise on a picture shown the right way round:
     * GPU_CULL_FRONT_CCW; the other way round when the picture is mirrored once or SOAL_PICA_CULL=-1. */
    cull_all = 0;
    if (state->cull == 0 || cull_setting == 0) {
        set_cull(GPU_CULL_NONE);
    } else if (state->cull == 3) {
        cull_all = 1;
    } else {
        int counter_clockwise = ((state->cull == 1) != mirrored) != (cull_setting < 0);
        set_cull(counter_clockwise ? GPU_CULL_FRONT_CCW : GPU_CULL_BACK_CCW);
    }
    set_fog(state, &env_slots[slot]);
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
           ambsel_at, litmask_at, dsel_at, lights_at, anylight_at;
static uint32_t lighting_control, lights_checked;
static uint32_t light_clock[LIGHTS];
static uint8_t light_source[LIGHTS], light_attenuated[LIGHTS];
static int light_count = -1, light_enabled = -1;
static unsigned light_layout;
static uint32_t slot_words[SLOTS][21];
static uint32_t final_input[7], final_projection_stamp;
static C3D_Mtx final_projection;
static float uniform_value[C3D_FVUNIF_COUNT][4];
static uint8_t uniform_known[C3D_FVUNIF_COUNT];
static int slot_count;
static uint8_t slot_owner[SLOTS];
static unsigned batch_slots;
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
    batch_slots = 0;
    memset(slot_of_matrix, -1, sizeof slot_of_matrix);
}

/* Palette rows can be written without a draw boundary when no pending vertex uses their slot. */
static void uniform_row(int at, float x, float y, float z, float w, int palette)
{
    const float value[4] = {x, y, z, w};
    if (grouped && uniform_known[at] && !memcmp(uniform_value[at], value, sizeof value)) return;
    if (!palette) change_state();
    C3D_FVUnifSet(GPU_VERTEX_SHADER, at, x, y, z, w);
    memcpy(uniform_value[at], value, sizeof value);
    uniform_known[at] = 1;
}

/* The slot of matrix index m, given one now if need be; -1 when the palette is full. */
static int matrix_slot(unsigned m, int reuse)
{
    const uint32_t *p = &gfx.xf_memory[m * 4], *n = &gfx.xf_memory[0x400 + 3 * (m & 31)];
    int s = slot_of_matrix[m & 63], k;

    if (s >= 0) {
        if (slot_checked[m & 63] == gfx.xf_clock) {
            batch_slots |= 1u << s;
            return s;
        }
        if ((stamp_of(m * 4, 12) <= slot_clock[s] && stamp_of(0x400 + 3 * (m & 31), 9) <= slot_clock[s]) ||
            (grouped && !memcmp(slot_words[s], p, 12 * sizeof *p) &&
             !memcmp(slot_words[s] + 12, n, 9 * sizeof *n))) {
            slot_checked[m & 63] = gfx.xf_clock;
            batch_slots |= 1u << s;
            return s;
        }
    }
    if (!reuse || s < 0 || (batch_slots >> s & 1)) {
        if (slot_count < SLOTS) {
            s = slot_count++;
            slot_owner[s] = (uint8_t)m;
        } else {
            unsigned free_slots = ((1u << SLOTS) - 1) & ~batch_slots;
            if (!reuse || !free_slots) return -1;
            s = __builtin_ctz(free_slots);
        }
    }
    if (slot_of_matrix[slot_owner[s]] == s) slot_of_matrix[slot_owner[s]] = -1;
    slot_owner[s] = (uint8_t)m;
    batch_slots |= 1u << s;
    memcpy(slot_words[s], p, 12 * sizeof *p);
    memcpy(slot_words[s] + 12, n, 9 * sizeof *n);
    for (k = 0; k < 3; k++) {
        uniform_row(m_at[k] + s, gfx_float(p[4 * k]), gfx_float(p[4 * k + 1]),
                    gfx_float(p[4 * k + 2]), gfx_float(p[4 * k + 3]), 1);
        uniform_row(n_at[k] + s, gfx_float(n[3 * k]), gfx_float(n[3 * k + 1]), gfx_float(n[3 * k + 2]), 0.0f, 1);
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
        if (grouped && light_clock[count] && light_source[count] == light && light_attenuated[count] == attenuate &&
            stamp_of(0x603 + 16 * light, 13) <= light_clock[count]) {
            count++;
            continue;
        }
        light_clock[count] = gfx.xf_clock;
        light_source[count] = (uint8_t)light;
        light_attenuated[count] = (uint8_t)attenuate;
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
            uniform_row(lpos_at + count, pos[0], pos[1], pos[2], k[0], 0);
        }
        uniform_row(ldir_at + count, gfx_float(w[13]), gfx_float(w[14]), gfx_float(w[15]), k[1], 0);
        if (pica_debug == 4) uniform_row(lcol_at + count, 255.0f, 255.0f, 255.0f, 255.0f, 0);
        else uniform_row(lcol_at + count, color[0], color[1], color[2], color[3], 0);
        uniform_row(latt_at + count, a[0], a[1], a[2], k[2], 0);
        if (check) {
            float *q[4] = {mirror.lpos[count], mirror.ldir[count], mirror.lcol[count], mirror.latt[count]};
            for (i = 0; i < 3; i++) q[0][i] = gfx_float(w[10 + i]), q[1][i] = gfx_float(w[13 + i]), q[3][i] = a[i];
            q[0][3] = k[0], q[1][3] = k[1], q[3][3] = k[2];
            memcpy(q[2], color, sizeof color);
        }
        count++;
    }
    mirror.lights = count, mirror.any = count > 0 && (lighting_control & 2);
    {
        int limit = count > 0 && pica_debug != 3 ? count - 1 : 0;
        int enabled = mirror.any && pica_debug != 2;
        if (!grouped || light_count != limit) {
            change_state();
            C3D_IVUnifSet(GPU_VERTEX_SHADER, lights_at, limit, 0, 1, 0);
            light_count = limit;
        }
        if (!grouped || light_enabled != enabled) {
            change_state();
            C3D_BoolUnifSet(GPU_VERTEX_SHADER, anylight_at, enabled);
            light_enabled = enabled;
        }
    }
    look();
    lights_checked = gfx.xf_light_stamp > gfx.xf_floor ? gfx.xf_light_stamp : gfx.xf_floor;
    light_layout = mask | (unsigned)attenuate << 8 | (lighting_control & 2) << 8;
}

static void set_final_projection(void)
{
    uint32_t p[7];
    C3D_Mtx console, out;

    memcpy(p, &gfx.xf_register[0x20], sizeof p);
    p[6] &= 1;
    if (grouped && final_projection_stamp == projection_stamp && !memcmp(final_input, p, sizeof p)) return;

    Mtx_Zeros(&console);
    console.r[0].x = gfx_float(p[0]);
    console.r[1].y = gfx_float(p[2]);
    console.r[2].z = gfx_float(p[4]);
    console.r[2].w = gfx_float(p[5]);
    if (p[6]) {
        console.r[0].w = gfx_float(p[1]);
        console.r[1].w = gfx_float(p[3]);
        console.r[3].w = 1.0f;
    } else {
        console.r[0].z = gfx_float(p[1]);
        console.r[1].z = gfx_float(p[3]);
        console.r[3].z = -1.0f;
    }
    if (!reverse_z) { /* z + w, as `projection` takes it (set_projection) */
        console.r[2].z += console.r[3].z;
        console.r[2].w += console.r[3].w;
    }
    Mtx_Multiply(&out, &projection, &console);
    if (!grouped || !final_projection_stamp || memcmp(&final_projection, &out, sizeof out)) {
        change_state();
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, final_at, &out);
        final_projection = out;
    }
    final_projection_stamp = projection_stamp;
    memcpy(final_input, p, sizeof p);
}

/* After apply_state's environment (ras_channel, units): whether the shader can do this state's transform
 * and lighting, and its uniforms when it can. The console's projection (GXSetProjection: six numbers and
 * the type) times the PICA's (set_projection) takes view space to the PICA's clip space. */
static void set_transform(void)
{
    unsigned channel = (unsigned)ras_channel, channels = lit_xf[0x09] & 3, mask = 0, light;
    uint32_t color = lit_xf[0x0E + channel], alpha = lit_xf[0x10 + channel];
    int color_lit = channel < channels && (color & 2), alpha_lit = channel < channels && (alpha & 2), u, count = 0;
    float material[4], ambient[4], fn;
    unsigned layout;

    gpu_ok = 0;
    if (!gpu_transform) return;
    /* 2D (an orthographic projection): the CPU's. Its layers lie a ten-thousandth apart at a distance of 100 (the
     * battle HUD's sprites at z 99.9998 and 99.9997 under a matrix that takes 100 away), a difference the shader's
     * 24-bit floats round away from the positions before any matrix (one step at 100 is 2^-10): the command ring was
     * drawn over the weapon's colour selector. Their few vertices cost little on the CPU, whose z + w keeps them apart
     * (set_projection). */
    if (gfx.xf_register[0x26] & 1) return;
    /* the alpha lit with other lights or functions than the colour: the CPU's */
    if (color_lit && alpha_lit && (color & 0x7FBC) != (alpha & 0x7FBC)) return;
    lighting_control = color_lit ? color : alpha_lit ? alpha : 0;
    if (color_lit || alpha_lit) mask = light_mask(lighting_control);
    for (light = 0; light < 8; light++) count += (int)(mask >> light & 1);
    if (count > LIGHTS) return;
    for (u = 0; u < unit_count; u++) { /* coordinates made from a lit colour: the CPU's */
        unsigned type = lit_xf[0x40 + units[u].coord] >> 4 & 7;
        if (type == 2 || type == 3) return;
    }

    set_final_projection();
    {
        int mat_rgb = 1, mat_a = 1, amb_rgb = 0, amb_a = 0, k;
        int lit_rgb = color_lit && pica_debug != 1, lit_a = alpha_lit && pica_debug != 1;
        if (channel < channels) {
            unpack(lit_xf[0x0C + channel], material);
            unpack(lit_xf[0x0A + channel], ambient);
            mat_rgb = (color & 1) != 0, mat_a = (alpha & 1) != 0;
            amb_rgb = (color & 0x40) != 0, amb_a = (alpha & 0x40) != 0;
        } else {
            memset(material, 0, sizeof material);
            memset(ambient, 0, sizeof ambient);
        }
        if (grouped && !check) {
            if (!lit_rgb) amb_rgb = 0;
            if (!lit_a) amb_a = 0;
            for (k = 0; k < 4; k++) {
                if (k < 3 ? mat_rgb : mat_a) material[k] = 0;
                if (k < 3 ? amb_rgb || !lit_rgb : amb_a || !lit_a) ambient[k] = 0;
            }
        }
        if (pica_debug == 5) {
            uniform_row(matreg_at, 255, 255, 255, 255, 0);
            uniform_row(matsel_at, 0, 0, 0, 0, 0);
        } else {
            uniform_row(matreg_at, material[0], material[1], material[2], material[3], 0);
            uniform_row(matsel_at, mat_rgb, mat_rgb, mat_rgb, mat_a, 0);
        }
        uniform_row(ambreg_at, ambient[0], ambient[1], ambient[2], ambient[3], 0);
        uniform_row(ambsel_at, amb_rgb, amb_rgb, amb_rgb, amb_a, 0);
        uniform_row(litmask_at, lit_rgb, lit_rgb, lit_rgb, lit_a, 0);
    }
    fn = (float)(lighting_control >> 7 & 3);
    uniform_row(dsel_at, fn == 1.0f || fn == 3.0f, fn == 2.0f, fn == 0.0f,
                (lighting_control >> 9 & 1) && (lighting_control >> 10 & 1), 0);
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
    layout = mask | (lighting_control >> 9 & 1) << 8 | (lighting_control & 2) << 8;
    if (!grouped || light_count < 0 || layout != light_layout) upload_lights();
    gpu_ok = 1;
}

/* -- fog ------------------------------------------------------------------------------------------------------ */

/* The console's fog (GXSetFog; gfx_raster.c fog() does it in software): the amount before its curve is e - c clamped to
 * 0..1, with e = a 2^24 / (magnitude - (depth >> shift)), or a depth / 2^24 for the orthographic kind. Here the shader
 * gives each vertex that amount in the coordinates of a ramp texture of the curve (256 texels, linear, clamped at its
 * edges), unit 2 samples it, and a combiner stage after the environment's mixes the colour with the fog's by it (the
 * alpha left as it was). The console's depth is -z / w of the PICA's clip space, and under the console's projection z
 * and w are affine in view space, z = alpha w + beta when it is a perspective one (w = 1 for an orthographic one); so e
 * is a ratio of two affine functions of z alone, whose coefficients are made here in double precision: far away the
 * denominator is a small difference, which the PICA's 24-bit floats would lose. The shader makes it per vertex and the
 * PICA interpolates it, so within a triangle long in depth it is not the console's per-pixel value. Draws whose
 * environment takes all three units (the sky map's clouds and sea: one texture at two coordinates and another) carry the
 * amount in the vertices' colour alpha instead, when no stage reads it: the shader makes the curve per vertex
 * (fog_bools), and the stage mixes by that alpha. Draws with neither a unit nor that alpha free, or all six stages
 * taken, go without fog (counted). SOAL_PICA_FOG=0 turns it off; SOAL_PICA_FOG_COLOUR=0 leaves the second way out. (A
 * first form stopped the console at its first fogged draw: see the shader's note on the coordinate's clamp.) */
enum { FOG_RAMP = 1, FOG_COLOUR = 2, FOG_REV = 4, FOG_SQ = 8, FOG_EXP = 16, FOG_FLIP = 32 }; /* the shader's bools */
static int fog_setting = 1, fog_colour_setting = 1, fog_cutting = 1, fog_at = -1, fog_bool_at[6] = {-1, -1, -1, -1, -1, -1};
static int fog_bool;  /* a fog stage after the environment's */
static int fog_bools; /* the shader's fog bools as set, FOG_* */
static C3D_Tex fog_ramp[8];
static int8_t fog_ramp_made[8]; /* 1 made, -1 could not be */
static uint32_t fog_draws, fog_missed, fog_coloured;

/* The curve of fog type t (GX_FOG_LIN 2, EXP 4, EXP2 5, REVEXP 6, REVEXP2 7; the others are taken as linear). */
static int fog_curve(int type)
{
    return type >= 4 ? type & 7 : 2;
}

static void fog_init(void)
{
    static const int curves[5] = {2, 4, 5, 6, 7};
    int c, i;

    fog_setting = port_setting_number("SOAL_PICA_FOG", 1) != 0;
    fog_colour_setting = port_setting_number("SOAL_PICA_FOG_COLOUR", 1) != 0;
    fog_cutting = port_setting_number("SOAL_PICA_FOG_CUTS", 1) != 0;
    second_setting = port_setting_number("SOAL_PICA_SECOND", 1) != 0;
    idiom_setting = (int)port_setting_number("SOAL_PICA_IDIOMS", 1);
    for (c = 0; c < 6; c++) {
        if (fog_bool_at[c] >= 0) C3D_BoolUnifSet(GPU_VERTEX_SHADER, fog_bool_at[c], false);
        else if (c == 0) fog_setting = 0;
        else fog_colour_setting = 0;
    }
    fog_bool = fog_bools = 0;
    if (!fog_setting || fog_at < 0) {
        fog_setting = 0;
        return;
    }
    for (c = 0; c < 5; c++) {
        int type = curves[c];
        C3D_Tex *t = &fog_ramp[type];
        uint8_t *d;
        if (fog_ramp_made[type]) continue;
        if (!C3D_TexInit(t, 256, 8, GPU_L8)) {
            fog_ramp_made[type] = -1;
            continue;
        }
        d = (uint8_t *)t->data;
        for (i = 0; i < 256 * 8; i++) { /* tiles of 8x8 from left to right, each in the PICA's Z order */
            int j = i & 63, x = (i >> 6) * 8 + ((j & 1) | (j >> 1 & 2) | (j >> 2 & 4));
            float a = (float)x / 255.0f;
            switch (type) {
            case 4: a = 1.0f - powf(2.0f, -8.0f * a); break;
            case 5: a = 1.0f - powf(2.0f, -8.0f * a * a); break;
            case 6: a = powf(2.0f, -8.0f * (1.0f - a)); break;
            case 7: a = powf(2.0f, -8.0f * (1.0f - a) * (1.0f - a)); break;
            default: break;
            }
            d[i] = (uint8_t)(a * 255.0f + 0.5f);
        }
        GSPGPU_FlushDataCache(d, 256 * 8);
        C3D_TexSetFilter(t, GPU_LINEAR, GPU_LINEAR);
        C3D_TexSetWrap(t, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
        fog_ramp_made[type] = 1;
    }
}

/* The shader's fog row for the state (q, p, s, r: the ramp's coordinate, or with `amount` the amount before the curve,
 * is (p + q z) / (r + s z)); 0 when there is none. Under a perspective projection and the usual kind the row is scaled so
 * that the amount is slope w / (1 + bend w) - c, the bend next to nothing (it is where GXSetFog's numbers are rounded):
 * nearly affine in view space, so the PICA's interpolation of it is the console's value at each pixel as long as no
 * vertex's is cut short. The denominator is 1 at the eye and only reaches 0 past the far plane, where the shader keeps
 * it above 0. */
static double fog_slope, fog_bend; /* of the last row; slope 0: not that kind */

static int fog_row(const GfxState *state, float row[4], int amount)
{
    const uint32_t *p = &gfx.xf_register[0x20], *viewport = &gfx.xf_register[0x1A];
    double sz = gfx_float(viewport[2]) / 16777216.0, oz = gfx_float(viewport[5]) / 16777216.0;
    double p4 = gfx_float(p[4]), p5 = gfx_float(p[5]), a = state->fog_a, offset, scale;
    double alpha = sz * p4 - oz, beta = -sz * p5, num[2], den[2]; /* constant, z */
    int perspective = !(p[6] & 1);

    fog_slope = fog_bend = 0.0;
    if (perspective && alpha == 0.0) return 0;
    if (!state->fog_orthographic) {
        double m = (double)state->fog_magnitude / 16777216.0, k = ldexp(1.0, -state->fog_shift);
        if (perspective) { /* a / (m - k Z), Z = -z alpha / (z - beta), z = alpha w + beta */
            double eye = k * alpha * beta; /* the denominator at w 0 */
            if (eye == 0.0) return 0;
            num[0] = -a * beta / eye, num[1] = a / eye;
            den[0] = -m * beta / eye, den[1] = (m + k * alpha) / eye;
            fog_slope = a / (k * beta), fog_bend = (m + k * alpha) / (k * beta);
        } else { /* Z = -z */
            num[0] = a, num[1] = 0.0;
            den[0] = m, den[1] = k;
        }
    } else if (perspective) { /* a Z */
        num[0] = 0.0, num[1] = -a;
        den[0] = -beta / alpha, den[1] = 1.0 / alpha;
    } else {
        num[0] = 0.0, num[1] = -a;
        den[0] = 1.0, den[1] = 0.0;
    }
    /* (e - c) 255/256 + 1/512: texel i of the ramp holds the curve at i / 255; or e - c */
    scale = amount ? 1.0 : 255.0 / 256.0;
    offset = amount ? -(double)state->fog_c : (0.5 - 255.0 * (double)state->fog_c) / 256.0;
    row[0] = (float)(num[1] * scale + offset * den[1]);
    row[1] = (float)(num[0] * scale + offset * den[0]);
    row[2] = (float)den[1];
    row[3] = (float)den[0];
    return 1;
}

/* The fog's amount in the vertices' colour alpha is cut to 0..1 and curved at each vertex, so within a triangle that
 * goes on past the fog's end, or behind the eye, the interpolation would be far from the console's (the sky map's sheets
 * of cloud and sea run some 14000 units each way, the fog's end at a tenth of that: they came out hardly fogged, with a
 * line where they end). Such draws give their triangles one by one (fog_cut_count: no kept mesh, no fast draw), and
 * gfx_gl_triangle cuts each along the distances where the amount has these values, between which the curve is nearly
 * straight. The two triangles of an edge cut it at the same points. */
#define FOG_CUTS 8
static int fog_cut_count;
static float fog_cut[FOG_CUTS]; /* clip w, rising */

static void fog_cuts(const GfxState *state, int curve)
{
    static const float linear[] = {0.0f, 1.0f}, exponential[] = {0.0f, 0.05f, 0.1f, 0.17f, 0.25f, 0.4f, 0.6f, 1.0f},
                       squared[] = {0.0f, 0.1f, 0.2f, 0.3f, 0.42f, 0.55f, 0.7f, 1.0f};
    const float *at = curve == 4 || curve == 6 ? exponential : curve == 5 || curve == 7 ? squared : linear;
    int n = at == linear ? 2 : FOG_CUTS, i;

    fog_cut_count = 0;
    if (fog_slope == 0.0) return;
    for (i = 0; i < n; i++) {
        double t = curve >= 6 ? 1.0 - (double)at[n - 1 - i] : (double)at[i], e = t + state->fog_c, d = fog_slope - fog_bend * e;
        double w = d != 0.0 ? e / d : 0.0;
        if (!(w > 0.0 && w < 1.0e9) || (fog_cut_count && w <= fog_cut[fog_cut_count - 1])) continue;
        fog_cut[fog_cut_count++] = (float)w;
    }
}

/* Whether a stage of the environment reads the vertices' colour alpha. */
static int reads_primary_alpha(const Environment *e)
{
    int k, side, j;

    for (k = 0; k < e->count; k++) {
        const Combiner *cb = &e->combiner[k];
        for (side = 0; side < 2; side++) {
            GPU_COMBINEFUNC func = cb->func[side];
            int inputs = func == GPU_REPLACE ? 1 : func == GPU_INTERPOLATE || func == GPU_MULTIPLY_ADD ? 3 : 2;
            for (j = 0; j < inputs; j++) {
                int op = cb->operand[side][j];
                if (cb->source[side][j] == GPU_PRIMARY_COLOR && (side ? op <= 1 : op == 2 || op == 3)) return 1;
            }
        }
    }
    return 0;
}

/* The shader's bools for the fog's amount in the colour alpha, by the curve. */
static int fog_colour_bools(int curve)
{
    switch (curve) {
    case 4: return FOG_COLOUR | FOG_EXP | FOG_FLIP;
    case 5: return FOG_COLOUR | FOG_SQ | FOG_EXP | FOG_FLIP;
    case 6: return FOG_COLOUR | FOG_REV | FOG_EXP;
    case 7: return FOG_COLOUR | FOG_REV | FOG_SQ | FOG_EXP;
    default: return FOG_COLOUR;
    }
}

/* After apply_with's environment (e, committed) and units: the fog's stage after the environment's last, unit 2 or the
 * colour's alpha, and the shader's row, or that stage left to pass its input through. */
static void set_fog(const GfxState *state, const Environment *e)
{
    int k = e->count, on = 0, bools = 0, curve = fog_curve(state->fog_type), b;
    float row[4];

    fog_cut_count = 0;
    if (fog_setting && state->fog_type) {
        fog_draws++;
        if (k >= PICA_STAGES) {
            fog_missed++;
        } else if (unit_count < UNITS && fog_ramp_made[curve] > 0) {
            if (fog_row(state, row, 0)) on = 1, bools = FOG_RAMP;
            else fog_missed++;
        } else if (fog_colour_setting && !reads_primary_alpha(e) && fog_row(state, row, 1)) {
            on = 1, bools = fog_colour_bools(curve);
            if (fog_cutting) fog_cuts(state, curve);
            fog_coloured++;
        } else {
            fog_missed++;
        }
    }
    if (k < PICA_STAGES) {
        C3D_TexEnv env = {0};
        C3D_TexEnvInit(&env);
        if (on) {
            C3D_TexEnvSrc(&env, C3D_RGB, GPU_CONSTANT, GPU_PREVIOUS,
                          bools & FOG_RAMP ? GPU_TEXTURE2 : GPU_PRIMARY_COLOR);
            if (!(bools & FOG_RAMP)) {
                C3D_TexEnvOpRgb(&env, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA);
            }
            C3D_TexEnvFunc(&env, C3D_RGB, GPU_INTERPOLATE);
            C3D_TexEnvColor(&env, GFX_RGBA(state->fog_color[0], state->fog_color[1], state->fog_color[2], 255));
        } else if (grouped) {
            C3D_TexEnvColor(&env, 0); /* as commit leaves a stage past the environment's */
        }
        if (!grouped || !(tev_known >> k & 1) || memcmp(&emitted_tev[k], &env, sizeof env)) {
            change_state();
            *C3D_GetTexEnv(k) = emitted_tev[k] = env;
            tev_known |= 1u << k;
        }
    }
    if (bools & FOG_RAMP) {
        uint32_t mark = 0xFFFFFF00u | (uint32_t)curve; /* no texture's upload number */
        if (!grouped || !(unit_known >> 2 & 1) || unit_upload[2] != mark) {
            change_state();
            unit_known |= 1u << 2;
            unit_upload[2] = mark;
            unit_texture[2] = fog_ramp[curve];
            C3D_TexBind(2, &unit_texture[2]);
            texture_changed = 1;
        }
    }
    if (on) uniform_row(fog_at, row[0], row[1], row[2], row[3], 0);
    if (fog_bools != bools) {
        change_state();
        for (b = 0; b < 6; b++) {
            if ((fog_bools ^ bools) >> b & 1) C3D_BoolUnifSet(GPU_VERTEX_SHADER, fog_bool_at[b], (bools >> b & 1) != 0);
        }
        fog_bools = bools;
    }
    fog_bool = on;
}

static void prepare_pica(void)
{
    int changed;
    uint32_t light_stamp;

    if (!in_frame) begin_frame();
    batch_type_now();
    changed = gfx.state_changed || prepared_bp != gfx.bp_clock || gfx_state.epoch != gfx.texture_epoch || pica_native ||
              copy_outside != copy_outside_used;
    light_stamp = gfx.xf_light_stamp > gfx.xf_floor ? gfx.xf_light_stamp : gfx.xf_floor;
    if (!changed && !(gpu_ok && light_stamp != lights_checked && light_mask(lighting_control))) return;

    port_time_push(gfx.in_list ? PORT_TIME_STATE_LIST : PORT_TIME_STATE);
    state_emitted = 0;
    if (changed) apply_state();
    if (gpu_ok && light_stamp != lights_checked && light_mask(lighting_control)) upload_lights();
    /* Count preparations that wrote state. Palette allocation belongs to vertex submission. */
    if (state_emitted) port_count(PORT_COUNT_STATES, 1);
    port_time_pop();
}

/* gfx.h: asked before each draw's vertices. */
unsigned gfx_gl_gpu_draw(unsigned primitive)
{
    if (!gpu_transform || primitive > 4) { /* lines and points are widened in clip space (quad) */
        cpu_draws++;
        return 0;
    }
    prepare_pica();
    if (!gpu_ok) {
        cpu_draws++;
        return 0;
    }
    look();
    gpu_draws++;
    return 0x10000 | unit_coords;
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

/* A measuring aid (SOAL_PICA_TIMES=1): the drawing thread's draws split further, in the status's "native"
 * (native_batch but its draws), "submit" (the draws handed to citro3d) and "fast" (draw_fast but its draws). */
static int pica_times = -1;

static void pica_time_push(int kind)
{
    if (pica_times < 0) pica_times = port_setting_number("SOAL_PICA_TIMES", 0) != 0;
    if (pica_times) port_time_push(kind);
}

static void pica_time_pop(void)
{
    if (pica_times > 0) port_time_pop();
}


/* The second pass of a material lit by two channels (second_stage): the batch drawn again with the second channel's
 * lighting, a stage after the environment's (and the fog's) giving that colour with the first pass's alpha, added by
 * the blending to what the first pass left: source x factor + destination, the first pass's source factor, on the
 * pixels it wrote (depth equal when it wrote the depth), colour only. That is the console's sum before its blending
 * but for the clamp of the sum, and the fog laid over the first pass only. Left out (counted) when the vertices were
 * lit on the CPU (they carry one colour) or the pixels' state is one the sum cannot be made with. */
static void second_pass(int elements, u32 first, u32 count)
{
    unsigned blend = pixel_values[PIXEL_BLEND], depth = pixel_values[PIXEL_DEPTH], mask;
    int k = env_committed >= 0 ? env_slots[env_committed].count + (fog_bool ? 1 : 0) : PICA_STAGES;
    int channel = ras_channel, emitted = state_emitted;
    C3D_TexEnv env = {0};

    if (batch_cpu_colours) {
        second_cpu++;
        return;
    }
    if (k >= PICA_STAGES || !(pixel_known >> PIXEL_BLEND & 1) || !(pixel_known >> PIXEL_DEPTH & 1) || blend >> 16 || (blend >> 8 & 0xFF) != GPU_BLEND_ADD ||
        stencil_mode != NM_STENCIL_OFF) {
        second_other++;
        return;
    }
    ras_channel = second_channel - 1;
    set_transform();
    if (!gpu_ok) {
        second_other++;
    } else {
        C3D_TexEnvInit(&env);
        C3D_TexEnvSrc(&env, C3D_RGB, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR, GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(&env, C3D_RGB, GPU_REPLACE);
        *C3D_GetTexEnv(k) = env;
        C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, (GPU_BLENDFACTOR)(blend >> 4 & 15), GPU_ONE,
                       (GPU_BLENDFACTOR)(blend >> 4 & 15), GPU_ONE);
        mask = depth & 0xFF;
        C3D_DepthTest(depth >> 12 & 1, (depth >> 12 & 1) && (mask & GPU_WRITE_DEPTH) ? GPU_EQUAL
                                                                                     : (GPU_TESTFUNC)(depth >> 8 & 15),
                      (GPU_WRITEMASK)(mask & (GPU_WRITE_RED | GPU_WRITE_GREEN | GPU_WRITE_BLUE)));
        if (elements) EYE_DRAW(C3D_DrawElements(GPU_TRIANGLES, (int)count, C3D_UNSIGNED_SHORT, indices + first));
        else EYE_DRAW(C3D_DrawArrays(GPU_TRIANGLES, (int)first, (int)count));
        *C3D_GetTexEnv(k) = emitted_tev[k];
        C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, (GPU_BLENDFACTOR)(blend >> 4 & 15), (GPU_BLENDFACTOR)(blend & 15),
                       (GPU_BLENDFACTOR)(blend >> 4 & 15), (GPU_BLENDFACTOR)(blend & 15));
        C3D_DepthTest(depth >> 12 & 1, (GPU_TESTFUNC)(depth >> 8 & 15), (GPU_WRITEMASK)mask);
        second_passes++;
    }
    ras_channel = channel;
    set_transform();
    state_emitted = emitted;
}

void gfx_gl_flush(void)
{
    int elements = index_used != batch_index;
    u32 first, count, made = vertex_used - batch_start;

    if (!in_frame || vertex_used == batch_start) return;
    if (mesh_bound) bind_window();
    pica_time_push(PORT_TIME_VERTICES);
    if (elements) {
        first = batch_index, count = index_used - batch_index;
        EYE_DRAW(C3D_DrawElements(GPU_TRIANGLES, (int)(index_used - batch_index), C3D_UNSIGNED_SHORT,
                                  indices + batch_index));
        gfx.triangles += (index_used - batch_index) / 3;
        batch_index = index_used;
    } else {
        first = batch_start - window, count = vertex_used - batch_start;
        EYE_DRAW(C3D_DrawArrays(GPU_TRIANGLES, (int)(batch_start - window), (int)(vertex_used - batch_start)));
        gfx.triangles += (vertex_used - batch_start) / 3;
    }
    if (second_channel) {
        batch_start = vertex_used; /* a flush from the pass's setters has nothing left to draw */
        second_pass(elements, first, count);
    }
    batch_cpu_colours = 0;
    pica_time_pop();
    port_count(PORT_COUNT_DRAWS, 1);
    port_count(PORT_COUNT_VERTICES, made);
    batch_start = vertex_used;
    batch_slots = 0;
    if (gpuCmdBufOffset >= split_at) {
        flush_buffers();
        C3D_FrameSplit(GX_CMDLIST_FLUSH);
        if (++splits == MAX_FRAME_SPLITS) split_at = UINT32_MAX;
    }
}

static void put_in(const GfxVertex *v, int slot)
{
    PicaVertex *out = &vertices[vertex_used++];
    const float *color = v->color[ras_channel];
    int u;

    out->position[0] = v->x, out->position[1] = v->y, out->position[2] = v->z;
    if (v->untransformed) {
        out->position[3] = (float)slot;
        memcpy(out->normal, v->normal, sizeof v->normal);
        out->normal[3] = 1.0f;
    } else {
        if (!reverse_z) out->position[2] = v->z + v->w; /* set_projection */
        else if (gfx.xf_register[0x26] & 1)
            out->position[2] = gfx_layer_z(v->z, gfx_float(gfx.xf_register[0x1C]), gfx_float(gfx.xf_register[0x1F]));
        out->position[3] = v->w;
        memset(out->normal, 0, sizeof out->normal);
        batch_cpu_colours = 1;
    }
    memcpy(out->color, color, sizeof out->color);
    for (u = 0; u < UNITS; u++) {
        if (u < unit_count) {
            const float *coord = v->tex[units[u].coord];
            float q = coord[2] != 0.0f ? coord[2] : 1.0f;
            UNIT_ST(out->st[u], &units[u], coord[0] / q, coord[1] / q);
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
    slot[0] = matrix_slot(a->matrix, grouped), slot[1] = slot[0] >= 0 ? matrix_slot(b->matrix, grouped) : -1;
    slot[2] = slot[1] >= 0 ? matrix_slot(c->matrix, grouped) : -1;
    if (slot[2] >= 0) return;
    gfx_gl_flush();
    reset_palette();
    palette_flushes++;
    slot[0] = matrix_slot(a->matrix, grouped), slot[1] = matrix_slot(b->matrix, grouped), slot[2] = matrix_slot(c->matrix, grouped);
}

static void drop_triangles(unsigned count)
{
    static uint32_t told_frame;
    if (told_frame != frames) {
        told_frame = frames;
        port_log("PICA: frame %lu drops triangles: %lu of %lu vertices used, command buffer %.0f%% full",
                 (unsigned long)frames, (unsigned long)vertex_used, (unsigned long)vertex_limit,
                 command_words() * (100.0f / COMMAND_WORDS));
    }
    dropped += count;
}

/* Room for `count` more vertices in the frame, 0 when it is full. When they would run past the window the
 * attribute buffer is bound at, the batch so far is drawn and the window starts at the next vertex. */
static int room_for(uint32_t count)
{
    if (count > vertex_limit - vertex_used) return 0;
    if (vertex_used + count - window > WINDOW_VERTICES) {
        gfx_gl_flush();
        window = vertex_used;
        bind_window();
    }
    return 1;
}

static void triangle_in(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c);

/* A corner of a triangle to cut: the console's clip x and y, and w, the distance before the eye. */
typedef struct FogCorner {
    GfxVertex v;
    float x, y, w;
} FogCorner;

static void fog_corner(FogCorner *o, const GfxVertex *v)
{
    const uint32_t *m = &gfx.xf_memory[(v->matrix & 63) * 4], *p = &gfx.xf_register[0x20];
    float at[3];
    int i;

    o->v = *v;
    if (!v->untransformed) {
        o->x = v->x, o->y = v->y, o->w = v->w;
        return;
    }
    for (i = 0; i < 3; i++, m += 4)
        at[i] = gfx_float(m[0]) * v->x + gfx_float(m[1]) * v->y + gfx_float(m[2]) * v->z + gfx_float(m[3]);
    o->x = gfx_float(p[0]) * at[0] + gfx_float(p[1]) * at[2];
    o->y = gfx_float(p[2]) * at[1] + gfx_float(p[3]) * at[2];
    o->w = -at[2];
}

/* The edges a corner is beyond: behind the eye, or well outside the picture (FOG_SIDE times the console's half: the wider
 * picture is 1.25 of it, an eye's shift some hundredths more). A piece whose corners share one shows nothing. */
#define FOG_SIDE 1.6f
static unsigned fog_beyond(const FogCorner *c)
{
    float side = FOG_SIDE * c->w;
    return (c->w <= 0.0f) | (c->x > side) << 1 | (c->x < -side) << 2 | (c->y > side) << 3 | (c->y < -side) << 4;
}

/* The point of the edge from `a` (nearer) to `b` at distance w. */
static void fog_between(FogCorner *o, const FogCorner *a, const FogCorner *b, float w)
{
    float t = (w - a->w) / (b->w - a->w);
    unsigned i, k;

#define FOG_MIX(field) o->field = a->field + (b->field - a->field) * t
    FOG_MIX(v.x), FOG_MIX(v.y), FOG_MIX(v.z), FOG_MIX(v.w);
    for (k = 0; k < 2; k++)
        for (i = 0; i < 4; i++) FOG_MIX(v.color[k][i]);
    for (k = 0; k < 8; k++)
        if (unit_coords >> k & 1)
            for (i = 0; i < 3; i++) FOG_MIX(v.tex[k][i]);
    for (i = 0; i < 3; i++) FOG_MIX(v.normal[i]);
    FOG_MIX(x), FOG_MIX(y);
#undef FOG_MIX
    o->v.matrix = a->v.matrix, o->v.untransformed = a->v.untransformed;
    o->w = w;
}

static void triangle_in(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c);

/* A piece as a fan, when any of it can show. */
static void fog_piece(FogCorner *const *c, int count)
{
    unsigned beyond = ~0u;
    int i;
    for (i = 0; i < count; i++) beyond &= fog_beyond(c[i]);
    if (beyond) return;
    for (i = 1; i + 1 < count; i++) triangle_in(&c[0]->v, &c[i]->v, &c[i + 1]->v);
}

/* The triangle cut at the fog's distances, the nearest piece first. 0 when it goes as it is. */
static int fog_triangle(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c)
{
    static FogCorner corner[3 + 2 * FOG_CUTS];
    FogCorner *lists[2][8], **rest = lists[0], **far = lists[1], *near[8];
    float low, high;
    int count = 3, used = 3, i, k;

    if (a->untransformed != b->untransformed || a->untransformed != c->untransformed ||
        (a->untransformed && (a->matrix != b->matrix || a->matrix != c->matrix)))
        return 0;
    fog_corner(&corner[0], a), fog_corner(&corner[1], b), fog_corner(&corner[2], c);
    if (fog_beyond(&corner[0]) & fog_beyond(&corner[1]) & fog_beyond(&corner[2])) return 1;
    low = high = corner[0].w, rest[0] = &corner[0];
    for (i = 1; i < 3; i++) {
        rest[i] = &corner[i];
        if (corner[i].w < low) low = corner[i].w;
        if (corner[i].w > high) high = corner[i].w;
    }
    if (high <= fog_cut[0] || low >= fog_cut[fog_cut_count - 1]) return 0;
    for (k = 0; k < fog_cut_count; k++) {
        float w = fog_cut[k];
        FogCorner **swap = rest;
        int nears = 0, fars = 0;
        if (w <= low) continue;
        if (w >= high) break;
        for (i = 0; i < count; i++) {
            FogCorner *p = rest[i], *q = rest[i + 1 == count ? 0 : i + 1];
            if (p->w <= w) near[nears++] = p;
            if (p->w >= w) far[fars++] = p;
            if ((p->w < w && q->w > w) || (p->w > w && q->w < w)) {
                fog_between(&corner[used], p->w < q->w ? p : q, p->w < q->w ? q : p, w);
                near[nears++] = far[fars++] = &corner[used++];
            }
        }
        fog_piece(near, nears);
        rest = far, far = swap, count = fars;
        if (count < 3) return 1;
    }
    fog_piece(rest, count);
    return 1;
}

void gfx_gl_triangle(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c)
{
    prepare_pica();
    if (cull_all) return;
    if (fog_cut_count && fog_triangle(a, b, c)) return;
    triangle_in(a, b, c);
}

static void triangle_in(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c)
{
    int slot[3] = {0, 0, 0};

    if (command_words() > COMMAND_LIMIT || !room_for(3)) {
        drop_triangles(1);
        return;
    }
    if (a->untransformed) slots_of(a, b, c, slot);
    if (index_used != batch_index) {
        indices[index_used++] = (uint16_t)(vertex_used - window);
        indices[index_used++] = (uint16_t)(vertex_used - window + 1);
        indices[index_used++] = (uint16_t)(vertex_used - window + 2);
    }
    put_in(a, slot[0]), put_in(b, slot[1]), put_in(c, slot[2]);
}

/* A draw's layout fixes the offsets in both streams. Only attributes the shader or a
 * texture generator reads need decoding, but every indexed attribute occupies its space. */
typedef struct FastAttribute FastAttribute;
typedef const uint8_t *(*FastIndex)(const FastAttribute *, const uint8_t *);
typedef void (*FastNumber)(const FastAttribute *, const uint8_t *, float *);

struct FastAttribute {
    FastIndex index;
    FastNumber number;
    unsigned offset, bytes, count;
    uint32_t base, stride;
    float scale;
    int copied;
};

typedef struct FastStreams {
    unsigned vertex, indexed;
    int copied;
} FastStreams;

static const uint8_t *fast_index8(const FastAttribute *attr, const uint8_t *p)
{
    return gfx_ram(attr->base + p[0] * attr->stride, attr->bytes);
}

static const uint8_t *fast_index16(const FastAttribute *attr, const uint8_t *p)
{
    return gfx_ram(attr->base + be16(p) * attr->stride, attr->bytes);
}

static const uint8_t *fast_source(const FastAttribute *attr, const uint8_t *p, const uint8_t *copy)
{
    if (!attr->bytes) return NULL;
    if (attr->copied) return copy + attr->offset;
    p += attr->offset;
    return attr->index ? attr->index(attr, p) : p;
}

static void fast_float(const FastAttribute *attr, const uint8_t *p, float *out)
{
    unsigned i;
    for (i = 0; i < attr->count; i++) out[i] = gfx_float(be32(p + 4 * i));
}

static void fast_s8(const FastAttribute *attr, const uint8_t *p, float *out)
{
    unsigned i;
    for (i = 0; i < attr->count; i++) out[i] = (float)(int8_t)p[i] * attr->scale;
}

static void fast_s16(const FastAttribute *attr, const uint8_t *p, float *out)
{
    unsigned i;
    for (i = 0; i < attr->count; i++) out[i] = (float)(int16_t)be16(p + 2 * i) * attr->scale;
}

static void fast_u16(const FastAttribute *attr, const uint8_t *p, float *out)
{
    unsigned i;
    for (i = 0; i < attr->count; i++) out[i] = (float)be16(p + 2 * i) * attr->scale;
}

static void fast_offsets(FastAttribute *attr, FastStreams *stream, unsigned how, unsigned array,
                         unsigned bytes, unsigned direct, unsigned indices_per_vertex)
{
    attr->bytes = bytes;
    attr->offset = stream->vertex;
    if (how == GFX_VTX_DIRECT) {
        stream->vertex += direct;
    } else {
        stream->vertex += indices_per_vertex * (how == GFX_VTX_INDEX8 ? 1 : 2);
        if (stream->copied) {
            attr->copied = 1;
            attr->offset = stream->indexed;
            stream->indexed += bytes;
        } else {
            attr->index = how == GFX_VTX_INDEX8 ? fast_index8 : fast_index16;
            attr->base = gfx.array_base[array];
            attr->stride = gfx.array_stride[array];
        }
    }
}

static int fast_number(FastAttribute *attr, FastStreams *stream, unsigned how, unsigned array,
                       unsigned type, unsigned count, unsigned width, unsigned indices_per_vertex, float scale)
{
    unsigned size;
    if (!how) return 1;
    switch (type) {
    case 1: attr->number = fast_s8; size = 1; break;
    case 2: attr->number = fast_u16; size = 2; break;
    case 3: attr->number = fast_s16; size = 2; break;
    case 4: attr->number = fast_float; size = 4; break;
    default: return 0;
    }
    attr->count = count;
    attr->scale = scale;
    fast_offsets(attr, stream, how, array, size * count, size * width, indices_per_vertex);
    return 1;
}

typedef struct FastGenerator {
    const uint32_t *matrix, *post;
    int matrix_byte;
    unsigned row;
    int input_stq, output_stq, normalize;
} FastGenerator;

typedef struct FastLayout {
    FastAttribute pos, nrm, color, tex[UNITS];
    FastGenerator gen[UNITS];
    unsigned indexed_stride, tex_count, matrix;
    int matrix_byte, rgba;
} FastLayout;

static unsigned default_matrix(unsigned i)
{
    return (i < 5 ? gfx.matrix_index_a >> (6 * i) : gfx.matrix_index_b >> (6 * (i - 5))) & 63;
}

static int fast_layout(FastLayout *fast, const GfxLayout *layout, int copied)
{
    FastStreams stream = {0, 0, copied};
    FastAttribute color[2] = {0}, tex[8] = {0};
    int matrix_byte[9], tex_slot[8];
    unsigned i;

    for (i = 0; i < 9; i++) matrix_byte[i] = layout->matrix[i] ? (int)stream.vertex++ : -1;
    if (!fast_number(&fast->pos, &stream, layout->pos, 0, layout->pos_type, layout->pos_count,
                     layout->pos_count, 1, layout->pos_scale) ||
        !fast_number(&fast->nrm, &stream, layout->nrm, 1, layout->nrm_type, 3, layout->nrm_count,
                     layout->nrm_count == 9 && layout->nrm_index3 ? 3 : 1, layout->nrm_scale)) return 0;
    for (i = 0; i < 2; i++) {
        unsigned bytes;
        if (!layout->col[i]) continue;
        if (layout->col_type[i] == 1) bytes = 3; /* RGB8 */
        else if (layout->col_type[i] == 2 || layout->col_type[i] == 5) bytes = 4; /* RGBX8 or RGBA8 */
        else return 0;
        fast_offsets(&color[i], &stream, layout->col[i], 2 + i, bytes, bytes, 1);
    }
    for (i = 0; i < 8; i++) {
        tex_slot[i] = -1;
        if (layout->tex[i] && layout->tex_type[i] < 2) return 0;
        if (!fast_number(&tex[i], &stream, layout->tex[i], 4 + i, layout->tex_type[i], layout->tex_count[i],
                         layout->tex_count[i], 1, layout->tex_scale[i])) return 0;
    }
    for (i = 0; i < (unsigned)unit_count; i++) {
        unsigned coord = (unsigned)units[i].coord;
        uint32_t info = gfx.xf_register[0x40 + coord], post = gfx.xf_register[0x50 + coord];
        unsigned type = info >> 4 & 7, row = info >> 7 & 31;
        FastGenerator *gen = &fast->gen[i];

        if (coord >= (gfx.xf_register[0x3F] & 15) || type == 2 || type == 3) return 0;
        if (row >= 5 && row <= 12) {
            unsigned source = row - 5;
            if (tex_slot[source] < 0) {
                tex_slot[source] = (int)fast->tex_count;
                fast->tex[fast->tex_count++] = tex[source];
            }
            row = 5 + (unsigned)tex_slot[source];
        }
        gen->row = row;
        gen->matrix_byte = matrix_byte[1 + coord];
        gen->matrix = &gfx.xf_memory[default_matrix(1 + coord) * 4];
        gen->input_stq = (info >> 2 & 1) != 0;
        gen->output_stq = (info >> 1 & 1) != 0;
        if (gfx.xf_register[0x12] & 1) {
            gen->post = &gfx.xf_memory[0x500 + (post & 63) * 4];
            gen->normalize = (post >> 8 & 1) != 0;
        }
    }
    fast->color = color[ras_channel];
    fast->rgba = layout->col_type[ras_channel] == 5;
    fast->matrix = default_matrix(0);
    fast->matrix_byte = matrix_byte[0];
    fast->indexed_stride = stream.indexed;
    return stream.vertex == layout->size;
}

static inline float tex_row(const uint32_t *m, float x, float y, float z)
{
    return gfx_float(m[0]) * x + gfx_float(m[1]) * y + gfx_float(m[2]) * z + gfx_float(m[3]);
}

static void fast_vertex(PicaVertex *out, const FastLayout *fast, const uint8_t *p, const uint8_t *copy, int slot)
{
    const uint8_t *at;
    float st[UNITS][2];
    unsigned i;

    out->position[0] = out->position[1] = out->position[2] = 0.0f;
    out->position[3] = (float)slot;
    at = fast_source(&fast->pos, p, copy);
    if (at) fast->pos.number(&fast->pos, at, out->position);
    out->normal[0] = out->normal[1] = out->normal[2] = 0.0f;
    out->normal[3] = 1.0f;
    at = fast_source(&fast->nrm, p, copy);
    if (at) fast->nrm.number(&fast->nrm, at, out->normal);
    at = fast_source(&fast->color, p, copy);
    out->color[0] = at ? (float)at[0] : 255.0f;
    out->color[1] = at ? (float)at[1] : 255.0f;
    out->color[2] = at ? (float)at[2] : 255.0f;
    out->color[3] = at && fast->rgba ? (float)at[3] : 255.0f;

    for (i = 0; i < fast->tex_count; i++) {
        const FastAttribute *attr = &fast->tex[i];
        st[i][0] = st[i][1] = 0.0f;
        at = fast_source(attr, p, copy);
        if (at) attr->number(attr, at, st[i]);
    }
    for (i = 0; i < (unsigned)unit_count; i++) {
        const FastGenerator *gen = &fast->gen[i];
        const uint32_t *m = gen->matrix;
        float x = 0.0f, y = 0.0f, z = 1.0f, s, t, q;

        if (gen->row == 0 || gen->row == 1) {
            const float *v = gen->row == 0 ? out->position : out->normal;
            x = v[0], y = v[1];
            if (gen->input_stq) z = v[2];
        } else if (gen->row >= 5 && gen->row < 5 + fast->tex_count) {
            x = st[gen->row - 5][0], y = st[gen->row - 5][1];
        }
        if (gen->matrix_byte >= 0) m = &gfx.xf_memory[(p[gen->matrix_byte] & 63) * 4];
        s = tex_row(m, x, y, z);
        t = tex_row(m + 4, x, y, z);
        q = gen->output_stq ? tex_row(m + 8, x, y, z) : 1.0f;
        if (gen->post) {
            if (gen->normalize) {
                float length = sqrtf(s * s + t * t + q * q);
                if (length > 0.0f) s /= length, t /= length, q /= length;
            }
            x = tex_row(gen->post, s, t, q);
            y = tex_row(gen->post + 4, s, t, q);
            q = tex_row(gen->post + 8, s, t, q);
            s = x, t = y;
        }
        if (q != 0.0f && q != 1.0f) s /= q, t /= q;
        UNIT_ST(out->st[i], &units[i], s, t);
    }
    for (; i < UNITS; i++) out->st[i][0] = out->st[i][1] = 0.0f;
}

/* End a chunk before its next primitive would overflow the palette. The vertices a
 * strip or fan carries keep their original slots, so the next batch can index them. */
static unsigned fast_slots(int8_t slots[64], const FastLayout *fast, const uint8_t *data, unsigned stride,
                           unsigned primitive, unsigned first, unsigned count)
{
    uint8_t matrices[SLOTS], seen[64] = {0};
    unsigned used = 0, i, end = count;

    if (fast->matrix_byte < 0) {
        matrices[used++] = (uint8_t)fast->matrix;
    } else {
        const uint8_t *p = data + first * stride;
        unsigned group = primitive <= 1 ? 4 : primitive == 2 ? 3 : 1;
        if (first && primitive >= 3) {
            unsigned a = primitive == 4 ? 0 : first - 2;
            unsigned m = data[a * stride + fast->matrix_byte] & 63;
            unsigned n = data[(first - 1) * stride + fast->matrix_byte] & 63;
            matrices[used++] = (uint8_t)m, seen[m] = 1;
            if (n != m) matrices[used++] = (uint8_t)n, seen[n] = 1;
        }
        for (i = first; i < count; i += group, p += group * stride) {
            unsigned j, before = used;
            for (j = 0; j < group; j++) {
                unsigned m = p[j * stride + fast->matrix_byte] & 63;
                if (seen[m]) continue;
                if (used == SLOTS) break;
                matrices[used++] = (uint8_t)m, seen[m] = 1;
            }
            if (j != group) {
                end = i;
                used = before;
                break;
            }
        }
    }
    for (i = 0; i < used; i++) {
        int slot = matrix_slot(matrices[i], 1);
        if (slot < 0) {
            gfx_gl_flush();
            palette_flushes++;
            break;
        }
        slots[matrices[i]] = (int8_t)slot;
    }
    /* After the flush, at most SLOTS matrices remain, including the carried ones first. */
    if (i < used) {
        for (i = 0; i < used; i++) slots[matrices[i]] = (int8_t)matrix_slot(matrices[i], 1);
    }
    return end;
}

static void fast_indices(unsigned primitive, unsigned base, unsigned first, unsigned end)
{
    uint16_t *out = indices + index_used;
    unsigned i;

    if (primitive <= 1) {
        for (i = base + first; i < base + end; i += 4) {
            *out++ = (uint16_t)i, *out++ = (uint16_t)(i + 1), *out++ = (uint16_t)(i + 2);
            *out++ = (uint16_t)i, *out++ = (uint16_t)(i + 2), *out++ = (uint16_t)(i + 3);
        }
    } else if (primitive == 2) {
        for (i = base + first; i < base + end; i++) *out++ = (uint16_t)i;
    } else {
        for (i = first < 2 ? 2 : first; i < end; i++) {
            if (primitive == 4) {
                *out++ = (uint16_t)base;
                *out++ = (uint16_t)(base + i - 1);
            } else {
                *out++ = (uint16_t)(base + i - 2 + (i & 1));
                *out++ = (uint16_t)(base + i - 1 - (i & 1));
            }
            *out++ = (uint16_t)(base + i);
        }
    }
    index_used = (uint32_t)(out - indices);
}

/* Reuse each packed vertex in adjacent triangles, keeping the original draw order and array mode. */
int gfx_pica_lit_strip(const GfxVertex *strip, unsigned count)
{
    unsigned i, made = 3 * (count - 2);
    prepare_pica();
    if (cull_all) return 1;
    if (fog_cut_count) return 0;
    if (command_words() > COMMAND_LIMIT || !room_for(made)) return 0;
    if (index_used != batch_index)
        for (i = 0; i < made; i++) indices[index_used++] = (uint16_t)(vertex_used - window + i);
    put(&strip[0]);
    put(&strip[1]);
    put(&strip[2]);
    for (i = 3; i < count; i++) {
        PicaVertex *v = vertices + vertex_used;
        v[0] = v[(i & 1) ? -1 : -3];
        v[1] = v[(i & 1) ? -2 : -1];
        vertex_used += 2;
        put(&strip[i]);
    }
    return 1;
}

static int draw_fast_timed(unsigned primitive, unsigned count, const GfxLayout *layout, const uint8_t *data,
                           const uint8_t *indexed);

static int draw_fast(unsigned primitive, unsigned count, const GfxLayout *layout, const uint8_t *data,
                     const uint8_t *indexed)
{
    int done;
    pica_time_push(PORT_TIME_STRIPS);
    done = draw_fast_timed(primitive, count, layout, data, indexed);
    pica_time_pop();
    return done;
}

static int draw_fast_timed(unsigned primitive, unsigned count, const GfxLayout *layout, const uint8_t *data,
                           const uint8_t *indexed)
{
    FastLayout fast = {0};
    int8_t slots[64];
    unsigned base, first = 0;

    if (cull_all) return 1;
    if (fog_cut_count) return 0; /* its triangles one by one, cut (fog_cuts) */
    { /* SOAL_PICA_PROBE=2 (a measuring aid): draws of position, normal and colour direct with a coordinate by index
       * (Ninja's fn_802A52C4 and the strip sets made from it) left out. */
        static int probe = -1;
        if (probe < 0) probe = port_setting_number("SOAL_PICA_PROBE", 0);
        if (probe == 2 && layout->pos == 1 && layout->nrm == 1 && layout->col[0] == 1 && layout->tex[0] == 3) return 1;
    }
    if (primitive <= 1) count &= ~3u;
    else if (primitive == 2) count -= count % 3;
    if (count < 3) return 1;
    /* The old path can keep the triangles that fit when a frame runs out of room. */
    if (count > vertex_limit - vertex_used || command_words() > COMMAND_LIMIT ||
        !fast_layout(&fast, layout, indexed != NULL)) return 0;
    room_for(count);
    base = vertex_used;

    do {
        unsigned i, end = fast_slots(slots, &fast, data, layout->size, primitive, first, count);
        const uint8_t *p = data + first * layout->size;
        if (command_words() > COMMAND_LIMIT) {
            unsigned left = count - first;
            drop_triangles(primitive <= 1 ? left / 2 : primitive == 2 ? left / 3 : left - (first ? 0 : 2));
            return 1;
        }

        /* Pending array triangles can use the same indexed batch. No single vertex adds
         * more than three indices to the frame, including those of a strip or fan. */
        if (index_used == batch_index) {
            for (i = batch_start; i < vertex_used; i++) indices[index_used++] = (uint16_t)(i - window);
        }
        for (i = first; i < end; i++) {
            unsigned matrix = fast.matrix_byte < 0 ? fast.matrix : p[fast.matrix_byte] & 63;
            fast_vertex(&vertices[base + i], &fast, p, indexed, slots[matrix]);
            p += layout->size;
            if (indexed) indexed += fast.indexed_stride;
        }
        fast_indices(primitive, base - window, first, end);
        vertex_used = base + end;
        first = end;
        if (first != count) {
            gfx_gl_flush();
            palette_flushes++;
        }
    } while (first < count);
    return 1;
}

/* A batch of one of Ninja's models (ninja_native.h): the vertices of one bone as the model gives them, in
 * the bone's slot of the palette, whose matrices are the console's current position and normal matrices
 * times the bone's (the vertices the faithful way sends were transformed by Ninja's matrices, the console's
 * being the identity then); a vertex of several weighted terms (or of a bone past the palette) blended
 * here, in the slot of the console's matrices alone. The texture coordinates generated as fast_vertex does,
 * from the batch's own. One draw. 0 when the state wants what the batch does not carry (coordinates
 * generated from something else than the first texture coordinate). The descriptor and formats in the registers
 * are not the batch's: the game thread does not set them for it (gfx_draw.c native_layout). */
/* Ninja's batches kept in the GPU's memory (SOAL_PICA_MESHES, default 1). A batch never changes once made
 * (ninja_native.h), so its vertices are converted once, at its first draw, into linear memory, and drawn from there
 * after: the shader takes each vertex's bone from the palette as for the frame's vertices, and makes the texture
 * coordinates from the model's (fromuv) with rows that fold in the unit's texture matrix, its scale and the flip. Only
 * batches the palette takes whole (no blended vertex, every bone a slot) and coordinates generated without a
 * projection or a second matrix; the others are written into the frame's vertices as before. The meshes share linear
 * memory with the textures: at most SOAL_PICA_MESH_KB (default 4096) KB, the one drawn longest ago given up first,
 * never one of the last two frames (the GPU may still read it); those not drawn for 600 frames are given up.
 * SOAL_PICA_MESHES=2, a measuring aid: the meshes made, the batches drawn from the frame's vertices all the same. */
typedef struct KeptVertex {
    float position[4]; /* and the bone */
    float normal[3];
    float st[2];
} KeptVertex;

/* The same with the vertex's colour (a batch with colours: fn_80287C14's models), 0..255 as the shader takes it. */
typedef struct KeptColourVertex {
    KeptVertex v;
    uint8_t color[4];
} KeptColourVertex;

typedef struct KeptMesh {
    const NmBatch *batch;
    uint32_t serial, bytes, frame;
    unsigned bones; /* its largest bone + 1 */
    void *data;     /* KeptVertex, or KeptColourVertex when the batch has colours */
    struct KeptMesh *next;
} KeptMesh;

#define MESH_BUCKETS 4096
static KeptMesh *mesh_bucket[MESH_BUCKETS];
static int meshes_on = -1;
static uint32_t mesh_bytes, mesh_limit, mesh_count, mesh_sweep, mesh_told;
static struct {
    uint32_t made, given_up, failed, kept_draws, frame_draws, kept_vertices, frame_vertices, far;
    uint32_t blended, many_bones, projected, post, full; /* why a batch was not drawn from a mesh */
} mesh_stats;

static void mesh_free(KeptMesh **at)
{
    KeptMesh *m = *at;
    *at = m->next;
    mesh_bytes -= m->bytes;
    mesh_count--;
    linearFree(m->data);
    free(m);
}

/* Gives up the mesh drawn longest ago, not in the last two frames; 0 if there is none. */
static int mesh_give_up_oldest(void)
{
    KeptMesh **best = NULL, **at;
    unsigned i;
    for (i = 0; i < MESH_BUCKETS; i++) {
        for (at = &mesh_bucket[i]; *at; at = &(*at)->next) {
            if ((*at)->frame + 2 <= frames && (!best || (*at)->frame < (*best)->frame)) best = at;
        }
    }
    if (!best) return 0;
    mesh_free(best);
    mesh_stats.given_up++;
    return 1;
}

/* Every 600 frames: the meshes not drawn since are given up, and a line of counts. */
static void mesh_sweep_old(void)
{
    KeptMesh **at;
    unsigned i;
    for (i = 0; i < MESH_BUCKETS; i++) {
        for (at = &mesh_bucket[i]; *at;) {
            if ((*at)->frame + 600 <= frames) {
                mesh_free(at);
                mesh_stats.given_up++;
            } else {
                at = &(*at)->next;
            }
        }
    }
    port_log("PICA: kept meshes, frames %lu-%lu: %lu held (%lu KB); made %lu, given up %lu, no memory %lu; draws kept "
             "%lu (%lu vertices), in the frame's vertices %lu (%lu), out of the GPU's reach %lu; not kept: blended %lu, "
             "bones %lu, projected coordinates %lu, post-transform %lu, frame full %lu",
             (unsigned long)mesh_sweep, (unsigned long)frames, (unsigned long)mesh_count, (unsigned long)(mesh_bytes / 1024),
             (unsigned long)mesh_stats.made, (unsigned long)mesh_stats.given_up, (unsigned long)mesh_stats.failed,
             (unsigned long)mesh_stats.kept_draws, (unsigned long)mesh_stats.kept_vertices,
             (unsigned long)mesh_stats.frame_draws, (unsigned long)mesh_stats.frame_vertices,
             (unsigned long)mesh_stats.far, (unsigned long)mesh_stats.blended, (unsigned long)mesh_stats.many_bones,
             (unsigned long)mesh_stats.projected, (unsigned long)mesh_stats.post, (unsigned long)mesh_stats.full);
    memset(&mesh_stats, 0, sizeof mesh_stats);
    mesh_sweep = frames;
}

static void meshes_free_all(void)
{
    unsigned i;
    for (i = 0; i < MESH_BUCKETS; i++) {
        while (mesh_bucket[i]) mesh_free(&mesh_bucket[i]);
    }
}

static KeptMesh *mesh_for(const NmBatch *b)
{
    KeptMesh **at = &mesh_bucket[((uintptr_t)b >> 3 ^ (uintptr_t)b >> 15) & (MESH_BUCKETS - 1)], *m;
    uint8_t *data;
    uint32_t bytes, i, pa, stride = b->colours ? (uint32_t)sizeof(KeptColourVertex) : (uint32_t)sizeof(KeptVertex);
    unsigned bones = 0;

    for (; *at; at = &(*at)->next) {
        if ((*at)->batch != b) continue;
        if ((*at)->serial == b->serial) {
            (*at)->frame = frames;
            return *at;
        }
        mesh_free(at); /* the memory of a batch given up long ago, now another's */
        break;
    }
    if (b->blended || !b->vertex_count || b->vertex_count > WINDOW_VERTICES) return NULL;
    bytes = b->vertex_count * stride;
    while (mesh_bytes + bytes > mesh_limit && mesh_give_up_oldest()) {
    }
    data = mesh_bytes + bytes <= mesh_limit ? linearAlloc(bytes) : NULL;
    while (!data && mesh_give_up_oldest()) data = linearAlloc(bytes);
    m = data ? malloc(sizeof *m) : NULL;
    if (!m) {
        if (data) linearFree(data);
        mesh_stats.failed++;
        return NULL;
    }
    /* the attribute buffers are addressed from 0x18000000 with 28 bits (citro3d's BufInfo) */
    pa = osConvertVirtToPhys(data);
    if (pa < 0x18000000u || pa + bytes - 0x18000000u >= 0x10000000u) {
        linearFree(data);
        free(m);
        mesh_stats.far++;
        return NULL;
    }
    for (i = 0; i < b->vertex_count; i++) {
        const NmVertex *v = &b->vertices[i];
        KeptVertex *o = (KeptVertex *)(void *)(data + stride * i);
        if (b->colours) memcpy(((KeptColourVertex *)(void *)o)->color, b->colours + 4 * i, 4);
        o->position[0] = v->position[0], o->position[1] = v->position[1], o->position[2] = v->position[2];
        o->position[3] = (float)v->bone;
        o->normal[0] = v->normal[0], o->normal[1] = v->normal[1], o->normal[2] = v->normal[2];
        o->st[0] = v->st[0], o->st[1] = v->st[1];
        if (v->bone >= bones) bones = v->bone + 1u;
    }
    GSPGPU_FlushDataCache(data, bytes);
    m->batch = b;
    m->serial = b->serial;
    m->bytes = bytes;
    m->frame = frames;
    m->bones = bones;
    m->data = data;
    m->next = mesh_bucket[((uintptr_t)b >> 3 ^ (uintptr_t)b >> 15) & (MESH_BUCKETS - 1)];
    mesh_bucket[((uintptr_t)b >> 3 ^ (uintptr_t)b >> 15) & (MESH_BUCKETS - 1)] = m;
    mesh_bytes += bytes;
    mesh_count++;
    mesh_stats.made++;
    return m;
}

/* native_batch from a kept mesh; 0 when it cannot be (above). */
static int kept_batch(const NmBatch *b, const float *matrices, unsigned bones, unsigned flags, const FastGenerator *gen);

static int native_batch_timed(const NmBatch *b, const float *matrices, unsigned bones, unsigned flags);

static int native_batch(const NmBatch *b, const float *matrices, unsigned bones, unsigned flags)
{
    int done;
    if (in_frame) batch_type_now();
    pica_time_push(PORT_TIME_MODEL);
    done = native_batch_timed(b, matrices, bones, flags);
    pica_time_pop();
    return done;
}

/* ninja_native.h: an NM_DRAW made with an NM_STATE's state (NM_NATIVE_STATE), straight onto the PICA
 * (SOAL_PICA_NATIVE_STATE, default 1; 0: gfx_draw.c puts the state into the registers and the draw takes them). The
 * registers' prepared state with what NM_STATE gives in its place: one stage (its two words, map 0, coordinate 0,
 * channel 0), map 0's texture when given, the blend when given, the alpha compare, the culling; its lighting from
 * the channel's controls and colours it carries. The registers are left alone, so draws of theirs after it apply their
 * state again (pica_native) without preparing it again. Returns 0 when the shader cannot do it: then that way. */
static GfxState native_overlay;
static NmState native_applied;

static int native_state_batch(const NmBatch *b, const float *matrices, unsigned bones, unsigned flags, const NmState *s)
{
    uint32_t tev[2], light_stamp;
    int prepare = !grouped || prepared_bp != gfx.bp_clock || prepared_floor != gfx.xf_floor || prepared_frame != frames ||
                  gfx_state.epoch != gfx.texture_epoch;
    /* as apply_state: the registers or the PICA's state changed since (gfx.state_changed), a texture to be bound again */
    int changed = prepare || gfx.state_changed || unit_retry || !pica_native;

    if (!gpu_transform) return 0;
    if (!in_frame) begin_frame();
    batch_type_now();
    port_time_push(gfx.in_list ? PORT_TIME_STATE_LIST : PORT_TIME_STATE);
    state_emitted = 0;
    if (prepare) {
        if (!grouped) gfx_gl_flush();
        gfx_prepare_state(); /* the registers' state, which the overlay starts from; on the PICA later (pica_native) */
        prepared_bp = gfx.bp_clock;
        prepared_floor = gfx.xf_floor;
        prepared_frame = frames;
    }
    gfx.state_changed = 0; /* a draw of the registers' applies theirs again whatever changed (pica_native) */
    if (changed || memcmp(&native_applied, s, sizeof *s)) {
        GfxState *o = &native_overlay;
        unsigned k, given = s->given & NM_GIVEN_TEXTURE;
        uint32_t image = given ? s->image0 : gfx.bp[0x88];
        memcpy(o, &gfx_state, sizeof *o);
        o->stage_count = 1;
        o->cull = s->cull & 3u;
        tev[0] = s->tevc & 0xFFFFFF;
        tev[1] = (gfx.bp[0xC1] & 0xF) | (s->teva & 0xFFFFF0);
        gfx_decode_stage(&o->stage[0], 0, tev[0], tev[1], 0x40, gfx.bp[0xF6]);
        for (k = 0; k < 8; k++) o->map[k].texture = NULL;
        gfx_decode_binding(&o->map[0], given ? s->mode0 : gfx.bp[0x80], image, given ? s->image3 : gfx.bp[0x94],
                           given && s->ci ? s->tlut : gfx.bp[0x98]);
        gfx_decode_lod(&o->map[0], given ? s->mode0 : gfx.bp[0x80], given ? s->mode1 : gfx.bp[0x84]);
        o->coords_used = 1;
        o->coord_scale[0][0] = (float)((image & 0x3FF) + 1);
        o->coord_scale[0][1] = (float)((image >> 10 & 0x3FF) + 1);
        gfx_decode_blend(o, s->given & NM_GIVEN_BLEND ? (gfx.bp[0x41] & ~NM_CMODE0_MASK) | (s->cmode0 & NM_CMODE0_MASK)
                                                      : gfx.bp[0x41]);
        gfx_decode_compare(o, s->alpha_compare);
        o->depth_early = s->z_before & 1;
        o->epoch = gfx.texture_epoch;
        /* a channel, its controls and colours; coordinate 0 from TEX0, post-transform GX_PTIDENTITY (125) */
        native_xf[0x09] = 1;
        native_xf[0x0A] = s->ambient;
        native_xf[0x0C] = s->material;
        native_xf[0x0E] = s->chan_color;
        native_xf[0x10] = s->chan_alpha;
        native_xf[0x0F] = native_xf[0x11] = 1u << 10;
        native_xf[0x12] = gfx.xf_register[0x12];
        native_xf[0x3F] = 1;
        native_xf[0x40] = 5u << 7;
        native_xf[0x50] = 125 - 64;
        lit_xf = native_xf;
        apply_with(o, tev, 1, 1);
        native_applied = *s;
        pica_native = 1;
    }
    light_stamp = gfx.xf_light_stamp > gfx.xf_floor ? gfx.xf_light_stamp : gfx.xf_floor;
    if (gpu_ok && light_stamp != lights_checked && light_mask(lighting_control)) upload_lights();
    if (state_emitted) port_count(PORT_COUNT_STATES, 1);
    port_time_pop();
    if (!gpu_ok) return 0;
    look();
    gpu_draws++;
    return native_batch(b, matrices, bones, flags);
}

static int native_batch_timed(const NmBatch *b, const float *matrices, unsigned bones, unsigned flags)
{
    FastGenerator gen[UNITS];
    const uint32_t *p, *n;
    unsigned cur = default_matrix(0), i, k, u, j, palette, shift;
    uint32_t base, t, triangles = b->index_count / 3;
    uint16_t *out, first;
    const uint16_t *in;

    if (cull_all) return 1;
    if (reverse_z && (gfx.xf_register[0x26] & 1)) return 0; /* 2D: the CPU's, which spreads its layers (put_in) */
    if (fog_cut_count) return 0; /* its triangles one by one, cut (fog_cuts) */
    memset(gen, 0, sizeof gen);
    for (u = 0; u < (unsigned)unit_count; u++) {
        unsigned coord = (unsigned)units[u].coord;
        uint32_t info = lit_xf[0x40 + coord], post = lit_xf[0x50 + coord];
        unsigned type = info >> 4 & 7, row = info >> 7 & 31;
        if (coord >= (lit_xf[0x3F] & 15) || type == 2 || type == 3 || row != 5) return 0;
        /* NM_STATE's coordinate: TEX0 by GX_IDENTITY (60) */
        gen[u].matrix = &gfx.xf_memory[(lit_xf == native_xf ? 60 : default_matrix(1 + coord)) * 4];
        gen[u].output_stq = (info >> 1 & 1) != 0;
        if (lit_xf[0x12] & 1) {
            gen[u].post = &gfx.xf_memory[0x500 + (post & 63) * 4];
            gen[u].normalize = (post >> 8 & 1) != 0;
        }
    }
    if (meshes_on > 0 && kept_batch(b, matrices, bones, flags, gen)) return 1;
    if (b->vertex_count > vertex_limit - vertex_used || index_used + b->index_count > 3 * vertex_limit ||
        command_words() > COMMAND_LIMIT) {
        drop_triangles(triangles);
        return 1;
    }
    mesh_stats.frame_draws++;
    mesh_stats.frame_vertices += b->vertex_count;
    gfx_gl_flush();
    room_for(b->vertex_count);
    reset_palette();
    p = &gfx.xf_memory[cur * 4];
    n = &gfx.xf_memory[0x400 + 3 * (cur & 31)];
    /* slot 0 the console's matrices alone when some vertex is blended here, then a slot a bone */
    shift = b->blended || bones > SLOTS;
    palette = bones < SLOTS - shift ? bones : SLOTS - shift;
    if (shift) {
        for (k = 0; k < 3; k++) {
            uniform_row(m_at[k], gfx_float(p[4 * k]), gfx_float(p[4 * k + 1]), gfx_float(p[4 * k + 2]),
                        gfx_float(p[4 * k + 3]), 1);
            uniform_row(n_at[k], gfx_float(n[3 * k]), gfx_float(n[3 * k + 1]), gfx_float(n[3 * k + 2]), 0.0f, 1);
        }
    }
    for (j = 0; j < palette; j++) {
        const float *m = matrices + 12 * j;
        for (k = 0; k < 3; k++) {
            float a0 = gfx_float(p[4 * k]), a1 = gfx_float(p[4 * k + 1]), a2 = gfx_float(p[4 * k + 2]);
            float a3 = gfx_float(p[4 * k + 3]);
            float b0 = gfx_float(n[3 * k]), b1 = gfx_float(n[3 * k + 1]), b2 = gfx_float(n[3 * k + 2]);
            uniform_row(m_at[k] + (int)(j + shift), a0 * m[0] + a1 * m[4] + a2 * m[8], a0 * m[1] + a1 * m[5] + a2 * m[9],
                        a0 * m[2] + a1 * m[6] + a2 * m[10], a0 * m[3] + a1 * m[7] + a2 * m[11] + a3, 1);
            uniform_row(n_at[k] + (int)(j + shift), b0 * m[0] + b1 * m[4] + b2 * m[8], b0 * m[1] + b1 * m[5] + b2 * m[9],
                        b0 * m[2] + b1 * m[6] + b2 * m[10], 0.0f, 1);
        }
    }
    slot_count = (int)(palette + shift);
    for (j = 0; j < (unsigned)slot_count; j++) slot_owner[j] = 0;
    batch_slots = (1u << slot_count) - 1;

    base = vertex_used;
    for (i = 0; i < b->vertex_count; i++) {
        const NmVertex *v = &b->vertices[i];
        PicaVertex *o = &vertices[base + i];
        if (!v->terms && v->bone < palette) {
            o->position[0] = v->position[0], o->position[1] = v->position[1], o->position[2] = v->position[2];
            o->position[3] = (float)(v->bone + shift);
            o->normal[0] = v->normal[0], o->normal[1] = v->normal[1], o->normal[2] = v->normal[2];
        } else {
            float q[3], d[3];
            nm_vertex_after(b, v, matrices, q, d);
            o->position[0] = q[0], o->position[1] = q[1], o->position[2] = q[2];
            o->position[3] = 0.0f;
            o->normal[0] = d[0], o->normal[1] = d[1], o->normal[2] = d[2];
        }
        o->normal[3] = 1.0f;
        if (b->colours) {
            const uint8_t *c = b->colours + 4 * i;
            o->color[0] = c[0], o->color[1] = c[1], o->color[2] = c[2], o->color[3] = c[3];
        } else {
            o->color[0] = o->color[1] = o->color[2] = o->color[3] = 255.0f;
        }
        for (u = 0; u < (unsigned)unit_count; u++) {
            const FastGenerator *g = &gen[u];
            const uint32_t *mm = g->matrix;
            float x = v->st[0], y = v->st[1], s, tt, q;
            s = tex_row(mm, x, y, 1.0f);
            tt = tex_row(mm + 4, x, y, 1.0f);
            q = g->output_stq ? tex_row(mm + 8, x, y, 1.0f) : 1.0f;
            if (g->post) {
                if (g->normalize) {
                    float length = sqrtf(s * s + tt * tt + q * q);
                    if (length > 0.0f) s /= length, tt /= length, q /= length;
                }
                x = tex_row(g->post, s, tt, q);
                y = tex_row(g->post + 4, s, tt, q);
                q = tex_row(g->post + 8, s, tt, q);
                s = x, tt = y;
            }
            if (q != 0.0f && q != 1.0f) s /= q, tt /= q;
            UNIT_ST(o->st[u], &units[u], s, tt);
        }
        for (; u < UNITS; u++) o->st[u][0] = o->st[u][1] = 0.0f;
    }
    out = indices + index_used;
    first = (uint16_t)(base - window);
    in = b->indices;
    for (t = 0; t < triangles; t++, in += 3, out += 3) {
        out[0] = (uint16_t)(first + in[0]);
        if ((flags & NM_FLIP) && b->negative[t]) {
            out[1] = (uint16_t)(first + in[2]), out[2] = (uint16_t)(first + in[1]);
        } else {
            out[1] = (uint16_t)(first + in[1]), out[2] = (uint16_t)(first + in[2]);
        }
    }
    index_used += b->index_count;
    vertex_used = base + b->vertex_count;
    gfx_gl_flush();
    reset_palette();
    return 1;
}

static int kept_batch(const NmBatch *b, const float *matrices, unsigned bones, unsigned flags, const FastGenerator *gen)
{
    const uint32_t *p, *n;
    unsigned cur = default_matrix(0), u, k, j;
    uint32_t t, triangles = b->index_count / 3;
    const uint16_t *in;
    uint16_t *out;
    KeptMesh *m;
    C3D_BufInfo buffers;

    if (frames - mesh_sweep >= 600) mesh_sweep_old();
    if (b->blended || bones > SLOTS) {
        if (b->blended) mesh_stats.blended++;
        else mesh_stats.many_bones++;
        return 0;
    }
    /* The coordinates must be affine in the model's: no third row, and a post-transform matrix (the console's dual
     * texture transform) only when it leaves q at 1 and does not normalize. */
    for (u = 0; u < (unsigned)unit_count; u++) {
        const uint32_t *pp = gen[u].post;
        if (gen[u].output_stq) {
            mesh_stats.projected++;
            return 0;
        }
        if (pp && (gen[u].normalize || gfx_float(pp[8]) != 0.0f || gfx_float(pp[9]) != 0.0f ||
                   gfx_float(pp[10]) + gfx_float(pp[11]) != 1.0f)) {
            mesh_stats.post++;
            return 0;
        }
    }
    if (index_used + b->index_count > 3 * vertex_limit || command_words() > COMMAND_LIMIT) {
        mesh_stats.full++;
        return 0;
    }
    m = mesh_for(b);
    if (!m || m->bones > bones || meshes_on == 2) return 0; /* 2: meshes made, drawn the frame's way */
    if (!mesh_told) {
        mesh_told = 1;
        port_log("PICA: first kept mesh: %lu vertices, %u bones, physical %08lX; indices physical %08lX",
                 (unsigned long)b->vertex_count, m->bones, (unsigned long)osConvertVirtToPhys(m->data),
                 (unsigned long)osConvertVirtToPhys(indices + index_used));
    }
    gfx_gl_flush();
    reset_palette();
    p = &gfx.xf_memory[cur * 4];
    n = &gfx.xf_memory[0x400 + 3 * (cur & 31)];
    for (j = 0; j < bones; j++) {
        const float *mm = matrices + 12 * j;
        for (k = 0; k < 3; k++) {
            float a0 = gfx_float(p[4 * k]), a1 = gfx_float(p[4 * k + 1]), a2 = gfx_float(p[4 * k + 2]);
            float a3 = gfx_float(p[4 * k + 3]);
            float b0 = gfx_float(n[3 * k]), b1 = gfx_float(n[3 * k + 1]), b2 = gfx_float(n[3 * k + 2]);
            uniform_row(m_at[k] + (int)j, a0 * mm[0] + a1 * mm[4] + a2 * mm[8], a0 * mm[1] + a1 * mm[5] + a2 * mm[9],
                        a0 * mm[2] + a1 * mm[6] + a2 * mm[10], a0 * mm[3] + a1 * mm[7] + a2 * mm[11] + a3, 1);
            uniform_row(n_at[k] + (int)j, b0 * mm[0] + b1 * mm[4] + b2 * mm[8], b0 * mm[1] + b1 * mm[5] + b2 * mm[9],
                        b0 * mm[2] + b1 * mm[6] + b2 * mm[10], 0.0f, 1);
        }
    }
    slot_count = (int)bones;
    for (j = 0; j < bones; j++) slot_owner[j] = 0;
    batch_slots = (1u << slot_count) - 1;
    /* As native_batch_timed: s = m0 u + m1 v + m2 + m3, t = m4 u + m5 v + m6 + m7, q 1; through the post-transform
     * rows p (q stays 1), x = p0 s + p1 t + p2 + p3, y = p4 s + p5 t + p6 + p7; then the unit's st rows over (x, y, 1). */
    for (u = 0; u < UNITS; u++) {
        if (u < (unsigned)unit_count) {
            const uint32_t *mm = gen[u].matrix, *pp = gen[u].post;
            const float(*st)[3] = units[u].st;
            float au, av, ac, bu, bv, bc;
            float m0 = gfx_float(mm[0]), m1 = gfx_float(mm[1]), cs = gfx_float(mm[2]) + gfx_float(mm[3]);
            float m4 = gfx_float(mm[4]), m5 = gfx_float(mm[5]), ct = gfx_float(mm[6]) + gfx_float(mm[7]);
            if (pp) {
                float p0 = gfx_float(pp[0]), p1 = gfx_float(pp[1]), p4 = gfx_float(pp[4]), p5 = gfx_float(pp[5]);
                au = p0 * m0 + p1 * m4, av = p0 * m1 + p1 * m5, ac = p0 * cs + p1 * ct + gfx_float(pp[2]) + gfx_float(pp[3]);
                bu = p4 * m0 + p5 * m4, bv = p4 * m1 + p5 * m5, bc = p4 * cs + p5 * ct + gfx_float(pp[6]) + gfx_float(pp[7]);
            } else {
                au = m0, av = m1, ac = cs, bu = m4, bv = m5, bc = ct;
            }
            uniform_row(texgen_at + 2 * (int)u, st[0][0] * au + st[0][1] * bu, st[0][0] * av + st[0][1] * bv, 0.0f,
                        st[0][0] * ac + st[0][1] * bc + st[0][2], 1);
            uniform_row(texgen_at + 2 * (int)u + 1, st[1][0] * au + st[1][1] * bu, st[1][0] * av + st[1][1] * bv, 0.0f,
                        st[1][0] * ac + st[1][1] * bc + st[1][2], 1);
        } else {
            uniform_row(texgen_at + 2 * (int)u, 0.0f, 0.0f, 0.0f, 0.0f, 1);
            uniform_row(texgen_at + 2 * (int)u + 1, 0.0f, 0.0f, 0.0f, 0.0f, 1);
        }
    }
    if (mesh_bound != (b->colours ? 2 : 1)) {
        if (b->colours) {
            C3D_SetAttrInfo(&mesh_colour_attributes);
            C3D_FixedAttribSet(mesh_colour_coords_attribute, 0.0f, 0.0f, 0.0f, 0.0f);
        } else {
            C3D_SetAttrInfo(&mesh_attributes);
            C3D_FixedAttribSet(mesh_color_attribute, 255.0f, 255.0f, 255.0f, 255.0f);
            C3D_FixedAttribSet(mesh_coords_attribute, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        if (!mesh_bound) C3D_BoolUnifSet(GPU_VERTEX_SHADER, fromuv_at, true);
        mesh_bound = b->colours ? 2 : 1;
    }
    BufInfo_Init(&buffers);
    if (b->colours) BufInfo_Add(&buffers, m->data, sizeof(KeptColourVertex), 4, 0x3210);
    else BufInfo_Add(&buffers, m->data, sizeof(KeptVertex), 3, 0x210);
    C3D_SetBufInfo(&buffers);
    out = indices + index_used;
    in = b->indices;
    for (t = 0; t < triangles; t++, in += 3, out += 3) {
        out[0] = in[0];
        if ((flags & NM_FLIP) && b->negative[t]) {
            out[1] = in[2], out[2] = in[1];
        } else {
            out[1] = in[1], out[2] = in[2];
        }
    }
    pica_time_push(PORT_TIME_VERTICES);
    EYE_DRAW(C3D_DrawElements(GPU_TRIANGLES, (int)b->index_count, C3D_UNSIGNED_SHORT, indices + index_used));
    pica_time_pop();
    index_used += b->index_count;
    batch_index = index_used;
    gfx.triangles += triangles;
    port_count(PORT_COUNT_DRAWS, 1);
    port_count(PORT_COUNT_VERTICES, b->vertex_count);
    mesh_stats.kept_draws++;
    mesh_stats.kept_vertices += b->vertex_count;
    reset_palette();
    if (gpuCmdBufOffset >= split_at) {
        flush_buffers();
        C3D_FrameSplit(GX_CMDLIST_FLUSH);
        if (++splits == MAX_FRAME_SPLITS) split_at = UINT32_MAX;
    }
    return 1;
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
    /* A frame without alpha reads as alpha 255 on the console (copies, destination alpha): its clears write that, and
     * its draws no alpha. */
    int no_alpha = (gfx.bp[0x43] & 7) != 1, colour = (gfx.bp[0x41] >> 3 & 1) != 0;
    int alpha = no_alpha ? colour : (gfx.bp[0x41] >> 4 & 1) != 0;
    unsigned mask = (colour ? GPU_WRITE_RED | GPU_WRITE_GREEN | GPU_WRITE_BLUE : 0) | (alpha ? GPU_WRITE_ALPHA : 0) |
                    (gfx.bp[0x40] >> 4 & 1 ? GPU_WRITE_DEPTH : 0);
    GfxVertex corner[4];
    int k;

    if (!in_frame) begin_frame();
    gfx_gl_flush();
    if (!mask || command_words() > COMMAND_LIMIT || !room_for(6)) return;
    state_emitted = 0;
    set_projection(1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, left <= 0 && left + width >= 640 ? span_stretch : 1.0f);
    scissor_for(left <= 0 && left + width >= 640 ? picture_side : FRAME_LEFT);
    plain_environment();
    set_alpha(7, 0);
    set_blend(GPU_BLEND_ADD, GPU_ONE, GPU_ZERO);
    set_cull(GPU_CULL_NONE);
    set_depth(1, GPU_ALWAYS, mask);
    set_stencil(NM_STENCIL_OFF, GPU_STENCIL_KEEP);
    eye_flat = 1;
    memset(corner, 0, sizeof corner);
    for (k = 0; k < 4; k++) {
        corner[k].x = (float)(k == 1 || k == 2 ? left + width : left);
        corner[k].y = (float)(k >= 2 ? top + height : top);
        corner[k].z = (float)(gfx.bp[0x51] & 0xFFFFFF);
        corner[k].w = 1.0f;
        corner[k].color[0][0] = (float)(gfx.bp[0x4F] & 0xFF);
        corner[k].color[0][1] = (float)(gfx.bp[0x50] >> 8 & 0xFF);
        corner[k].color[0][2] = (float)(gfx.bp[0x50] & 0xFF);
        corner[k].color[0][3] = no_alpha ? 255.0f : (float)(gfx.bp[0x4F] >> 8 & 0xFF);
    }
    put(&corner[0]), put(&corner[1]), put(&corner[2]);
    put(&corner[0]), put(&corner[2]), put(&corner[3]);
    gfx_gl_flush();
    eye_flat = 0;
    gfx.state_changed = 1; /* the next draw sets its own state again */
}

/* The frame buffer stays on the GPU: nothing reads it back (copies to textures: gfx_gl_copy). */
void gfx_gl_read(int left, int top, int width, int height, int depth)
{
    (void)left, (void)top, (void)width, (void)height, (void)depth;
}

/* SOAL_PICA_COPY_CHECK (a measuring aid): 1 fills the copy's texture with a pattern before each copy and logs, when the
 * frame is done, which of its rows of tiles the copy wrote ('#' all, '+' part, '.' none; 'g' a gap written) and the runs
 * of 16-byte blocks written and kept; 2 to 99 also splits the copy into that many transfers; 100 + N copies only the
 * first N rows of tiles. */
static int copy_check_on = -1;
static uint32_t copy_check_frame;

static void copy_check(void)
{
    char map[80], runs[400];
    const uint32_t *words;
    unsigned w = power_of_two(TARGET_HEIGHT), h = power_of_two(TARGET_WIDTH), r, i, line, row, kept, gap_written;
    unsigned blocks = texture_bytes(&screen_texture.tex) / 16u, run = 0, count = 0, written = 0, last = 0;
    int state = -1;
    size_t used = 0;

    if (!copy_check_frame || frames < copy_check_frame || !screen_texture.ready) return;
    copy_check_frame = 0;
    GSPGPU_InvalidateDataCache(screen_texture.tex.data, texture_bytes(&screen_texture.tex));
    words = (const uint32_t *)screen_texture.tex.data;
    line = TARGET_HEIGHT * 8u, row = w * 8u; /* words in a row of tiles: the target's, the texture's */
    for (r = 0; r < h / 8u && r < sizeof map - 1; r++) {
        kept = gap_written = 0;
        for (i = 0; i < line; i++) kept += words[r * row + i] == 0xA5A5A5A5u;
        for (; i < row; i++) gap_written |= words[r * row + i] != 0xA5A5A5A5u;
        map[r] = gap_written ? 'g' : kept == line ? '.' : kept == 0 ? '#' : '+';
    }
    map[r] = 0;
    /* the 16-byte blocks written (W) and kept (K) in runs, in 16-byte units, the first ones */
    runs[0] = 0;
    for (i = 0; i <= blocks; i++) {
        int now = -1;
        if (i < blocks) {
            const uint32_t *q = words + i * 4u;
            now = !(q[0] == 0xA5A5A5A5u && q[1] == 0xA5A5A5A5u && q[2] == 0xA5A5A5A5u && q[3] == 0xA5A5A5A5u);
            if (now) written++, last = i;
        }
        if (now == state) {
            run++;
            continue;
        }
        if (state >= 0 && count < 40 && used + 16 < sizeof runs) {
            used += (size_t)snprintf(runs + used, sizeof runs - used, "%c%u ", state ? 'W' : 'K', run);
            count++;
        }
        state = now, run = 1;
    }
    port_log("PICA: copy check, frame %lu: %s; %u of %u blocks of 16 bytes written, the last %u; runs %s",
             (unsigned long)frames, map, written, blocks, last, runs);
}

/* A copy of the frame into the game's texture at `address` (gfx_fifo.c, after gfx_copy_to_texture), made by the GPU
 * where the frame's commands have got to: the list so far is submitted, then the target's eye (the left one) goes
 * into screen_texture row of tiles by row of tiles, each widened to the texture's width. 1 when made. */
int gfx_gl_copy(uint32_t address, int left, int top, int width, int height, unsigned format, int intensity, int halved,
                int from_depth)
{
    unsigned w = power_of_two(TARGET_HEIGHT), h = power_of_two(TARGET_WIDTH);
    u32 line = TARGET_HEIGHT * 32u, gap = (w - TARGET_HEIGHT) * 32u, *color;
    uint8_t *at;

    if (copies_on < 0) copies_on = port_setting_number("SOAL_PICA_COPIES", 1) != 0;
    if (!copies_on || from_depth || intensity || format < 4 || format > 6) return 0; /* 565, 5A3, RGBA8 */
    if (copy_check_on < 0) copy_check_on = (int)port_setting_number("SOAL_PICA_COPY_CHECK", 0);
    if (!in_frame) begin_frame();
    if (screen_texture.ready && screen_texture.height != h) { /* the mode changed: freed when the frame is done */
        RetiredTexture *old = malloc(sizeof *old);
        if (!old) return 0;
        old->tex = screen_texture.tex;
        old->next = retired_textures;
        retired_textures = old;
        screen_texture.ready = 0;
    }
    if (!screen_texture.ready) {
        if (!texture_make(&screen_texture.tex, w, h, GPU_RGBA8, 1, false)) {
            copy_stats.refused++;
            if (copy_check_on) port_log("PICA: copy refused: no texture");
            return 0;
        }
        screen_texture.width = (uint16_t)w, screen_texture.height = (uint16_t)h;
        screen_texture.levels = 1, screen_texture.ready = 1;
    }
    /* the split and the copy, with room kept as vram_copy_room keeps it */
    if (splits + 1 >= MAX_FRAME_SPLITS ||
        c3d_queue->numEntries + 2u + (MAX_FRAME_SPLITS - splits) + 3u + (unsigned)big +
                (copy_check_on > 1 && copy_check_on < 100 ? (unsigned)copy_check_on - 1u : 0u) > c3d_queue->maxEntries) {
        copy_stats.refused++;
        if (copy_check_on) port_log("PICA: copy refused: splits %u, queue %u of %u", splits, c3d_queue->numEntries,
                                    c3d_queue->maxEntries);
        return 0;
    }
    gfx_gl_flush();
    flush_buffers();
    GPUCMD_AddWrite(GPUREG_FRAMEBUFFER_FLUSH, 1); /* the GPU's pixel cache into the target's memory first */
    C3D_FrameSplit(GX_CMDLIST_FLUSH);
    if (++splits == MAX_FRAME_SPLITS) split_at = UINT32_MAX;
    color = (u32 *)target->frameBuf.colorBuf + (stereo && !wide ? eye_offset(0) : 0);
    if (copy_check_on) { /* a measuring aid: the texture filled with a pattern, looked at when the frame is done */
        memset(screen_texture.tex.data, 0xA5, texture_bytes(&screen_texture.tex));
        GSPGPU_FlushDataCache(screen_texture.tex.data, texture_bytes(&screen_texture.tex));
        copy_check_frame = frames + 1;
    }
    {
        unsigned parts = copy_check_on > 1 && copy_check_on < 100 ? (unsigned)copy_check_on : 1u, rows = TARGET_WIDTH / 8u,
                 part, first;
        if (copy_check_on > 100 && (unsigned)copy_check_on - 100u < rows) rows = (unsigned)copy_check_on - 100u;
        for (part = 0; part < parts; part++) {
            first = rows * part / parts;
            GX_TextureCopy(color + first * line / 4u, GX_BUFFER_DIM(line / 16, 0),
                           (u32 *)screen_texture.tex.data + first * (line + gap) / 4u, GX_BUFFER_DIM(line / 16, gap / 16),
                           line * (rows * (part + 1) / parts - first), 8);
        }
    }
    screen_texture.upload = ++texture_upload; /* the units bind it again: the GPU's texture cache is cleared */
    screen_copy.address = address;
    screen_copy.serial++;
    screen_copy.frame = frames;
    screen_copy.left = left, screen_copy.top = top, screen_copy.step = halved ? 2 : 1;
    screen_copy.across = (unsigned)width / (unsigned)screen_copy.step, screen_copy.down = (unsigned)height / (unsigned)screen_copy.step;
    screen_copy.wide = wide;
    at = gfx_ram(address, 32);
    if (at) copy_stamp(screen_copy.serial, at);
    copy_stats.made++;
    if (copy_stats.made <= 8 || copy_stats.made % 600 == 0) {
        port_log("PICA: frame %lu: copy %lu of the frame into the texture at %08lX (from %d,%d %dx%d, format %u%s); "
                 "%lu refused, %lu draws from copies so far",
                 (unsigned long)frames, (unsigned long)copy_stats.made, (unsigned long)address, left, top, width,
                 height, format, halved ? ", halved" : "", (unsigned long)copy_stats.refused,
                 (unsigned long)copy_stats.drawn);
    }
    return 1;
}

/* The display transfer halves the finished target into the top screen's buffer. */
void gfx_gl_present(int left, int top, int width, int height)
{
    float usage;

    (void)left, (void)top, (void)width, (void)height;
    if (!in_frame) begin_frame();
    port_time_push(PORT_TIME_PRESENT);
    gfx_gl_flush();
    shown_at[frames % 4] = gfx_frame_made_at();
    frame_intro = -1;
    if (intro_on > 0 && intro_frame == frames) { /* a gap of half a second begins another run of the title */
        uint32_t made = shown_at[frames % 4];
        if (!intro_seen || made - intro_last > 30) intro_start = made;
        intro_seen = 1, intro_last = made;
        frame_intro = (int)(made - intro_start);
        if (intro_sound > 0 && intro_sounded != intro_start && frame_intro >= port_intro_at - port_intro_sound_lead &&
            frame_intro < port_intro_at + 30) {
            intro_sounded = intro_start;
            port_intro_sound_start();
            port_log("intro: the \"3D\" sound from the frame of retrace %lu (the title's glow at %lu)",
                     (unsigned long)made, (unsigned long)intro_start);
        }
    }
    shown_eyes[frames % 4] = eyes;
    shown_wide[frames % 4] = wide;
    usage = end_frame();
    port_count(PORT_COUNT_CMDBUF, usage * 1000.0f);
    port_count(PORT_COUNT_SPLITS, splits);
    port_time_pop();
    __atomic_store_n(&gfx_pica_frames_shown, gfx_pica_frames_shown + 1, __ATOMIC_RELAXED);
    {
        static u64 last;
        static long trace_from = -1, trace_to;
        u64 now = svcGetSystemTick(), ms = (now - last) / (SYSCLOCK_ARM11 / 1000);
        if (last) __atomic_add_fetch(&gfx_pica_gaps[ms <= 35 ? 0 : ms <= 51 ? 1 : ms <= 68 ? 2 : 3], 1, __ATOMIC_RELAXED);
        if (trace_from < 0) { /* SOAL_FRAME_TRACE=FROM-TO (a measuring aid): a line a frame made in those retraces */
            const char *t = port_setting("SOAL_FRAME_TRACE", NULL);
            trace_from = 0, trace_to = -1;
            if (t && sscanf(t, "%ld-%ld", &trace_from, &trace_to) != 2) trace_from = 0, trace_to = -1;
        }
        if ((long)shown_at[frames % 4] >= trace_from && (long)shown_at[frames % 4] <= trace_to) {
            port_log("frame: made at retrace %lu, ended %.1f ms after the last (game thread's retrace %u)",
                     (unsigned long)shown_at[frames % 4], (double)(now - last) / (SYSCLOCK_ARM11 / 1000.0), port_frame);
        }
        last = now;
    }
    gfx.state_changed = 1;
    texture_log();
    if (frames % 600 == 0 && vram_on > 0) {
        uint32_t held = 0, count = 0, hot = 0, hot_kb = 0, hot_vram = 0;
        int k;
        for (k = 0; k < texture_count; k++) {
            if (!textures[k].ready) continue;
            if (textures[k].frame == frames) { /* drawn in this frame */
                hot++, hot_kb += texture_bytes(&textures[k].tex) / 1024;
                if (in_vram(textures[k].tex.data)) hot_vram++;
            }
            if (!in_vram(textures[k].tex.data)) continue;
            held += texture_bytes(&textures[k].tex) / 1024;
            count++;
        }
        port_log("PICA: frames %lu-%lu: VRAM holds %lu textures (%lu KB), %lu KB free; copied in %lu (%lu KB), moved in "
                 "%lu (%lu KB), given up %lu, put in linear memory %lu (%lu for want of room in the queue); this frame "
                 "drew with %lu textures (%lu KB), %lu of them in VRAM", (unsigned long)(frames - 599),
                 (unsigned long)frames, (unsigned long)count, (unsigned long)held, (unsigned long)vramSpaceFree() / 1024,
                 (unsigned long)vram_stats.uploads, (unsigned long)vram_stats.kilobytes, (unsigned long)vram_stats.moved,
                 (unsigned long)vram_stats.moved_kilobytes, (unsigned long)vram_stats.given_up,
                 (unsigned long)vram_stats.linear, (unsigned long)vram_stats.no_copy, (unsigned long)hot,
                 (unsigned long)hot_kb, (unsigned long)hot_vram);
        memset(&vram_stats, 0, sizeof vram_stats);
    }
    if (frames % 600 == 0 && cmpr_check > 0) {
        port_log("PICA: frame %lu: CMPR levels converted the direct way %lu, checked %lu, differing %lu",
                 (unsigned long)frames, (unsigned long)cmpr_levels, (unsigned long)cmpr_checked,
                 (unsigned long)cmpr_differ);
    }
    if (frames % 600 == 0 && (swap_stats.made || swap_stats.failed)) {
        port_log("PICA: frame %lu: textures read in another channel order: %lu variants made, %lu could not be, %lu draws",
                 (unsigned long)frames, (unsigned long)swap_stats.made, (unsigned long)swap_stats.failed,
                 (unsigned long)swap_stats.drawn);
    }
    if (frames % 600 == 0 && fog_draws) {
        port_log("PICA: frame %lu: fog on %lu draws, %lu of them by the colour's alpha (three textures), %lu without it "
                 "(three textures and the alpha read, or six stages)",
                 (unsigned long)frames, (unsigned long)fog_draws, (unsigned long)fog_coloured, (unsigned long)fog_missed);
    }
    if (frames % 600 == 0 && port_trace("time")) {
        uint32_t held = 0, as_rgba8 = 0;
        int k;
        for (k = 0; k < texture_count; k++) {
            if (!textures[k].ready) continue;
            held += texture_bytes(&textures[k].tex) / 1024;
            as_rgba8 += (uint32_t)textures[k].width * textures[k].height / 256;
        }
        port_log("PICA: frame %lu: textures hold %lu KB (%lu KB as RGBA8)", (unsigned long)frames, (unsigned long)held,
                 (unsigned long)as_rgba8);
        port_log("PICA: frame %lu: %lu vertices in the last frame, %d textures, %lu triangles dropped, %lu "
                 "textures too large, command buffer %.0f%% full at the end; %lu environments cut at six "
                 "PICA stages, %lu constant clashes, %lu stale register reads, %lu PREVs lost, %lu overbright idioms; "
                 "second passes of a second channel %lu, left out %lu (lit on the CPU) and %lu (state); %lu "
                 "textures without memory to decode; linear %lu KB free; "
                 "draws transformed on the PICA %lu, on the CPU %lu, batches ended by a full palette %lu",
                 (unsigned long)frames, (unsigned long)vertex_used, texture_count, (unsigned long)dropped,
                 (unsigned long)too_big, usage * 100.0f, (unsigned long)too_many_stages,
                 (unsigned long)constant_clashes, (unsigned long)stale_reads, (unsigned long)prevs_lost,
                 (unsigned long)excess_idioms, (unsigned long)second_passes, (unsigned long)second_cpu,
                 (unsigned long)second_other, (unsigned long)no_memory, (unsigned long)linearSpaceFree() / 1024,
                 (unsigned long)gpu_draws, (unsigned long)cpu_draws, (unsigned long)palette_flushes);
    }
}

/* Pixels of the target, top row first, with the bounds citro3d's examples give for that;
 * picture_flip 1 turns it upside down, 2 mirrors it. */
static void make_tilt(void)
{
    int flip = picture_flip;

    Mtx_OrthoTilt(&tilt, flip & 2 ? (float)TARGET_WIDTH : 0.0f, flip & 2 ? 0.0f : (float)TARGET_WIDTH,
                  flip & 1 ? 0.0f : (float)TARGET_HEIGHT, flip & 1 ? (float)TARGET_HEIGHT : 0.0f, 0.0f, 1.0f, true);
}

void gfx_pica_close(void)
{
    if (!started) return;
    if (in_frame) {
        vertex_used = batch_start; /* leave an unfinished batch out of the last submission */
        index_used = batch_index;
        end_frame();
    }
    if (split_bytes && frames) wait_frame_done();
    if (intro_thread) {
        intro_quit = 1;
        LightEvent_Signal(&intro_go);
        threadJoin(intro_thread, U64_MAX);
        threadFree(intro_thread);
        intro_thread = NULL;
    }
    C3D_Fini();
    meshes_free_all();
    if (vertices) linearFree(vertices);
    vertices = NULL;
    indices = NULL;
    gfx_pica_draw = NULL;
    free_retired_textures();
    started = 0;
}

/* The debug menu (live_3ds.c), the game waiting and the drawing thread idle (gfx_fifo_drain): waits until the GPU has
 * shown the last frame, so that nothing writes the top screen's buffers or swaps them while the menu does. Returns that
 * frame's eyes. */
int gfx_pica_quiet(void)
{
    if (started && split_bytes && frames) wait_frame_done();
    return eyes_shown;
}

int gfx_gl_start(void)
{
    C3D_AttrInfo *attributes = &frame_attributes;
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
    cmpr_places();
    cull_setting = (int)port_setting_number("SOAL_PICA_CULL", 1);
    split_setting = port_setting_number("SOAL_PICA_SPLIT", 32768);
    split_bytes = split_setting > 0 ? (uint32_t)split_setting : 0;
    heap_flush = !split_bytes || port_setting_number("SOAL_PICA_HEAPFLUSH", 0) != 0;
    half = port_setting_number("SOAL_PICA_HALF", 1) != 0;
    stereo = port_setting_number("SOAL_STEREO", 0) != 0;
    mips_on = port_setting_number("SOAL_PICA_MIPS", 1) != 0;
    swaps_on = port_setting_number("SOAL_PICA_SWAPS", 1) != 0;
    intro_on = port_setting_number("SOAL_INTRO_3DS", 1) != 0;
    port_intro_at = (int)port_setting_number("SOAL_INTRO_3DS_AT", port_intro_at);
    intro_sound = port_setting_number("SOAL_INTRO_3DS_SOUND", 1) != 0;
    port_intro_sound_lead = (int)port_setting_number("SOAL_INTRO_3DS_SOUND_LEAD", port_intro_sound_lead);
    if (stereo && (!half || !split_bytes)) {
        port_log("PICA: stereo needs SOAL_PICA_HALF=1 and SOAL_PICA_SPLIT: off");
        stereo = 0;
    }
    wide_able = half && split_bytes;
    if (wide_able && R_SUCCEEDED(cfguInit())) { /* the Old 2DS has no 800-pixel mode */
        u8 model = 0;
        if (R_SUCCEEDED(CFGU_GetSystemModel(&model)) && model == CFG_MODEL_2DS) wide_able = 0;
        cfguExit();
    }
    wide_wanted = wide_able && port_setting_number("SOAL_WIDE", 0) != 0;
    big = stereo;
    stereo_pixels = (float)port_setting_number("SOAL_STEREO_PIXELS", 6);
    stereo_depth = (float)port_setting_number("SOAL_STEREO_DEPTH", 40);
    eye_probe = (int)port_setting_number("SOAL_STEREO_PROBE", 0);
    stereo_out = (float)port_setting_number("SOAL_STEREO_OUT", 100) / 100.0f;
    /* ninja_native.c leaves out the batches the screen shows nothing of (SOAL_NM_CULL): an eye's picture is moved by
     * up to stereo_pixels of the target, more out of the screen with SOAL_STEREO_OUT over 100; twice that in the
     * console's pixels (the target is the half one). */
    if (stereo) port_nm_cull_margin = 4.0f + 2.0f * stereo_pixels * (stereo_out > 1.0f ? stereo_out : 1.0f);
    /* A testing aid: the slider's place in hundredths, whatever the slider says (-1: the slider). */
    stereo_slider = (float)port_setting_number("SOAL_STEREO_SLIDER", -1) / 100.0f;
    gfx_pica_picture_width((int)port_setting_number("SOAL_PICTURE_WIDTH", 400));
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
        if (!intro_thread) {
            s32 priority = 0x30;
            svcGetThreadPriority(&priority, CUR_THREAD_HANDLE); /* the drawing thread's */
            LightEvent_Init(&intro_go, RESET_ONESHOT);
            intro_quit = 0;
            intro_thread = threadCreate(intro_main, NULL, 0x8000, priority > 0x18 ? priority - 1 : priority, 2, false);
            if (!intro_thread) port_log("PICA: no thread on the third core for the opening's letters: the drain draws them");
        }
    }
    /* The target is given in the screen buffer's orientation: 480 across, 800 down. C3D_DEPTHTYPE is a
     * transparent union of an int and an enum, which clang does not take as one with short enums; a
     * union of four bytes is passed as the int is. */
    depth.__i = GPU_RB_DEPTH24_STENCIL8;
    target = C3D_RenderTargetCreate(TARGET_HEIGHT, TARGET_WIDTH * (stereo ? 2 : 1), GPU_RB_RGBA8, depth);
    vertex_limit = VERTEX_BYTES / sizeof(PicaVertex);
    grouped = port_setting_number("SOAL_PICA_GROUPS", 1) != 0;
    if (port_setting_number("SOAL_PICA_FASTDRAW", 1) != 0) {
        /* DrawElements addresses indices relative to the vertex buffer, as an unsigned offset. */
        vertices = linearAlloc(VERTEX_BYTES + 3 * vertex_limit * sizeof *indices);
        if (vertices) {
            indices = (uint16_t *)((uint8_t *)vertices + VERTEX_BYTES);
            gfx_pica_draw = draw_fast;
            gfx_pica_native = native_batch;
            if (port_setting_number("SOAL_PICA_NATIVE_STATE", 1) != 0) gfx_pica_native_state = native_state_batch;
        }
    }
    if (!vertices) vertices = linearAlloc(VERTEX_BYTES);
    if (!target || !vertices) {
        port_log("PICA: no memory for the target or the vertices: drawing in software");
        gfx_pica_close();
        return 0;
    }
    if (!stereo) C3D_RenderTargetSetOutput(target, GFX_TOP, GFX_LEFT, TRANSFER_FLAGS);
    shader = DVLB_ParseFile((u32 *)port_pica_shader, port_pica_shader_size);
    shaderProgramInit(&program);
    shaderProgramSetVsh(&program, &shader->DVLE[0]);
    C3D_BindProgram(&program);
    projection_at = shaderInstanceGetUniformLocation(program.vertexShader, "projection");
    reverse_at = shaderInstanceGetUniformLocation(program.vertexShader, "reversez");
    sky_depth = reverse_at >= 0 && port_setting_number("SOAL_PICA_SKY_DEPTH", 1) != 0;
    reverse_z = 0;
    if (reverse_at >= 0) C3D_BoolUnifSet(GPU_VERTEX_SHADER, reverse_at, false);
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
        lights_at = shaderInstanceGetUniformLocation(vs, "lights");
        anylight_at = shaderInstanceGetUniformLocation(vs, "anylight");
        texgen_at = shaderInstanceGetUniformLocation(vs, "texgen");
        fromuv_at = shaderInstanceGetUniformLocation(vs, "fromuv");
        eye_at = shaderInstanceGetUniformLocation(vs, "eye");
        fog_at = shaderInstanceGetUniformLocation(vs, "fog");
        {
            static const char *const names[6] = {"fogon", "fogclr", "fogrev", "fogsq", "fogexp", "fogflip"};
            int b;
            for (b = 0; b < 6; b++) fog_bool_at[b] = shaderInstanceGetUniformLocation(vs, names[b]);
        }
    }
    fog_init();
    C3D_FVUnifSet(GPU_VERTEX_SHADER, eye_at, 0.0f, 0.0f, 0.0f, 0.0f);
    if (stereo) {
        gfxSet3D(true);
        port_log("PICA: stereo while the 3D slider is up: %.0f pixels at infinity, the screen's plane at depth %.0f, "
                 "at most %.0f%% of that out of the screen", (double)stereo_pixels, (double)stereo_depth,
                 (double)stereo_out * 100.0);
        if (eye_probe) port_log("PICA: stereo probe %d (SOAL_STEREO_PROBE, a measuring aid)", eye_probe);
    }
    meshes_on = texgen_at >= 0 && fromuv_at >= 0 ? (int)port_setting_number("SOAL_PICA_MESHES", 1) : 0;
    mesh_limit = (uint32_t)port_setting_number("SOAL_PICA_MESH_KB", 4096) * 1024u;
    mesh_sweep = frames;
    gpu_transform = port_setting_number("SOAL_PICA_TRANSFORM", 1) != 0;
    check = port_setting_number("SOAL_PICA_CHECK", 0) != 0;
    pica_debug = (int)port_setting_number("SOAL_PICA_DEBUG", 0);
    gfx_check_vertex = check ? check_vertex : NULL;
    projection_flip = -1;
    projection_stamp = final_projection_stamp = 0;
    pixel_known = tev_slots[0].count = tev_slots[1].count = tev_known = unit_known = 0;
    env_committed = -1;
    emitted_buffer_mask = -1;
    buffer_color_known = 0;
    light_count = light_enabled = -1;
    memset(light_clock, 0, sizeof light_clock);
    memset(uniform_known, 0, sizeof uniform_known);
    reset_palette();
    AttrInfo_Init(attributes);
    AttrInfo_AddLoader(attributes, 0, GPU_FLOAT, 4); /* v0: position */
    AttrInfo_AddLoader(attributes, 1, GPU_FLOAT, 4); /* v1: colour */
    AttrInfo_AddLoader(attributes, 2, GPU_FLOAT, 2); /* v2: texture coordinate of unit 0 */
    AttrInfo_AddLoader(attributes, 3, GPU_FLOAT, 4); /* v3: those of units 1 and 2 */
    AttrInfo_AddLoader(attributes, 4, GPU_FLOAT, 4); /* v4: the normal; w says untransformed */
    C3D_SetAttrInfo(attributes);
    AttrInfo_Init(&mesh_attributes);
    AttrInfo_AddLoader(&mesh_attributes, 0, GPU_FLOAT, 4); /* v0: position and bone */
    AttrInfo_AddLoader(&mesh_attributes, 4, GPU_FLOAT, 3); /* v4: the normal, w 1 (untransformed) */
    AttrInfo_AddLoader(&mesh_attributes, 2, GPU_FLOAT, 2); /* v2: the model's texture coordinate */
    mesh_color_attribute = AttrInfo_AddFixed(&mesh_attributes, 1);
    mesh_coords_attribute = AttrInfo_AddFixed(&mesh_attributes, 3);
    AttrInfo_Init(&mesh_colour_attributes);
    AttrInfo_AddLoader(&mesh_colour_attributes, 0, GPU_FLOAT, 4);         /* v0: position and bone */
    AttrInfo_AddLoader(&mesh_colour_attributes, 4, GPU_FLOAT, 3);         /* v4: the normal */
    AttrInfo_AddLoader(&mesh_colour_attributes, 2, GPU_FLOAT, 2);         /* v2: the model's texture coordinate */
    AttrInfo_AddLoader(&mesh_colour_attributes, 1, GPU_UNSIGNED_BYTE, 4); /* v1: the colour, 0..255 */
    mesh_colour_coords_attribute = AttrInfo_AddFixed(&mesh_colour_attributes, 3);
    mesh_bound = 0;
    C3D_BoolUnifSet(GPU_VERTEX_SHADER, fromuv_at, false);
    window = 0;
    bind_window();
    flip = (int)port_setting_number("SOAL_PICA_FLIP", 0);
    picture_flip = flip & 3;
    mirrored = (flip ^ flip >> 1) & 1; /* a picture shown mirrored turns the faces round */
    make_tilt();
    C3D_DepthMap(true, -1.0f, 0.0f);
    port_log("drawing with the PICA200 (citro3d), %u vertices a frame at most", (unsigned)vertex_limit);
    port_log("PICA: split %lu bytes, heap flush %d, groups %d, fast draw %d",
             (unsigned long)split_bytes, heap_flush, grouped, gfx_pica_draw != NULL);
    return 1;
}
