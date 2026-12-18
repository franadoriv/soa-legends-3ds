/* Ninja's chunk models drawn from meshes kept by the port (ninja_native.c; docs/native-models.md). The
 * game thread hands the drawing thread a batch and the matrices of its bones instead of the transformed
 * vertices; what both threads share is here. */
#ifndef PORT_NINJA_NATIVE_H
#define PORT_NINJA_NATIVE_H

#include <stdint.h>

/* A vertex of a mesh: as the model's vertex chunks give it (before Ninja's matrices), with the texture
 * coordinate the strip reads, as the vertex format scales it (st) and as the game stores it (uv).
 * With `terms` 0 it is one bone's: position = M[bone]·position, normal = M[bone]·normal (a vertex of a
 * chunk 0x29, or of a chunk 0x2C stored with weight 1). Otherwise its slot was built from `terms` terms
 * (NmTerm, from `first`), oldest first, and `normal` and `bone` are the last term's. */
typedef struct NmVertex {
    float position[3], normal[3], st[2];
    int16_t uv[2];
    uint8_t bone, terms;
    uint16_t first;
} NmVertex;

/* A term of a weighted slot (VtxChunksR1a's chunk 0x2C): stored, P = w·(M·p), or added, P = (M·p)·w + P. */
typedef struct NmTerm {
    float position[3], weight;
    uint8_t bone, add;
    uint16_t unused;
} NmTerm;

/* One strip chunk of a model: its vertices, its triangles (three indices each into `vertices`, turned as
 * the console turns a strip's triangles) and, for each triangle, whether its strip had a negative length
 * (drawn with the other face culled; turned round when the two cullings differ). Never changed once made;
 * freed some frames after the model stops using it (ninja_native.c), so a frame drawn late still has it. */
typedef struct NmBatch {
    const NmVertex *vertices;
    const NmTerm *terms;
    const uint16_t *indices;
    const uint8_t *negative;
    uint32_t vertex_count, index_count, blended;
    /* each vertex's colour (red, green, blue, alpha), as Ninja's records of type 0x2A hold it and fn_802A52C4 sends it
     * (GXColor1u32): a batch of fn_80287C14's models; NULL for the others, which have none */
    const uint8_t *colours;
    uint32_t handle;         /* its number in display lists (NM_LIST_DRAW), NM_NO_HANDLE if none */
    uint32_t serial;         /* a number no other batch had: the memory of one freed may hold a later one */
    /* With `boxes`: for each bone the box (its centre, then its half sides) of the positions it transforms, in its
     * space: a vertex is in its bone's box after that bone's matrix, or, built from terms whose weights are not
     * negative and add up to one (or less: then nearer the eye), among the boxes of its terms' bones (the test
     * against what the screen shows, ninja_native.c). A bone that transforms nothing has half sides below zero. */
    const float *boxes;
    uint32_t box_edges; /* the edges the boxes can be tested against (ninja_native.c box_beyond's bits) */
} NmBatch;

/* The ring command (gfx_fifo.c): NM_DRAW, flags, the number of bones, a byte unused, the batch (a pointer
 * of this program), then for each bone the twelve floats of its matrix (Ninja's current matrix when the
 * chunk was met), as this program holds floats. */
#define NM_DRAW 0xF6
#define NM_DRAW_BYTES(bones) (8u + 48u * (bones))

/* The same in a display list being recorded (the game's draw queue records models into lists it calls later in
 * the frame): NM_LIST_DRAW, as NM_DRAW but with the batch's handle. A list called is framed on the game thread
 * (gfx_fifo.c), which hands the drawing thread an NM_DRAW for a batch still kept, and nothing for one given up
 * since (port_nm_batch NULL). Only this program's framer reads the lists, and no GX command has this opcode. */
#define NM_LIST_DRAW 0xF8
#define NM_NO_HANDLE 0xFFFFFFFFu
const NmBatch *port_nm_batch(uint32_t handle);

/* Batches that the screen shows nothing of are not drawn (ninja_native.c, SOAL_NM_CULL). What a vertex's place on
 * the screen comes from, NM_VIEW_WORDS words as the registers hold them: the projection (transform unit 0x1020 to
 * 0x1026), the viewport (0x101A to 0x101F), the scissor box offset (raster register 0x59), the clip mode (0x1005).
 * For a draw into the pipe they are the framer's (port_gx_view_framed, gfx_fifo.c). While a display list is recorded
 * nobody knows what they will be when it is called: the batches left out of a list were tested with the GX library's
 * last values (port_gx_view_shadow), and the list says so with NM_LIST_VIEW: the opcode, three bytes unused, the
 * words. The framer compares them with its own when it meets the command in a called list; if they differ
 * (port_nm_view_differs) batches were left out wrongly in that frame, and from then on the test of a batch in a list
 * is made by the framer when the list is called (port_nm_hidden), with nothing left to guess. */
#define NM_LIST_VIEW 0xFA
#define NM_VIEW_WORDS 15
#define NM_LIST_VIEW_BYTES (4u + 4u * NM_VIEW_WORDS)
int port_gx_view_framed(uint32_t *words);
int port_gx_view_framed_epoch(uint32_t *epoch);                              /* gfx_fifo.c */
void port_nm_view_differs(void);                                       /* ninja_native.c, from the framer */
/* ... for a list's batch, with its bones' matrices */
int port_nm_hidden(const NmBatch *batch, const float *matrices, unsigned bones, const uint32_t *words);
int port_nm_cull_at_call(void);
/* The test's margin in the console's pixels, each side: 2, more when the picture is drawn for two eyes
 * (gfx_pica.c, as far as an eye's picture is moved). */
extern float port_nm_cull_margin;
/* ... and to the left and right in the console's pixels, as far as a picture wider than the console's goes past its
 * 640 (gfx_pica.c, SOAL_PICTURE_WIDTH). */
extern float port_nm_cull_wide;

/* Ninja's shadows on the 3DS (ninja_802A7680.c, port_nj_shadow): the console counts the shadow volumes in the
 * frame buffer's red, which it saves and restores with copies of the screen; here they are counted in the
 * stencil buffer. The ring command (gfx_fifo.c -> gfx_gl_stencil): NM_STENCIL, then the mode the next draws
 * are made with. CLEAR: the stencil set to 0x80, nothing else written. VOLUMES: no colour written; a draw
 * the console subtracts adds one to the stencil, a draw it adds (one, one) takes one away. SHADOW: drawn
 * where the stencil is past 0x80, that is where more volumes were entered than left. */
#define NM_STENCIL 0xF7
enum { NM_STENCIL_OFF, NM_STENCIL_CLEAR, NM_STENCIL_VOLUMES, NM_STENCIL_SHADOW };
/* Ninja's strip state without the GX library (nm_state.c, SOAL_NM_PICA, on by default on the 3DS). The host walk keeps a textured
 * strip material, the texture of map 0, the blend and the culling it sets to itself and hands them to the drawing
 * thread with the draws that use them; the GX library gets them only when something else would see them (a GX setter
 * of those registers, a draw, a display list begun, ended or called: GX_NATIVE_SYNC in GXPriv.h). The ring command
 * (gfx_fifo.c -> gfx_native_state): NM_STATE, then the rest of an NmState, as this program holds it; in a display
 * list being recorded the same, framed whole when the list is called. A draw made with it (NM_DRAW with
 * NM_NATIVE_STATE in its flags) takes these values where the registers would give them: as fn_80287610's calls would
 * leave them, a stage reading map 0 with coordinate 0 (generated from TEX0 by the identity 0x3C, post-transform
 * 0x7D) and channel 0, one channel, one coordinate. The texture and the blend are given or left to the registers
 * (the GX library has the walk's: none set since, or set again by the GX library). */
#define NM_STATE 0xF9
#define NM_GIVEN_TEXTURE 1
#define NM_GIVEN_BLEND 2
#define NM_CMODE0_MASK (1u << 11 | 1u | 2u | 0xFu << 12 | 7u << 8 | 7u << 5) /* the fields set_blend writes */
typedef struct NmState {
    uint8_t opcode, given;
    uint8_t cull;            /* genMode's (bits 14-15) */
    uint8_t z_before;        /* GXSetZCompLoc (peCtrl bit 6) */
    uint32_t tevc, teva;     /* stage 0's colour and alpha combiners (teva without its swap bits 0-3) */
    uint32_t alpha_compare;  /* 0xF3 */
    uint32_t cmode0;         /* the blend's fields (NM_CMODE0_MASK), with NM_GIVEN_BLEND */
    uint32_t chan_color, chan_alpha, material, ambient; /* channel 0's: transform unit 0x100E, 0x1010, 0x100C, 0x100A */
    uint32_t mode0, mode1, image0, image3, tlut;        /* map 0's (0x80, 0x84, 0x88, 0x94, 0x98), with NM_GIVEN_TEXTURE;
                                                           tlut only for a colour-indexed one */
    uint32_t ci;
} NmState;
#define NM_NATIVE_STATE 8 /* NM_DRAW's flags: drawn with the last NM_STATE */
void gfx_native_state(const uint8_t *command); /* gfx_draw.c */
/* gfx_draw.c: the drawing thread's registers hold the last NM_STATE's values (gfx_native_swapped) from a draw made
 * with it until something else needs the registers' own: a write of one of them (gfx_native_bp, gfx_native_xf, the
 * matrix index A) or another draw (gfx_native_restore puts them back). */
extern int gfx_native_swapped;
extern uint8_t gfx_native_bp[256], gfx_native_xf[0x80];
void gfx_native_restore(void);

/* nm_state.c's chunk 5 (ninja_native.c): the model's state while the list kept by another model is drawn. */
typedef struct NmKeptSave {
    void *current;
    int externals_made;
} NmKeptSave;
void port_nm_kept_begin(NmKeptSave *save, const uint8_t *kept, uint32_t type);
void port_nm_kept_end(const NmKeptSave *save);

#define NM_BONES 32
#define NM_FLIP 1     /* the triangles of negative strips turned round */
#define NM_FORMAT3 2  /* vertex format 3 (otherwise 2): what the registers the game set say of the vertices */
#define NM_UNTEXTURED 4 /* a chunk 0x40 (fn_802A2F84): position and normal only, in vertex format 0 */

/* A vertex's position and normal after its bones, with the arithmetic of Ninja's transforms in host code
 * (ninja_fast.c: port_ninja_pairs, port_ninja_weighted), in the space Ninja's slots hold. */
static inline void nm_vertex_after(const NmBatch *b, const NmVertex *v, const float *matrices, float p[3], float n[3])
{
    const float *m;
    float dx, dy, dz;
    if (!v->terms) {
        float x = v->position[0], y = v->position[1], z = v->position[2];
        m = matrices + 12 * v->bone;
        p[0] = (m[0] * x + m[2] * z) + (m[1] * y + m[3]);
        p[1] = (m[4] * x + m[6] * z) + (m[5] * y + m[7]);
        p[2] = (m[8] * x + m[10] * z) + (m[9] * y + m[11]);
        x = v->normal[0], y = v->normal[1], z = v->normal[2];
        n[0] = (m[0] * x + m[1] * y) + m[2] * z;
        n[1] = (m[4] * x + m[5] * y) + m[6] * z;
        n[2] = (m[8] * x + m[9] * y) + m[10] * z;
        return;
    }
    {
        const NmTerm *t = b->terms + v->first, *end = t + v->terms;
        for (; t < end; t++) {
            float x = t->position[0], y = t->position[1], z = t->position[2], w = t->weight;
            float px, py, pz;
            m = matrices + 12 * t->bone;
            px = (m[0] * x + m[2] * z) + (m[1] * y + m[3]);
            py = (m[4] * x + m[6] * z) + (m[5] * y + m[7]);
            pz = (m[8] * x + m[10] * z) + (m[9] * y + m[11]);
            if (t->add) {
                p[0] = px * w + p[0], p[1] = py * w + p[1], p[2] = pz * w + p[2];
            } else {
                p[0] = w * px, p[1] = w * py, p[2] = w * pz;
            }
        }
        t = end - 1;
        m = matrices + 12 * v->bone;
        dx = (m[0] * v->normal[0] + m[1] * v->normal[1]) + m[2] * v->normal[2];
        dy = (m[4] * v->normal[0] + m[5] * v->normal[1]) + m[6] * v->normal[2];
        dz = (m[8] * v->normal[0] + m[9] * v->normal[1]) + m[10] * v->normal[2];
        if (t->add) {
            n[0] = dx * t->weight + dx, n[1] = dy * t->weight + dy, n[2] = dz * t->weight + dz;
        } else {
            n[0] = t->weight * dx, n[1] = t->weight * dy, n[2] = t->weight * dz;
        }
    }
}

/* gfx_draw.c: a NM_DRAW command, on the thread that draws. */
void gfx_native_draw(const uint8_t *command);
#ifdef __3DS__
/* gfx_pica.c: the batch drawn by the PICA with the state the registers hold; 0 when it cannot be (the CPU's
 * way then, gfx_draw.c). */
extern int (*gfx_pica_native)(const NmBatch *batch, const float *matrices, unsigned bones, unsigned flags);
/* gfx_pica.c: a draw made with an NM_STATE (NM_NATIVE_STATE) drawn with that state put straight onto the PICA, the
 * registers left alone (SOAL_PICA_NATIVE_STATE, default 1); 0 when it cannot be (the registers swapped then). */
extern int (*gfx_pica_native_state)(const NmBatch *batch, const float *matrices, unsigned bones, unsigned flags,
                                    const NmState *state);
#endif

/* gfx_fifo.c: room in the ring for a command of `bytes` that host code writes whole, when the typed way is
 * open with nothing in it (as port_gx_draw_open); NULL otherwise. port_gx_native_close hands it over. */
uint8_t *port_gx_native_open(uint32_t bytes);
void port_gx_native_close(uint32_t bytes);
int port_gx_native_ready(void);
/* The same, inline when the typed way is open (as it nearly always is): the walk asks it several times a chunk, and
 * the call cost more than the test. (port_host.h has port_wg_quick.) */
#ifdef PORT_HOST_H
extern int port_gx_typed_open;
extern uint8_t port_gx_typed_bytes[];
static inline int port_gx_native_ready_now(void)
{
    if (port_gx_typed_open) return port_wg_quick.typed && port_wg_quick.at == port_gx_typed_bytes;
    return port_gx_native_ready();
}
/* port_gx_native_ready_now() ? 1 : port_gx_list_natives() ? 2 : 0 (gfx_fifo.c port_gx_native_way), with the open typed
 * way's answer inline */
int port_gx_native_way(void);
/* bytes of host code's own into the display list being recorded (gfx_fifo.c) */
void port_gx_list_write(const uint8_t *bytes, uint32_t count);
extern int port_gx_list_way_ok;
extern uint32_t port_gx_framer_mask;
static inline int port_gx_native_way_now(void)
{
    if (port_gx_typed_open) {
        if (port_wg_quick.typed && port_wg_quick.at == port_gx_typed_bytes) return 1;
    } else if (port_gx_list_way_ok && port_gx_framer_mask == 0xFFFFFF &&
               !(((const uint8_t *)GUEST_PTR(0xCC000002u))[1] & 0x10)) {
        return 2; /* a display list recorded (the command processor's link off): as port_gx_native_way */
    }
    return port_gx_native_way();
}
/* gfx_fifo.c's port_gx_registers_ready and port_gx_recording, inline for their usual answers (the walks ask them for
 * every list) */
int port_gx_registers_ready(void);
int port_gx_recording(void);
static inline int port_gx_registers_ready_now(void)
{
    if (port_gx_typed_open)
        return port_wg_quick.typed && port_wg_quick.at == port_gx_typed_bytes && port_gx_framer_mask == 0xFFFFFF;
    return port_gx_registers_ready();
}
static inline int port_gx_recording_now(void)
{
    if (port_gx_list_way_ok) /* (started and linked once with it) */
        return port_gx_framer_mask == 0xFFFFFF && !(((const uint8_t *)GUEST_PTR(0xCC000002u))[1] & 0x10);
    return port_gx_recording();
}
#endif

/* Ninja's slot buffer was written for real from `dst`, `bytes` long (port_ninja_pairs and the others). */
void port_nm_written(const uint8_t *dst, uint32_t bytes);
/* ... or is about to be read from there: the slots a model drawn natively skipped are made first. */
void port_nm_read(const uint8_t *dst, uint32_t bytes);

#endif
