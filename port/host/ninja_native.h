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
    uint32_t handle;         /* its number in display lists (NM_LIST_DRAW), NM_NO_HANDLE if none */
    uint32_t serial;         /* a number no other batch had: the memory of one freed may hold a later one */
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

/* Ninja's shadows on the 3DS (ninja_802A7680.c, port_nj_shadow): the console counts the shadow volumes in the
 * frame buffer's red, which it saves and restores with copies of the screen; here they are counted in the
 * stencil buffer. The ring command (gfx_fifo.c -> gfx_gl_stencil): NM_STENCIL, then the mode the next draws
 * are made with. CLEAR: the stencil set to 0x80, nothing else written. VOLUMES: no colour written; a draw
 * the console subtracts adds one to the stencil, a draw it adds (one, one) takes one away. SHADOW: drawn
 * where the stencil is past 0x80, that is where more volumes were entered than left. */
#define NM_STENCIL 0xF7
enum { NM_STENCIL_OFF, NM_STENCIL_CLEAR, NM_STENCIL_VOLUMES, NM_STENCIL_SHADOW };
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
#endif

/* gfx_fifo.c: room in the ring for a command of `bytes` that host code writes whole, when the typed way is
 * open with nothing in it (as port_gx_draw_open); NULL otherwise. port_gx_native_close hands it over. */
uint8_t *port_gx_native_open(uint32_t bytes);
void port_gx_native_close(uint32_t bytes);
int port_gx_native_ready(void);

/* Ninja's slot buffer was written for real from `dst`, `bytes` long (port_ninja_pairs and the others). */
void port_nm_written(const uint8_t *dst, uint32_t bytes);
/* ... or is about to be read from there: the slots a model drawn natively skipped are made first. */
void port_nm_read(const uint8_t *dst, uint32_t bytes);

#endif
