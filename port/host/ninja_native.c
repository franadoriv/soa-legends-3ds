/* Ninja's chunk models drawn from meshes kept here (docs/native-models.md, steps 2 and 4: models drawn
 * straight away, not recorded into display lists). The faithful way (extern/ninja/src/ninja/ninja.c,
 * fn_802873BC) transforms every vertex of a model by Ninja's current matrix into a buffer of slots, then
 * each strip chunk sends the slots it names to the pipe, vertex by vertex, which the drawing thread decodes
 * again. Here a model whose vertex chunks are of types 0x29 and 0x2C and whose strips are textured (0x41
 * and 0x42) is drawn without either: its vertex chunks are only noted, and each strip chunk is one ring
 * command, NM_DRAW (ninja_native.h), with a mesh of the chunk's vertices before any matrix and the
 * matrices of its bones. The drawing thread hands both to the PICA (gfx_pica.c, the matrices in the
 * shader's palette; a vertex made of several weighted terms is blended there on the CPU). The material
 * and texture chunks still run as before, as do the side effects of the vertex chunks on Ninja's globals.
 *
 * A skinned character is a tree of nodes, each with a model. A node's weighted chunk (0x2C) stores into
 * or adds to slots, each record with its weight and the node's matrix, and the strips that read those
 * slots may be in a later node's model, or in a model without vertex chunks. So each slot keeps here the
 * chain of what wrote it since its last store (a link: the chunk met, with its matrix, and the record):
 * a strip chunk's mesh is made from the chains of the slots it reads, the first time it is drawn, each
 * vertex as its terms; each different chunk met is a bone. A hash of each slot's chain (which chunks of
 * which models, in which order) tells, in later frames, that the slots are made the same way, so the mesh
 * still holds; each bone's matrix is then that of the chunk met in the same place of a chain.
 *
 * Converting a model when it is first drawn is a temporary step: the meshes are to be made once from the
 * disc (docs/native-models.md, step 7).
 *
 * A slot a native model did not write still matters to a faithful reader: any strip chunk drawn the
 * faithful way, a model that adds to it, a renderer of another kind. Before such a read the slot is made
 * from its chain, with the faithful transforms (port_ninja_pairs, port_ninja_weighted), oldest link
 * first; a slot written for real loses its chain.
 *
 * A model's lists are compared with a copy of them every time it is drawn: the game rewrites some in
 * place (texture coordinates that scroll, vertices it deforms); a model that changes is converted again,
 * and one that keeps changing stays on the faithful way.
 *
 * SOAL_NINJA_NATIVE (on by default on the 3DS, off elsewhere); it needs the drawing thread, the typed way and the
 * host transforms (a 3DS). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"
#include "ninja_native.h"

#define SLOTS 0x8000     /* Ninja's slot buffer, 24 bytes a slot (src/game/system/main.c, fn_80288F90) */
#define SLOT_BYTES 24
#define EVENTS 4096      /* chunks met whose links can still be followed */
#define LINKS (1u << 16) /* links that can still be followed */
#define CHAIN 16         /* the most links of a slot that can be made or put in a mesh */
#define BUCKETS 4096
#define CHANGES_ALLOWED 4 /* conversions again of a model whose lists changed, before it stays faithful */
#define BUILDS_ALLOWED 6  /* meshes made for a strip chunk (its slots made another way), before it stays faithful */
#define LOG_RETRACES 600
/* The records of fn_80287C14's models of type 0x2A (position, normal and colour, 28 bytes), in the same buffer from its
 * start (fn_80287D98). */
#define RECORD_BYTES 28
#define RECORDS (SLOTS * SLOT_BYTES / RECORD_BYTES)
/* A slot some bytes of which belong to records met and not made yet (meet_records): made by making those records. No
 * link has this value (an implicit one would name record 4095: a chunk of 4096 records or more gets explicit links). */
#define SLOT_RECORDS 0xFFFFFFFFu

/* The native ways' default: on on the 3DS, where they pay; elsewhere the faithful ways (the PC's reference). The same
 * for SOAL_NM_TREE here and SOAL_NM_WALK and SOAL_NM_PICA in nm_state.c. */
#ifdef __3DS__
#define NATIVE_DEFAULT 1
#else
#define NATIVE_DEFAULT 0
#endif

int port_ninja_fast(void);
void port_ninja_pairs(uint32_t count, uint8_t *d, const uint8_t *s, uint32_t stride, const uint8_t *matrix);
void port_ninja_weighted(uint32_t count, uint8_t *dst, const uint8_t *s, uint32_t flag, const uint8_t *matrix,
                         float scale);
void __GXBeginState(void);

/* A vertex chunk of a model drawn natively. */
typedef struct NmChunk {
    const uint8_t *source;   /* its records, big-endian */
    uint16_t *slots;         /* 0x2C: each record's slot */
    uint32_t hash;           /* the model's serial and the chunk's number, mixed */
    uint16_t first, count;   /* the slot offset, the records */
    uint16_t flags;          /* the chunk's flags word (w & 0x7FFF): 0x2C adds when bits 8-15 are not 0 */
    uint8_t kind;            /* 0x29 or 0x2C; 0x2A, records of fn_80287C14's models (meet_records) */
} NmChunk;

/* A chunk met in a model drawn natively, not transformed: what the faithful transform needs. */
typedef struct NmEvent {
    const uint8_t *source;
    float scale;             /* lbl_80347ED8, the weights' scale */
    uint16_t first, flags;
    uint16_t count;          /* the chunk's records */
    uint8_t kind;
    uint8_t matrix[48] __attribute__((aligned(4))); /* Ninja's current matrix as the guest held it (copy_matrix) */
} NmEvent;

/* A record of such a chunk written to a slot: the slot's link before it (0 after a store). */
typedef struct NmLink {
    uint32_t event, prev;
    uint32_t record;
} NmLink;

typedef struct NmBone {
    uint16_t slot;           /* a slot whose chain holds the bone's chunk */
    uint8_t depth;           /* that many links before, from the newest */
} NmBone;

typedef struct NmStrips {
    const uint8_t *at;       /* the strip chunk's strips, as fn_802A49F4 gets them */
    const uint8_t *end;      /* the stream after them (port_nm_strips' result) */
    uint16_t strips, skip;   /* their number, and the shorts more per vertex (nuv) */
    uint8_t kind;            /* 0x41 or 0x42 */
    uint8_t faithful, builds, dependent;
    uint8_t records;         /* fn_80287C14's (fn_802A52C4's strips): the vertices name records of 28 bytes */
    NmBatch *batch;          /* and in its memory, the bones and the slots read */
    uint32_t bytes;          /* the batch's memory */
    uint32_t drawn;          /* the strips' vertices (Ninja's count, lbl_80347EF0) */
    uint8_t last_negative;
    uint16_t bone_count;
    const NmBone *bones;
    const uint16_t *slots;   /* the slots the strips read, once each */
    uint32_t slot_count, expected;
} NmStrips;

typedef struct NmRange {
    uint16_t first, count;
} NmRange;

enum { WHY_NATIVE, WHY_TYPE, WHY_COLOURS, WHY_KEPT, WHY_UNTEXTURED, WHY_CHANGING, WHY_LIMITS, WHY_COUNT };
static const char *const why_name[WHY_COUNT] = {"native", "other type", "vertex colours", "kept lists",
                                                "untextured strips", "changing", "limits"};

enum { FAIL_REAL, FAIL_BASE, FAIL_LOST, FAIL_CHAIN, FAIL_BONES, FAIL_SIZE, FAIL_COUNT };
static const char *const fail_name[FAIL_COUNT] = {"slot written for real", "added to a real slot", "chain lost",
                                                  "chain too long", "bones", "size"};

typedef struct NmEntry {
    struct NmEntry *next;
    const uint8_t *vlist, *plist;
    uint32_t vbytes, pbytes;
    uint8_t *copy;           /* vlist's bytes, then plist's, when converted */
    int why;                 /* WHY_NATIVE, or why it stays faithful */
    int skinned;             /* weighted chunks or none at all */
    int tree;                /* a model of fn_80287C14 (port_nm_tree_model): its chunks of type 0x2A */
    uint32_t serial;         /* a number of its own, in its chunks' hashes */
    uint32_t strip_vertices; /* its strips' vertices, for the counts */
    uint32_t dirty_seen;     /* the ranges stored for the GPU (port_nm_dirty) it was checked against */
    uint32_t check_at;       /* where the next part of its lists is compared with its copy */
    uint32_t checked_at;     /* the retrace + 1 its lists were last found unchanged in, 0 never */
    NmChunk *chunks;
    unsigned chunk_count;
    NmStrips *strips;
    unsigned strip_count, cursor;
    NmRange *external;       /* the slots its strips read that its own chunks do not store */
    unsigned external_count;
    uint32_t changes, used;
    uint32_t bytes;          /* its memory but the batches' and its own */
    uint32_t walk_notes[2];  /* nm_state.c's two walks' answers about its poly list (port_nm_walk_note), 0 none yet */
    uint8_t whole_scan;      /* port_nm_model_hidden: 1 its poly list keeps no list for later (chunks 4 and 5), 2 it does */
} NmEntry;

typedef struct Retired {
    struct Retired *next;
    void *memory;
    NmBatch *batch; /* the memory as a batch whose number still counts (retire_batch) */
    uint32_t frame;
} Retired;

static int enabled = -1;
static int in_lists; /* models drawn natively also into display lists being recorded (SOAL_NM_LISTS, default 1) */
/* Models of vertex chunks only met too (SOAL_NM_VERTEX_MODELS, default 1): a later model's chunk 5 draws the list
 * kept before them (chunk 4), whose strips read their slots and those of the models before. */
static int vertex_models;
int port_gx_list_natives(void);
void port_wg_write(const uint8_t *bytes, int count);
static const uint8_t *slot_base;
static NmEntry *buckets[BUCKETS];
static uint32_t serial;
static NmEvent events[EVENTS];
static NmLink links[LINKS];
static uint32_t event_head, link_head;
static uint32_t slot_last[SLOTS], slot_made[SLOTS], slot_hash[SLOTS];
/* Each record of type 0x2A met and not transformed: its implicit link (meet_records), and the one it was made from. */
static uint32_t record_last[RECORDS], record_made[RECORDS];
static uint32_t records_from = RECORDS, records_to; /* the entries of those that may not be zero: [from, to) */
static int record_marks; /* some record has a link */
static int trees = -1;   /* SOAL_NM_TREE */
static int third = -1;   /* SOAL_NM_THIRD */
int port_nm_marks; /* some slot has a chain (ninja_fast.c looks before calling port_nm_written) */
static int replaying;
static NmEntry *current;
/* The faithful model being drawn had the slots its strips read and do not store made (port_nm_model). */
static int externals_made;
static uint32_t current_events; /* the first event of the current model */
static uint32_t nm_result;
static Retired *retired;
static uint32_t memory_used, memory_limit;
static struct {
    uint32_t models[WHY_COUNT], model_vertices[WHY_COUNT], not_ready[2], not_ready_vertices[2], skinned_models, batches, vertices, blended, bones, strip_fallbacks,
        made_slots, lost, builds, changed, evicted, fails[FAIL_COUNT], built[2], built_vertices, built_blended,
        terms[4], bone_sizes[3], max_bones, mismatches, given_up, links, walk, dirty, dirty_since, list_batches,
        list_vertices, no_handle, kept_native, kept_faithful, tree_models[3], third_models[3], made_records, again;
    /* batches the screen shows nothing of, not drawn (cull): into the pipe, into a list, in a called list; their
     * vertices; boxed batches not tested because the view was not known; NM_LIST_VIEW written */
    uint32_t hidden[3], hidden_vertices, unboxed, view_unknown, view_marks, models_hidden;
    uint32_t since;
} stats;
static uint32_t stale_handles; /* lists' batches given up before the list was called (port_nm_batch) */
static uint32_t batch_serial;  /* NmBatch.serial */

/* Batches by number, for display lists (NM_LIST_DRAW): a slot and the slot's generation. */
#define HANDLES 16384u
static NmBatch *handle_batch[HANDLES];
static uint32_t handle_generation[HANDLES], handle_cursor;

static uint32_t handle_new(NmBatch *b)
{
    uint32_t n;
    for (n = 0; n < HANDLES; n++) {
        uint32_t i = (handle_cursor + n) & (HANDLES - 1);
        if (!handle_batch[i]) {
            handle_batch[i] = b;
            handle_cursor = i + 1;
            return i | (handle_generation[i] & 0x3FFFFu) << 14;
        }
    }
    stats.no_handle++;
    return NM_NO_HANDLE;
}

static void handle_drop(NmBatch *b)
{
    uint32_t i;
    if (!b || b->handle == NM_NO_HANDLE) return;
    i = b->handle & (HANDLES - 1);
    handle_batch[i] = NULL;
    handle_generation[i]++;
}

const NmBatch *port_nm_batch(uint32_t handle)
{
    uint32_t i = handle & (HANDLES - 1);
    if (handle != NM_NO_HANDLE && handle_batch[i] && (handle >> 14) == (handle_generation[i] & 0x3FFFFu)) {
        return handle_batch[i];
    }
    stale_handles++;
    return NULL;
}

/* -- reading the guest's lists ------------------------------------------------------------------------- */

static inline float be_float(const uint8_t *p)
{
    uint32_t word = be32(p);
    float value;
    memcpy(&value, &word, 4);
    return value;
}

static void *nm_alloc(uint32_t bytes)
{
    void *p = calloc(1, bytes ? bytes : 1);
    if (!p) port_fatal("Ninja native: no memory for %u bytes", bytes);
    memory_used += bytes;
    return p;
}

static void retire(void *memory, uint32_t bytes)
{
    Retired *r;
    if (!memory) return;
    r = malloc(sizeof *r);
    if (!r) port_fatal("Ninja native: no memory");
    r->memory = memory;
    r->batch = NULL;
    r->frame = port_frame;
    r->next = retired;
    retired = r;
    memory_used -= bytes;
}

/* A batch given up. Its number still counts for a second or more: a display list recorded before, and not called yet,
 * draws the model as it was then, as the console's list would (two flames of one model, its texture coordinates moved
 * between them: the first one's batch is given up while its list waits). */
static void retire_batch(NmBatch *b, uint32_t bytes)
{
    if (!b) return;
    retire(b, bytes);
    retired->batch = b;
}

/* Memory a frame drawn late may still read: freed a second after it was given up; a batch, first its number, and its
 * memory the next time. */
static void free_retired(void)
{
    Retired **at = &retired;
    while (*at) {
        Retired *r = *at;
        if (port_frame - r->frame > 60 && r->batch) {
            handle_drop(r->batch);
            r->batch = NULL;
            r->frame = port_frame;
            at = &r->next;
        } else if (port_frame - r->frame > 60) {
            *at = r->next;
            free(r->memory);
            free(r);
        } else {
            at = &r->next;
        }
    }
}

static unsigned bucket_of(const uint8_t *vlist, const uint8_t *plist)
{
    uint32_t key = ((uint32_t)(uintptr_t)plist >> 1) ^ ((uint32_t)(uintptr_t)vlist * 0x85EBCA6Bu);
    return (unsigned)(key * 2654435761u >> 20) & (BUCKETS - 1);
}

static inline uint32_t mix(uint32_t a, uint32_t b)
{
    a ^= b + 0x9E3779B9u + (a << 6) + (a >> 2);
    return a * 0x85EBCA6Bu ^ (a >> 13);
}

/* -- the chains ------------------------------------------------------------------------------------------ */

static inline int link_alive(uint32_t l)
{
    return l && link_head - l < LINKS;
}

static inline int event_alive(uint32_t e)
{
    return e && event_head - e < EVENTS;
}

/* A slot's link: an explicit one (links[]), or for a record stored (no link before it) one implicit in its id, so
 * that meeting a stored chunk costs a word per slot: bit 31, the event's low 19 bits, the record (below 4096). */
#define IMPLICIT 0x80000000u
#define IMPLICIT_RECORDS 4096u
static inline uint32_t new_link(void)
{
    uint32_t l = ++link_head;
    if (l & IMPLICIT) l = link_head = 1; /* older ids then read as dead: link_head - l wraps past LINKS */
    return l;
}

static inline int link_get(uint32_t l, NmLink *out)
{
    if (l & IMPLICIT) {
        out->event = event_head - ((event_head - ((l >> 12) & 0x7FFFFu)) & 0x7FFFFu);
        out->prev = 0;
        out->record = l & (IMPLICIT_RECORDS - 1);
        /* an event 2^19 older than the newest would pass for a live one: then at least a record it has */
        return event_alive(out->event) && out->record < events[out->event & (EVENTS - 1)].count;
    }
    if (!link_alive(l) || !event_alive(links[l & (LINKS - 1)].event)) return 0;
    *out = links[l & (LINKS - 1)];
    return 1;
}

static inline int stores(const NmEvent *ev)
{
    return ev->kind == 0x29 || (ev->flags & 0xFF00u) == 0;
}

static inline int pending(unsigned s)
{
    return slot_last[s] && slot_last[s] != slot_made[s];
}

static inline int record_pending(unsigned r)
{
    return record_last[r] && record_last[r] != record_made[r];
}

/* Record `r` made as fn_802A5D20 would have made it (port_ninja_pairs: the position and the normal by the chunk's
 * matrix, the colour copied). */
static void make_record(unsigned r)
{
    NmLink k;
    const NmEvent *ev;

    record_made[r] = record_last[r];
    if (!link_get(record_last[r], &k)) {
        stats.lost++;
        return;
    }
    ev = &events[k.event & (EVENTS - 1)];
    replaying = 1;
    port_ninja_pairs(1, (uint8_t *)slot_base + r * RECORD_BYTES, ev->source + k.record * RECORD_BYTES, RECORD_BYTES,
                     ev->matrix);
    replaying = 0;
    stats.made_records++;
}

/* The records not made yet that hold bytes of the buffer's [first, first + bytes). */
static void make_records_over(uint32_t first, uint32_t bytes)
{
    uint32_t r, last = (first + bytes - 1) / RECORD_BYTES;
    for (r = first / RECORD_BYTES; r <= last && r < RECORDS; r++) {
        if (record_pending(r)) make_record(r);
    }
}

/* The buffer's [first, first + bytes) about to be written whole (for real, or by a chunk met): the records not made
 * yet that its ends cut are made first (their other bytes stay), and every record in it is forgotten. A pending
 * record's bytes are all in slots marked SLOT_RECORDS: so is what a reader of a slot must make first. */
static void records_written(uint32_t first, uint32_t bytes)
{
    uint32_t last = first + bytes - 1, r0 = first / RECORD_BYTES, r1 = last / RECORD_BYTES, r, from, to;
    if (!records_to) return; /* no record met: most scenes */
    if (first % RECORD_BYTES && r0 < RECORDS && record_pending(r0)) make_record(r0);
    if ((last + 1) % RECORD_BYTES && r1 < RECORDS && record_pending(r1)) make_record(r1);
    from = r0 > records_from ? r0 : records_from;
    to = r1 + 1 < records_to ? r1 + 1 : records_to;
    for (r = from; r < to; r++) record_last[r] = record_made[r] = 0;
    if (r0 <= records_from && r1 + 1 >= records_to) records_from = RECORDS, records_to = 0; /* none left */
}

/* The slot made from its chain, as the faithful transforms would have made it: the links since the last
 * store (or since it was last made), oldest first. */
static void make_slot(unsigned s)
{
    uint32_t l = slot_last[s], made = slot_made[s];
    NmLink chain[CHAIN];
    int n = 0, i;

    if (l == SLOT_RECORDS) { /* bytes of records (meet_records): those records made */
        slot_last[s] = slot_made[s] = 0;
        make_records_over(s * SLOT_BYTES, SLOT_BYTES);
        return;
    }
    slot_made[s] = slot_last[s];
    while (l && l != made) {
        if (n == CHAIN || !link_get(l, &chain[n])) {
            stats.lost++;
            return;
        }
        if (stores(&events[chain[n++].event & (EVENTS - 1)])) break;
        l = chain[n - 1].prev;
    }
    replaying = 1;
    for (i = n - 1; i >= 0; i--) {
        const NmLink *k = &chain[i];
        const NmEvent *ev = &events[k->event & (EVENTS - 1)];
        if (ev->kind == 0x29) {
            port_ninja_pairs(1, (uint8_t *)slot_base + s * SLOT_BYTES, ev->source + k->record * 24, SLOT_BYTES,
                             ev->matrix);
        } else {
            port_ninja_weighted(1, (uint8_t *)slot_base + ev->first * SLOT_BYTES, ev->source + k->record * 28,
                                ev->flags, ev->matrix, ev->scale);
        }
    }
    replaying = 0;
    stats.made_slots++;
}

void port_nm_written(const uint8_t *dst, uint32_t bytes)
{
    uint32_t first, last, s;

    if (replaying || !slot_base || dst < slot_base || dst >= slot_base + SLOTS * SLOT_BYTES || !bytes) return;
    first = (uint32_t)(dst - slot_base);
    last = first + bytes - 1;
    /* a slot written in part keeps its other part: made first */
    if (first % SLOT_BYTES && pending(first / SLOT_BYTES)) make_slot(first / SLOT_BYTES);
    if ((last + 1) % SLOT_BYTES && last / SLOT_BYTES < SLOTS && pending(last / SLOT_BYTES)) make_slot(last / SLOT_BYTES);
    for (s = first / SLOT_BYTES; s <= last / SLOT_BYTES && s < SLOTS; s++) slot_last[s] = slot_made[s] = slot_hash[s] = 0;
    if (record_marks) records_written(first, bytes);
}

void port_nm_read(const uint8_t *dst, uint32_t bytes)
{
    uint32_t first, last, s;

    if (replaying || !slot_base || dst < slot_base || dst >= slot_base + SLOTS * SLOT_BYTES || !bytes) return;
    first = (uint32_t)(dst - slot_base) / SLOT_BYTES;
    last = ((uint32_t)(dst - slot_base) + bytes - 1) / SLOT_BYTES;
    for (s = first; s <= last && s < SLOTS; s++) {
        if (pending(s)) make_slot(s);
    }
}

/* Implicit links name an event by its low 19 bits: every 2^18 events those of dead events are dropped (from the
 * slots' last and made links), so that none can be taken for a live one or for a later store. */
static void sweep_implicit(void)
{
    unsigned s;
    for (s = 0; s < SLOTS; s++) {
        NmLink k;
        if (slot_last[s] != SLOT_RECORDS && (slot_last[s] & IMPLICIT) && !link_get(slot_last[s], &k)) slot_last[s] = 0;
        if ((slot_made[s] & IMPLICIT) && !link_get(slot_made[s], &k)) slot_made[s] = 0;
    }
    for (s = 0; s < RECORDS && record_marks; s++) {
        NmLink k;
        if (record_last[s] && !link_get(record_last[s], &k)) record_last[s] = 0;
        if (record_made[s] && !link_get(record_made[s], &k)) record_made[s] = 0;
    }
}

/* A chunk of the current model met and not transformed: an event, and a link in each slot it writes. */
/* Ninja's matrix (12 words, guest memory) copied as it is: word by word (a copy of more than 16 bytes is a call of
 * memcpy). */
typedef uint32_t __attribute__((may_alias)) MatrixWord;
static inline void copy_matrix(uint8_t *to, const uint8_t *from)
{
    MatrixWord *t = (MatrixWord *)(void *)to;
    const MatrixWord *f = (const MatrixWord *)(const void *)from;
    t[0] = f[0], t[1] = f[1], t[2] = f[2], t[3] = f[3], t[4] = f[4], t[5] = f[5];
    t[6] = f[6], t[7] = f[7], t[8] = f[8], t[9] = f[9], t[10] = f[10], t[11] = f[11];
}

static void meet(const NmChunk *c, const uint8_t *matrix, float scale)
{
    NmEvent *ev;
    uint32_t e = ++event_head, i;

    if (!e) e = ++event_head;
    if (!(e & 0x3FFFFu)) sweep_implicit();
    ev = &events[e & (EVENTS - 1)];
    ev->source = c->source, ev->scale = scale, ev->first = c->first, ev->flags = c->flags, ev->kind = c->kind;
    ev->count = c->count;
    copy_matrix(ev->matrix, matrix);
    if (record_marks) { /* records not made under the slots it writes: made or forgotten first (records_written) */
        if (c->kind == 0x29) {
            records_written(c->first * SLOT_BYTES, c->count * SLOT_BYTES);
        } else {
            for (i = 0; i < c->count; i++) {
                if (slot_last[c->slots[i]] == SLOT_RECORDS) make_slot(c->slots[i]);
            }
        }
    }
    if (c->count < IMPLICIT_RECORDS && (c->kind == 0x29 || (c->flags & 0xFF00u) == 0)) { /* stored: implicit links */
        uint32_t tag = IMPLICIT | (e & 0x7FFFFu) << 12, hash = c->hash;
        if (c->kind == 0x29) { /* ~15,000 slots a game frame: four at a time (tag | i is tag + i, i below 4096) */
            uint32_t *last = &slot_last[c->first], *hashes = &slot_hash[c->first], count = c->count;
            for (i = 0; i + 4 <= count; i += 4) {
                uint32_t v = tag + i;
                last[i] = v, last[i + 1] = v + 1, last[i + 2] = v + 2, last[i + 3] = v + 3;
                hashes[i] = hash, hashes[i + 1] = hash, hashes[i + 2] = hash, hashes[i + 3] = hash;
            }
            for (; i < count; i++) last[i] = tag + i, hashes[i] = hash;
        } else {
            for (i = 0; i < c->count; i++) slot_last[c->slots[i]] = tag | i, slot_hash[c->slots[i]] = hash;
        }
    } else if (c->kind == 0x29) {
        for (i = 0; i < c->count; i++) {
            unsigned s = c->first + i;
            uint32_t l = new_link();
            NmLink *k = &links[l & (LINKS - 1)];
            k->event = e, k->prev = 0, k->record = i;
            slot_last[s] = l;
            slot_hash[s] = c->hash;
        }
    } else if ((c->flags & 0xFF00u) == 0) {
        for (i = 0; i < c->count; i++) {
            unsigned s = c->slots[i];
            uint32_t l = new_link();
            NmLink *k = &links[l & (LINKS - 1)];
            k->event = e, k->prev = 0, k->record = i;
            slot_last[s] = l;
            slot_hash[s] = c->hash;
        }
    } else {
        for (i = 0; i < c->count; i++) {
            unsigned s = c->slots[i];
            uint32_t l = new_link();
            NmLink *k = &links[l & (LINKS - 1)];
            k->event = e, k->prev = slot_last[s], k->record = i;
            slot_last[s] = l;
            slot_hash[s] = mix(slot_hash[s] ^ 0x5BD1E995u, c->hash);
        }
    }
    stats.links += c->count;
    port_nm_marks = 1;
}

/* A chunk of type 0x2A of a model of fn_80287C14 met and not transformed (it stores every record): an event, and in
 * each record it writes an implicit link. The slots under its records are marked (SLOT_RECORDS), after those its ends
 * cut are made, so that a reader of them makes the records first. */
static void meet_records(const NmChunk *c, const uint8_t *matrix)
{
    uint32_t e = ++event_head, i, first = c->first * RECORD_BYTES, bytes = c->count * RECORD_BYTES, tag;
    uint32_t s0 = first / SLOT_BYTES, s1 = (first + bytes - 1) / SLOT_BYTES, s;
    NmEvent *ev;

    if (!e) e = ++event_head;
    if (!(e & 0x3FFFFu)) sweep_implicit();
    ev = &events[e & (EVENTS - 1)];
    ev->source = c->source, ev->scale = 0.0f, ev->first = c->first, ev->flags = c->flags, ev->kind = c->kind;
    ev->count = c->count;
    copy_matrix(ev->matrix, matrix);
    if (first % SLOT_BYTES && pending(s0)) make_slot(s0);
    if ((first + bytes) % SLOT_BYTES && s1 < SLOTS && pending(s1)) make_slot(s1);
    for (s = s0; s <= s1 && s < SLOTS; s++) slot_last[s] = SLOT_RECORDS, slot_made[s] = slot_hash[s] = 0;
    tag = IMPLICIT | (e & 0x7FFFFu) << 12;
    for (i = 0; i < c->count; i++) record_last[c->first + i] = tag | i;
    if (c->count) {
        if (c->first < records_from) records_from = c->first;
        if (c->first + c->count > records_to) records_to = c->first + c->count;
    }
    stats.links += c->count;
    port_nm_marks = record_marks = 1;
}

/* -- batches the screen shows nothing of (SOAL_NM_CULL, default 1) ----------------------------------------
 * A batch has for each of its bones the box of the positions that bone transforms (build; none when a vertex is
 * built from terms with a negative weight, or weights that add up to more than one). A bone's matrix (Ninja's) takes its box
 * into view space when the position matrix is the identity (fn_8029C8A0 loads it before a model's lists:
 * port_gx_view_identity); the projection, the viewport and the scissor box offset then say where on the screen
 * each point falls (ninja_native.h, NM_VIEW_WORDS). The batch is not drawn when every box is on the far side of
 * one same edge of the picture: left of pixel 0 or right of 640, above 0 or below 528 (what the software
 * rasterizer and the PICA can show at most; the game's scissor box only makes that smaller), by
 * `port_nm_cull_margin` pixels more; or before the near plane, or past the far one when the console clips there.
 * (A vertex built from terms lies among its terms' points, each in its bone's box: beyond the edge with them. When
 * its weights add up to less than one, as bytes over 255 often do (254/255), it is such a point drawn toward the
 * eye: still beyond the picture's edges, which pass through the eye, but not the depth planes; a batch with one is
 * tested against the picture's edges only, NmBatch.box_edges.)
 * The depth planes are only used with the whole depth range in the viewport (the PICA's clip volume is the
 * console's then). Each comparison keeps a ten-thousandth of the sizes compared as room for what the arithmetic
 * of each drawer rounds another way, so a batch is only left out when it is clearly outside. An orthographic
 * projection: never. */
float port_nm_cull_margin = 2.0f;
float port_nm_cull_wide;
int port_gx_view_identity(void);             /* GXTransform.c */
int port_gx_view_shadow(uint32_t *words);    /* ... the library's last values, for a list being recorded */
int port_gx_view_shadow_epoch(uint32_t *epoch);
uint32_t port_gx_native_context(void);       /* gfx_fifo.c: the stream a command goes into */
static int cull = -1;
static int model_cull = -1; /* SOAL_NM_MODEL_CULL (port_nm_model_hidden) */
static int cull_at_call;       /* a list's guess was wrong once (port_nm_view_differs): lists' batches tested at the call */
static uint32_t view_differed; /* how often */

typedef struct NmView {
    uint32_t words[NM_VIEW_WORDS];
    uint32_t epoch; /* view_now: the number its source gave with the words */
    float margin, wide;
    int valid, usable, depth, far;
    /* a point's pixel x times its w is xa x + xb z in view space: left of the picture when xa x + xl z < 0, right of
     * it when xa x + xr z > 0; the same for y; before the near plane when zn z + zd < 0, past the far one when
     * zf z + zd > 0 */
    float xa, xl, xr, ya, yt, yb, zn, zf, zd;
} NmView;
static NmView view_pipe, view_list, view_call;

static void view_derive(NmView *v, const uint32_t *words)
{
    float f[12], ox, oy;
    unsigned i;

    memcpy(v->words, words, sizeof v->words);
    v->margin = port_nm_cull_margin;
    v->wide = port_nm_cull_wide;
    v->valid = 1;
    for (i = 0; i < 12; i++) memcpy(&f[i], &words[i < 6 ? i : i + 1], 4); /* the projection's six, the viewport's six */
    v->usable = words[6] == 0; /* GX_PERSPECTIVE */
    for (i = 0; i < 12; i++) {
        if (!(fabsf(f[i]) < 1.0e30f)) v->usable = 0;
    }
    if (!v->usable) return;
    /* f[6..11]: the viewport's scales of x, y, z and its offsets; pixel = offset + scale * clip / w - box offset */
    ox = f[9] - (float)((words[13] & 0x3FF) * 2);
    oy = f[10] - (float)((words[13] >> 10 & 0x3FF) * 2);
    v->xa = f[6] * f[0];
    v->xl = f[6] * f[1] - ox - v->margin - v->wide;
    v->xr = f[6] * f[1] - ox + 640.0f + v->margin + v->wide;
    v->ya = f[7] * f[2];
    v->yt = f[7] * f[3] - oy - v->margin;
    v->yb = f[7] * f[3] - oy + 528.0f + v->margin;
    v->depth = f[8] == f[11] && f[11] == 16777215.0f;
    v->far = !(words[14] & 1);
    v->zn = f[4] - 1.0f;
    v->zf = f[4] + 1.0e-6f;
    v->zd = f[5];
}

#define CULL_ROOM 1.0e-4f

/* The edges the box (centre, half sides) is wholly beyond under matrix `m`, a bit each: left, right, top, bottom,
 * near, far. */
static unsigned box_beyond(const NmView *v, const float *box, const float *m)
{
    float cx = box[0], cy = box[1], cz = box[2], ex = box[3], ey = box[4], ez = box[5];
    float x = (m[0] * cx + m[1] * cy) + (m[2] * cz + m[3]);
    float y = (m[4] * cx + m[5] * cy) + (m[6] * cz + m[7]);
    float z = (m[8] * cx + m[9] * cy) + (m[10] * cz + m[11]);
    float rx = fabsf(m[0]) * ex + fabsf(m[1]) * ey + fabsf(m[2]) * ez;
    float ry = fabsf(m[4]) * ex + fabsf(m[5]) * ey + fabsf(m[6]) * ez;
    float rz = fabsf(m[8]) * ex + fabsf(m[9]) * ey + fabsf(m[10]) * ez;
    float sx = fabsf(x) + rx, sy = fabsf(y) + ry, sz = fabsf(z) + rz, a, c;
    unsigned beyond = 0;

    /* a function a x + c z of the box's points lies within its value at the centre, give or take |a| rx + |c| rz */
    a = fabsf(v->xa), c = fabsf(v->xl);
    if (v->xa * x + v->xl * z + (a * rx + c * rz) < -CULL_ROOM * (a * sx + c * sz)) beyond |= 1;
    c = fabsf(v->xr);
    if (v->xa * x + v->xr * z - (a * rx + c * rz) > CULL_ROOM * (a * sx + c * sz)) beyond |= 2;
    a = fabsf(v->ya), c = fabsf(v->yt);
    if (v->ya * y + v->yt * z + (a * ry + c * rz) < -CULL_ROOM * (a * sy + c * sz)) beyond |= 4;
    c = fabsf(v->yb);
    if (v->ya * y + v->yb * z - (a * ry + c * rz) > CULL_ROOM * (a * sy + c * sz)) beyond |= 8;
    if (v->depth) {
        c = fabsf(v->zn);
        if (v->zn * z + v->zd + c * rz < -CULL_ROOM * (c * sz + fabsf(v->zd))) beyond |= 16;
        c = fabsf(v->zf);
        if (v->far && v->zf * z + v->zd - c * rz > CULL_ROOM * (c * sz + fabsf(v->zd))) beyond |= 32;
    }
    return beyond;
}

/* Whether the screen shows nothing of the batch under its bones' matrices: every box beyond one same edge. */
static int view_hides(const NmView *v, const NmBatch *b, const float *matrices, unsigned bones)
{
    unsigned beyond = b->box_edges, i;
    for (i = 0; i < bones && beyond; i++) {
        const float *box = b->boxes + 6 * i;
        if (box[3] < 0.0f) continue; /* a bone that transforms nothing */
        beyond &= box_beyond(v, box, matrices + 12 * i);
    }
    return beyond != 0;
}

/* The view of a draw written now: into the pipe (the framer's registers) or, `listed`, into the display list being
 * recorded (the GX library's last values); NULL when it is not known. Derived again only when its source's number
 * says a word changed. */
static NmView *view_now(int listed)
{
    NmView *v = listed ? &view_list : &view_pipe;
    uint32_t epoch, words[NM_VIEW_WORDS];

    if (!(listed ? port_gx_view_shadow_epoch(&epoch) : port_gx_view_framed_epoch(&epoch))) return NULL;
    if (!v->valid || v->epoch != epoch || v->margin != port_nm_cull_margin || v->wide != port_nm_cull_wide) {
        if (!(listed ? port_gx_view_shadow(words) : port_gx_view_framed(words))) return NULL;
        view_derive(v, words);
        v->epoch = epoch;
    }
    return v;
}

static int view_test(NmView *v, const uint32_t *words, const NmBatch *b, const float *matrices, unsigned bones)
{
    if (!v->valid || v->margin != port_nm_cull_margin || v->wide != port_nm_cull_wide ||
        memcmp(v->words, words, sizeof v->words)) {
        view_derive(v, words);
    }
    return v->usable && view_hides(v, b, matrices, bones);
}

/* gfx_fifo.c's framer, for a batch in a called list (cull_at_call): the registers' words are its own. */
int port_nm_hidden(const NmBatch *batch, const float *matrices, unsigned bones, const uint32_t *words)
{
    if (!view_test(&view_call, words, batch, matrices, bones)) return 0;
    stats.hidden[2]++;
    stats.hidden_vertices += batch->vertex_count;
    return 1;
}

int port_nm_cull_at_call(void)
{
    return cull > 0 && cull_at_call;
}

/* The framer met an NM_LIST_VIEW whose words are not the registers': the batches left out of that list were tested
 * with a view the list was not called with. */
void port_nm_view_differs(void)
{
    if (!view_differed++) {
        port_log("Ninja native: a display list was called with another view than the one its batches were tested "
                 "with while it was recorded (retrace %u): from now on they are tested when the list is called",
                 port_frame);
    }
    cull_at_call = 1;
}

/* Batches were left out of the display list being recorded for the view `v` (view_now's): the list says so, once a
 * view. */
static void view_mark(const NmView *v)
{
    static uint32_t marked_context = ~0u, marked_epoch;
    uint32_t context = port_gx_native_context();
    uint8_t command[NM_LIST_VIEW_BYTES];

    if (context == marked_context && marked_epoch == v->epoch) return;
    command[0] = NM_LIST_VIEW, command[1] = command[2] = command[3] = 0;
    memcpy(command + 4, v->words, 4 * NM_VIEW_WORDS);
    port_wg_write(command, (int)sizeof command);
    marked_context = context;
    marked_epoch = v->epoch;
    stats.view_marks++;
}

/* -- meshes ---------------------------------------------------------------------------------------------- */

typedef struct Builder {
    NmVertex *vertices;
    uint32_t count;
    NmTerm *terms;
    uint32_t term_count, term_room;
    uint32_t *hash;          /* (slot, uv) packed into a table of indices + 1 */
    uint64_t *keys;
    uint32_t hash_size;
    float scale;
    struct {
        uint32_t event, uses;
        NmBone bone;
    } bones[NM_BONES];
    unsigned bone_count;
    uint16_t *slots;
    uint32_t slot_count;
    uint8_t *colours;        /* fn_80287C14's: each vertex's colour */
    int fail;
} Builder;

static uint32_t slot_seen[SLOTS], build_stamp;

static unsigned bone_of(Builder *b, uint32_t event, unsigned slot, unsigned depth)
{
    unsigned i;
    for (i = 0; i < b->bone_count; i++) {
        if (b->bones[i].event == event) return i;
    }
    if (b->bone_count == NM_BONES) {
        b->fail = FAIL_BONES + 1;
        return 0;
    }
    b->bones[i].event = event, b->bones[i].uses = 0;
    b->bones[i].bone.slot = (uint16_t)slot, b->bones[i].bone.depth = (uint8_t)depth;
    return b->bone_count++;
}

/* The mesh vertex for the strip vertex whose slot is `slot` and whose texture coordinate is at `uv`: the
 * slot's chain, oldest link first. */
static uint16_t vertex_of(Builder *b, unsigned slot, const uint8_t *uv)
{
    uint64_t key = (uint64_t)slot << 32 | be32(uv);
    uint32_t h = (uint32_t)((key * 0x9E3779B97F4A7C15ull) >> 40) & (b->hash_size - 1), l;
    NmLink chain[CHAIN];
    NmVertex *v;
    int n = 0, i;

    while (b->hash[h]) {
        if (b->keys[b->hash[h] - 1] == key) return (uint16_t)(b->hash[h] - 1);
        h = (h + 1) & (b->hash_size - 1);
    }
    if (slot >= SLOTS || !(l = slot_last[slot])) {
        b->fail = FAIL_REAL + 1;
        return 0;
    }
    for (;;) {
        if (n == CHAIN) {
            b->fail = FAIL_CHAIN + 1;
            return 0;
        }
        if (!link_get(l, &chain[n])) {
            b->fail = FAIL_LOST + 1;
            return 0;
        }
        if (stores(&events[chain[n++].event & (EVENTS - 1)])) break;
        if (!(l = chain[n - 1].prev)) {
                b->fail = FAIL_BASE + 1;
            return 0;
        }
    }
    if (slot_seen[slot] != build_stamp) {
        slot_seen[slot] = build_stamp;
        b->slots[b->slot_count++] = (uint16_t)slot;
    }

    v = &b->vertices[b->count];
    v->uv[0] = (int16_t)be16(uv), v->uv[1] = (int16_t)be16(uv + 2);
    v->st[0] = (float)v->uv[0] * b->scale, v->st[1] = (float)v->uv[1] * b->scale;
    if (b->term_count + (uint32_t)n > b->term_room) {
        b->term_room = (b->term_count + (uint32_t)n) * 2 + 64;
        b->terms = realloc(b->terms, b->term_room * sizeof *b->terms);
        if (!b->terms) port_fatal("Ninja native: no memory");
    }
    if (b->term_count + (uint32_t)n > 0xFFFF) {
        b->fail = FAIL_SIZE + 1;
        return 0;
    }
    v->first = (uint16_t)b->term_count;
    v->terms = (uint8_t)n;
    for (i = n - 1; i >= 0; i--) {
        const NmLink *k = &chain[i];
        const NmEvent *ev = &events[k->event & (EVENTS - 1)];
        NmTerm *t = &b->terms[b->term_count++];
        const uint8_t *r = ev->source + k->record * (ev->kind == 0x29 ? 24u : 28u);
        t->position[0] = be_float(r), t->position[1] = be_float(r + 4), t->position[2] = be_float(r + 8);
        t->weight = ev->kind == 0x29 ? 1.0f : (float)(be32(r + 24) >> 16) * ev->scale;
        t->add = (uint8_t)!stores(ev);
        t->bone = (uint8_t)bone_of(b, k->event, slot, (unsigned)i);
        if (i == 0) {
            v->normal[0] = be_float(r + 12), v->normal[1] = be_float(r + 16), v->normal[2] = be_float(r + 20);
            v->bone = t->bone;
        }
    }
    if (n == 1 && !b->terms[v->first].add && b->terms[v->first].weight == 1.0f) {
        /* one bone's: no terms */
        v->position[0] = b->terms[v->first].position[0];
        v->position[1] = b->terms[v->first].position[1];
        v->position[2] = b->terms[v->first].position[2];
        v->terms = 0, v->first = 0;
        b->term_count--;
        b->bones[v->bone].uses++;
    } else {
        v->position[0] = v->position[1] = v->position[2] = 0.0f;
    }
    b->keys[b->count] = key;
    b->hash[h] = ++b->count;
    return (uint16_t)(b->count - 1);
}

/* The mesh vertex for a strip vertex of fn_802A52C4 (fn_80287C14's models) whose record is `r` and whose texture
 * coordinate is at `uv`: the record as the current model's chunk met stores it, its colour as it is. A record no chunk
 * of the current model wrote is not done here. */
static uint16_t vertex_of_record(Builder *b, int r, const uint8_t *uv)
{
    uint64_t key = (uint64_t)(uint32_t)r << 32 | be32(uv);
    uint32_t h = (uint32_t)((key * 0x9E3779B97F4A7C15ull) >> 40) & (b->hash_size - 1);
    const NmEvent *ev;
    const uint8_t *q;
    NmVertex *v;
    NmLink k;

    while (b->hash[h]) {
        if (b->keys[b->hash[h] - 1] == key) return (uint16_t)(b->hash[h] - 1);
        h = (h + 1) & (b->hash_size - 1);
    }
    if (r < 0 || r >= RECORDS || !record_last[r] || !link_get(record_last[r], &k) ||
        (int32_t)(k.event - current_events) < 0) {
        b->fail = FAIL_REAL + 1;
        return 0;
    }
    ev = &events[k.event & (EVENTS - 1)];
    q = ev->source + k.record * RECORD_BYTES;
    v = &b->vertices[b->count];
    v->uv[0] = (int16_t)be16(uv), v->uv[1] = (int16_t)be16(uv + 2);
    v->st[0] = (float)v->uv[0] * b->scale, v->st[1] = (float)v->uv[1] * b->scale;
    v->position[0] = be_float(q), v->position[1] = be_float(q + 4), v->position[2] = be_float(q + 8);
    v->normal[0] = be_float(q + 12), v->normal[1] = be_float(q + 16), v->normal[2] = be_float(q + 20);
    memcpy(b->colours + 4 * b->count, q + 24, 4);
    v->terms = 0, v->first = 0;
    v->bone = (uint8_t)bone_of(b, k.event, (unsigned)r, 0);
    b->bones[v->bone].uses++;
    b->keys[b->count] = key;
    b->hash[h] = ++b->count;
    return (uint16_t)(b->count - 1);
}

/* The mesh of strip chunk `s` from the chains of the slots it reads now (fn_802A49F4's strips; each
 * vertex's texture coordinate is read where the console's strip reads it: from the strip's first record
 * on, 6 bytes a vertex). 0 and the reason counted when it cannot be. */
static int build(NmStrips *s)
{
    static const uint8_t no_uv[4];
    unsigned step = 2 * ((s->kind == 0x40 ? 1 : 3) + s->skip), k, total = 0, triangles = 0, i, order[NM_BONES],
             remap[NM_BONES];
    const uint8_t *q = s->at;
    Builder b;
    NmBatch *batch;
    uint16_t *indices, *local;
    uint8_t *negative, *at;
    uint32_t t = 0, bytes, expected = 0;

    memset(&b, 0, sizeof b);
    for (k = 0; k < s->strips; k++) {
        int length = (int16_t)be16(q);
        if (length < 0) length = -length;
        total += (unsigned)length;
        if (length > 2) triangles += (unsigned)length - 2;
        q += 2 + (unsigned)length * step;
    }
    if (total > 65535) {
        stats.fails[FAIL_SIZE]++;
        return 0;
    }
    if (++build_stamp == 0) {
        memset(slot_seen, 0, sizeof slot_seen);
        build_stamp = 1;
    }
    b.vertices = malloc((total ? total : 1) * sizeof *b.vertices);
    b.keys = malloc((total ? total : 1) * sizeof *b.keys);
    b.slots = malloc((total ? total : 1) * sizeof *b.slots);
    for (b.hash_size = 16; b.hash_size < total * 2; b.hash_size *= 2) {
    }
    b.hash = calloc(b.hash_size, sizeof *b.hash);
    if (s->records) {
        b.colours = malloc((total ? total : 1) * 4);
        if (!b.colours) port_fatal("Ninja native: no memory");
    }
    local = malloc((total ? total : 1) * sizeof *local);
    indices = malloc((triangles ? triangles : 1) * 3 * sizeof *indices);
    negative = malloc(triangles ? triangles : 1);
    if (!b.vertices || !b.keys || !b.slots || !b.hash || !local || !indices || !negative) {
        port_fatal("Ninja native: no memory");
    }
    b.scale = s->kind == 0x41 ? 1.0f / 256.0f : 1.0f / 1024.0f;

    q = s->at;
    for (k = 0; k < s->strips && !b.fail; k++) {
        int length = (int16_t)be16(q), neg = length < 0;
        const uint8_t *record = q + 2;
        if (neg) length = -length;
        for (i = 0; i < (unsigned)length && !b.fail; i++) {
            if (s->records) { /* fn_802A52C4: the coordinates from the strip's first record on, 6 bytes a vertex */
                local[i] = vertex_of_record(&b, (int16_t)be16(record + i * step), record + 2 + 6 * i);
            } else {
                local[i] = vertex_of(&b, be16(record + i * step), s->kind == 0x40 ? no_uv : record + i * step + 2);
            }
        }
        for (i = 2; i < (unsigned)length && !b.fail; i++) {
            uint16_t a = local[i - 2 + (i & 1)], c = local[i - 1 - (i & 1)], d = local[i];
            const uint8_t *ra = record + (i - 2) * step, *rb = record + (i - 1) * step, *rc = record + i * step;
            /* a triangle with two corners on one slot has no area (the joins of a strip set) */
            if (be16(ra) == be16(rb) || be16(rb) == be16(rc) || be16(ra) == be16(rc)) continue;
            indices[3 * t] = a, indices[3 * t + 1] = c, indices[3 * t + 2] = d;
            negative[t++] = (uint8_t)neg;
        }
        s->last_negative = (uint8_t)neg;
        q = record + (unsigned)length * step;
    }
    s->drawn = total;
    if (b.fail) {
        stats.fails[b.fail - 1]++;
        free(b.vertices), free(b.keys), free(b.slots), free(b.hash), free(b.terms), free(local), free(indices),
            free(negative), free(b.colours);
        return 0;
    }

    /* the bones that most vertices use alone first: the palette's slots are theirs */
    for (i = 0; i < b.bone_count; i++) order[i] = i;
    for (i = 1; i < b.bone_count; i++) {
        unsigned j = i, o = order[i];
        while (j > 0 && b.bones[order[j - 1]].uses < b.bones[o].uses) order[j] = order[j - 1], j--;
        order[j] = o;
    }
    for (i = 0; i < b.bone_count; i++) remap[order[i]] = i;
    for (i = 0; i < b.count; i++) b.vertices[i].bone = (uint8_t)remap[b.vertices[i].bone];
    for (i = 0; i < b.term_count; i++) b.terms[i].bone = (uint8_t)remap[b.terms[i].bone];
    s->dependent = 0;
    for (i = 0; i < b.bone_count; i++) {
        if ((int32_t)(b.bones[i].event - current_events) < 0) s->dependent = 1;
    }
    for (i = 0; i < b.slot_count; i++) expected += slot_hash[b.slots[i]];

    bytes = sizeof *batch + b.count * sizeof(NmVertex) + b.term_count * sizeof(NmTerm) +
            b.bone_count * sizeof(NmBone) + 3 * t * sizeof(uint16_t) + b.slot_count * sizeof(uint16_t) + t + 8 +
            (b.colours ? 4 * b.count : 0) + 4 + b.bone_count * 6 * sizeof(float);
    batch = nm_alloc(bytes);
    at = (uint8_t *)(batch + 1);
    memcpy(at, b.vertices, b.count * sizeof(NmVertex));
    batch->vertices = (const NmVertex *)at;
    at += b.count * sizeof(NmVertex);
    memcpy(at, b.terms, b.term_count * sizeof(NmTerm));
    batch->terms = (const NmTerm *)at;
    at += b.term_count * sizeof(NmTerm);
    {
        NmBone *bones = (NmBone *)at;
        for (i = 0; i < b.bone_count; i++) bones[i] = b.bones[order[i]].bone;
        s->bones = bones;
        at += b.bone_count * sizeof(NmBone);
    }
    at = (uint8_t *)(((uintptr_t)at + 1) & ~(uintptr_t)1);
    memcpy(at, indices, 3 * t * sizeof *indices);
    batch->indices = (const uint16_t *)at;
    at += 3 * t * sizeof *indices;
    memcpy(at, b.slots, b.slot_count * sizeof *b.slots);
    s->slots = (const uint16_t *)at;
    at += b.slot_count * sizeof *b.slots;
    memcpy(at, negative, t);
    batch->negative = at;
    at += t;
    if (b.colours) {
        memcpy(at, b.colours, 4 * b.count);
        batch->colours = at;
        at += 4 * b.count;
    }
    batch->vertex_count = b.count;
    batch->index_count = 3 * t;
    for (i = 0; i < b.count; i++) batch->blended += b.vertices[i].terms != 0;
    if (b.count && b.bone_count) { /* each bone's box of the positions it transforms (above, the test) */
        float *boxes = (float *)(((uintptr_t)at + 3) & ~(uintptr_t)3), low[NM_BONES][3], high[NM_BONES][3];
        int ok = b.bone_count <= NM_BONES;
        uint32_t edges = 0x3F;
        for (i = 0; i < b.bone_count && ok; i++) {
            for (k = 0; k < 3; k++) low[i][k] = 3.0e38f, high[i][k] = -3.0e38f;
        }
#define BOX_ADD(bone_, position_)                                                                                      \
    do {                                                                                                               \
        unsigned box_bone = (bone_);                                                                                   \
        if (box_bone >= b.bone_count) {                                                                                \
            ok = 0;                                                                                                    \
            break;                                                                                                     \
        }                                                                                                              \
        for (k = 0; k < 3; k++) {                                                                                      \
            float box_value = (position_)[k];                                                                          \
            if (!(fabsf(box_value) < 1.0e30f)) ok = 0;                                                                 \
            if (box_value < low[box_bone][k]) low[box_bone][k] = box_value;                                            \
            if (box_value > high[box_bone][k]) high[box_bone][k] = box_value;                                          \
        }                                                                                                              \
    } while (0)
        for (i = 0; i < b.count && ok; i++) {
            const NmVertex *v = &b.vertices[i];
            if (!v->terms) {
                BOX_ADD(v->bone, v->position);
            } else { /* built from terms: among their points when the weights are not negative and add up to one */
                float sum = 0.0f;
                unsigned n;
                if ((uint32_t)v->first + v->terms > b.term_count) ok = 0;
                for (n = 0; n < v->terms && ok; n++) {
                    const NmTerm *term = &b.terms[v->first + n];
                    if (!(term->weight >= 0.0f)) ok = 0;
                    sum = term->add ? sum + term->weight : term->weight;
                    BOX_ADD(term->bone, term->position);
                }
                /* weights of bytes over 255 often add up to 254/255: the vertex is then that much nearer the eye than
                 * a point among its terms' points, which is beyond the picture's edges with it but not the depths */
                if (!(sum >= 1.0e-3f && sum <= 1.0f + 1.0e-5f)) ok = 0;
                else if (sum < 1.0f - 1.0e-5f) edges = 0x0F;
            }
        }
#undef BOX_ADD
        if (ok) {
            for (i = 0; i < b.bone_count; i++) {
                float *box = boxes + 6 * i;
                for (k = 0; k < 3; k++) {
                    float centre = 0.5f * (low[i][k] + high[i][k]), up = high[i][k] - centre, down = centre - low[i][k];
                    box[k] = low[i][k] <= high[i][k] ? centre : 0.0f;
                    box[3 + k] = low[i][k] <= high[i][k] ? (up > down ? up : down) : -1.0f;
                }
            }
        }
        batch->boxes = ok ? boxes : NULL;
        batch->box_edges = edges;
    }
    batch->handle = handle_new(batch);
    batch->serial = ++batch_serial;
    s->batch = batch;
    s->bytes = bytes;
    s->bone_count = (uint16_t)b.bone_count;
    s->slot_count = b.slot_count;
    s->expected = expected;

    stats.built[s->dependent]++;
    stats.built_vertices += b.count;
    stats.built_blended += batch->blended;
    for (i = 0; i < b.count; i++) {
        unsigned n = b.vertices[i].terms;
        if (n >= 2) stats.terms[n >= 5 ? 3 : n - 2]++;
    }
    stats.bone_sizes[b.bone_count <= 1 ? 0 : b.bone_count <= 7 ? 1 : 2]++;
    if (b.bone_count > stats.max_bones) stats.max_bones = b.bone_count;
    free(b.vertices), free(b.keys), free(b.slots), free(b.hash), free(b.terms), free(local), free(indices),
        free(negative), free(b.colours);
    return 1;
}

/* -- models ---------------------------------------------------------------------------------------------- */

/* The slots a list reads that its own chunks do not store, kept to make them before a faithful draw: from
 * the bitmap `read`. */
static void ranges_of(NmEntry *e, const uint8_t *read, unsigned lowest, unsigned highest)
{
    unsigned s, count = 0, first = 0, open = 0;
    for (s = lowest; s <= highest; s++) {
        int bit = s < SLOTS && (read[s >> 3] >> (s & 7) & 1);
        if (bit && !open) open = 1, count++;
        if (!bit) open = 0;
    }
    if (!count) return;
    e->external = nm_alloc(count * sizeof *e->external);
    e->bytes += count * sizeof *e->external;
    open = 0;
    for (s = lowest; s <= highest + 1; s++) {
        int bit = s < SLOTS && s <= highest && (read[s >> 3] >> (s & 7) & 1);
        if (bit && !open) open = 1, first = s;
        if (!bit && open) {
            e->external[e->external_count].first = (uint16_t)first;
            e->external[e->external_count].count = (uint16_t)(s - first);
            e->external_count++;
            open = 0;
        }
    }
}

static void note(NmEntry *e, int why)
{
    if (e->why == WHY_NATIVE) e->why = why;
}

/* A model's chunk 5 draws a list another model kept (chunk 4): with the walk (nm_state.c), the kept list has an
 * entry of its own (port_nm_kept_begin) and the model can be native (SOAL_NM_KEPT, default 1); without it, the
 * model goes the faithful way. */
int port_nm_walking(void);
static int kept_native = -1;

static int kept_lists_native(void)
{
    if (kept_native < 0) kept_native = port_setting_number("SOAL_NM_KEPT", 1) != 0;
    return kept_native && port_nm_walking();
}

/* Converts a model: its chunks, and whether it can be drawn natively. The strip chunks' meshes are made
 * when they are first drawn, from the slots' chains then. */
static void convert(NmEntry *e, const uint8_t *vlist, const uint8_t *plist, int tree)
{
    static uint8_t stored[SLOTS / 8], read[SLOTS / 8];
    const uint8_t *v = vlist, *p = plist;
    unsigned low = SLOTS, high = 0, type = 0, chunks = 0, strips = 0;
    uint32_t stride = SLOT_BYTES;

    memset(stored, 0, sizeof stored);
    memset(read, 0, sizeof read);
    e->why = WHY_NATIVE;
    e->serial = ++serial;
    e->skinned = !vlist;
    e->tree = tree;
    if (tree && !vlist) note(e, WHY_TYPE); /* fn_80287C14's strips read their own model's records */
#define READ_SLOTS(byte, bytes)                                                                     \
    do {                                                                                            \
        unsigned s_ = (byte) / SLOT_BYTES, last_ = ((byte) + (bytes) - 1) / SLOT_BYTES;             \
        for (; s_ <= last_ && s_ < SLOTS; s_++) {                                                   \
            if (!(stored[s_ >> 3] >> (s_ & 7) & 1)) {                                               \
                read[s_ >> 3] |= (uint8_t)(1u << (s_ & 7));                                         \
                if (s_ < low) low = s_;                                                             \
                if (s_ > high) high = s_;                                                           \
            }                                                                                       \
        }                                                                                           \
    } while (0)

    /* The vertex chunks (VtxChunksR1a): first counted, then kept. */
    if (v) {
        for (;;) {
            uint32_t w = be32(v), h, idx, cnt, t = w & 0xFF, i;
            if (t == 0xFF) {
                v += 4;
                break;
            }
            h = be32(v + 4), idx = h & 0xFFFF, cnt = h >> 16;
            if (tree && t != 0x2A) note(e, WHY_TYPE);
            switch (t) {
            case 0x29:
                if (idx + cnt > SLOTS || !cnt) {
                    note(e, WHY_LIMITS);
                    break;
                }
                for (i = idx; i < idx + cnt; i++) stored[i >> 3] |= (uint8_t)(1u << (i & 7));
                chunks++;
                break;
            case 0x2A:
                if (!tree) note(e, WHY_COLOURS);
                else if (idx + cnt > RECORDS || !cnt || cnt >= IMPLICIT_RECORDS) note(e, WHY_LIMITS);
                else chunks++;
                for (i = idx * 28 / SLOT_BYTES; i < SLOTS && (i + 1) * SLOT_BYTES <= (idx + cnt) * 28; i++) {
                    if (i * SLOT_BYTES >= idx * 28) stored[i >> 3] |= (uint8_t)(1u << (i & 7));
                }
                break;
            case 0x2C: {
                const uint8_t *r = v + 8;
                e->skinned = 1;
                if (!cnt) note(e, WHY_LIMITS);
                for (i = 0; i < cnt; i++, r += 28) {
                    unsigned slot = idx + (be32(r + 24) & 0xFFFF);
                    if (slot >= SLOTS) {
                        note(e, WHY_LIMITS);
                        continue;
                    }
                    if (((w >> 8) & 0xFF) == 0) stored[slot >> 3] |= (uint8_t)(1u << (slot & 7));
                    else READ_SLOTS(slot * SLOT_BYTES, SLOT_BYTES);
                }
                chunks++;
                break;
            }
            default:
                break;
            }
            type = t == 0x2C ? 0x29 : t;
            v += 4 * (1 + (w >> 16));
            if ((uint32_t)(v - vlist) > (1u << 22)) {
                note(e, WHY_LIMITS);
                break;
            }
        }
        if (type != (tree ? 0x2Au : 0x29u)) note(e, WHY_TYPE);
        stride = type == 0x2A ? 28 : SLOT_BYTES;
        e->vbytes = (uint32_t)(v - vlist);
    }

    /* The poly chunks (fn_80287610); none for a model of vertices only (a later model's chunk 5 draws a list kept
     * before them). */
    while (p) {
        int c = (int16_t)be16(p), kind = c & 0xFF;
        p += 2;
        if (c == 0xFF) break;
        if (kind < 8) {
            if (tree && (kind == 4 || kind == 5)) note(e, WHY_KEPT); /* the tree walk does not take them */
            if (kind == 4) break; /* the rest is kept, for another model's chunk 5 */
            if (kind == 5 && !kept_lists_native()) note(e, WHY_KEPT);
        } else if (kind < 0x10) {
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            p += 2 + 2 * (int16_t)be16(p);
        } else {
            unsigned size = be16(p), count = be16(p + 2), nstrips = count & 0x3FFF, skip = count >> 14, rec, k;
            const uint8_t *q = p + 4;
            if (tree && kind == 0x40) note(e, WHY_UNTEXTURED);
            if (tree && kind > 0x42) note(e, WHY_TYPE);
            if (kind <= 0x42) {
                rec = 2 * ((kind == 0x40 ? 1 : 3) + skip);
                for (k = 0; k < nstrips; k++) {
                    int length = (int16_t)be16(q), i;
                    if (length < 0) length = -length;
                    e->strip_vertices += (uint32_t)length;
                    for (i = 0; i < length; i++) {
                        unsigned slot = (int16_t)be16(q + 2 + (unsigned)i * rec) & 0xFFFFu;
                        READ_SLOTS(slot * stride, stride);
                        if (!vlist) READ_SLOTS(slot * 28, 28); /* the type is the model before's */
                    }
                    q += 2 + (unsigned)length * rec;
                }
                strips++;
            }
            p += 2 + 2 * size; /* the size short, then size - 1 more after the count */
        }
        if ((uint32_t)(p - plist) > (1u << 22)) {
            note(e, WHY_LIMITS);
            break;
        }
    }
#undef READ_SLOTS
    e->pbytes = plist ? (uint32_t)(p - plist) : 0;

    e->copy = nm_alloc(e->vbytes + e->pbytes);
    e->bytes += e->vbytes + e->pbytes;
    if (vlist) memcpy(e->copy, vlist, e->vbytes);
    if (plist) memcpy(e->copy + e->vbytes, plist, e->pbytes);
    if (high >= low) ranges_of(e, read, low, high);
    if (e->why != WHY_NATIVE) return;

    /* Native: the chunks, then the strip chunks. */
    e->chunks = nm_alloc(chunks * sizeof *e->chunks);
    e->bytes += chunks * sizeof *e->chunks;
    for (v = vlist; v;) {
        uint32_t w = be32(v), h, t = w & 0xFF, i;
        NmChunk *c;
        if (t == 0xFF) break;
        h = be32(v + 4);
        if (t == 0x29 || t == 0x2C || (tree && t == 0x2A)) {
            c = &e->chunks[e->chunk_count];
            c->kind = (uint8_t)t;
            c->first = (uint16_t)(h & 0xFFFF), c->count = (uint16_t)(h >> 16);
            c->flags = (uint16_t)(w & 0x7FFF);
            c->source = v + 8;
            c->hash = mix(e->serial * 0x9E3779B1u, e->chunk_count + 1);
            if (t == 0x2C) {
                c->slots = nm_alloc(c->count * sizeof *c->slots);
                e->bytes += c->count * sizeof *c->slots;
                for (i = 0; i < c->count; i++) c->slots[i] = (uint16_t)(c->first + (be32(v + 8 + 28 * i + 24) & 0xFFFF));
            }
            e->chunk_count++;
        }
        v += 4 * (1 + (w >> 16));
    }
    e->strips = nm_alloc(strips * sizeof *e->strips);
    e->bytes += strips * sizeof *e->strips;
    for (p = plist; p;) {
        int c = (int16_t)be16(p), kind = c & 0xFF;
        p += 2;
        if (c == 0xFF) break;
        if (kind < 8) {
            if (kind == 4) break;
        } else if (kind < 0x10) {
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            p += 2 + 2 * (int16_t)be16(p);
        } else {
            unsigned size = be16(p), count = be16(p + 2);
            if (kind == 0x40 || kind == 0x41 || kind == 0x42) {
                NmStrips *s = &e->strips[e->strip_count++];
                const uint8_t *q = p + 4;
                unsigned step = 2 * ((kind == 0x40 ? 1 : 3) + (count >> 14)), k;
                s->at = q;
                s->strips = (uint16_t)(count & 0x3FFF), s->skip = (uint16_t)(count >> 14);
                s->kind = (uint8_t)kind;
                s->records = (uint8_t)(tree != 0);
                for (k = 0; k < s->strips; k++) { /* as port_nm_strips' callers step over them */
                    int length = (int16_t)be16(q);
                    if (length < 0) length = -length;
                    q += 2 + (unsigned)length * step;
                }
                s->end = q;
            }
            p += 2 + 2 * size;
        }
    }
}

static void free_entry(NmEntry *e)
{
    unsigned i;
    for (i = 0; i < e->strip_count; i++) retire_batch(e->strips[i].batch, e->strips[i].bytes);
    for (i = 0; i < e->chunk_count; i++) free(e->chunks[i].slots);
    memory_used -= e->bytes + sizeof *e;
    free(e->copy), free(e->chunks), free(e->strips), free(e->external);
    free(e);
}

/* Models not drawn for `age` retraces, given up: when the meshes take more than SOAL_NM_MEMORY, and now
 * and then (some models are drawn from buffers made each frame, a new model each time). */
static void evict(uint32_t limit, uint32_t age)
{
    unsigned i;
    for (i = 0; i < BUCKETS && memory_used > limit; i++) {
        NmEntry **at = &buckets[i];
        while (*at) {
            NmEntry *e = *at;
            if (port_frame - e->used > age) {
                *at = e->next;
                stats.evicted++;
                free_entry(e);
            } else {
                at = &e->next;
            }
        }
    }
}

/* The guest's bytes at `b` the same as the copy at `a`: a word at a time when both are aligned (as the lists
 * are), whose loads the compiler then makes whole (through memcpy it read them a byte at a time). */
typedef uint32_t __attribute__((may_alias)) NmWord;
static int same_bytes(const uint8_t *a, const uint8_t *b, uint32_t n)
{
    if (!(((uintptr_t)a | (uintptr_t)b) & 3)) {
        const NmWord *x = (const NmWord *)(const void *)a, *y = (const NmWord *)(const void *)b;
        uint32_t words = n / 4, i = 0;
        for (; i + 4 <= words; i += 4) {
            if ((x[i] ^ y[i]) | (x[i + 1] ^ y[i + 1]) | (x[i + 2] ^ y[i + 2]) | (x[i + 3] ^ y[i + 3])) return 0;
        }
        for (; i < words; i++) {
            if (x[i] != y[i]) return 0;
        }
        a += 4 * words, b += 4 * words, n -= 4 * words;
        while (n) {
            n--;
            if (a[n] != b[n]) return 0;
        }
        return 1;
    }
    return !n || !memcmp(a, b, n);
}

/* A list's first and last bytes the same: enough for a model drawn the faithful way, whose meshes are not
 * kept (only the slots its strips read, made before it is drawn). The last part starts on a word when both
 * lists do (a poly list's size is often 2 more than a multiple of 4, and memcmp took the misaligned rest). */
static inline int same_32(const uint8_t *a, const uint8_t *b)
{
    const NmWord *x = (const NmWord *)(const void *)a, *y = (const NmWord *)(const void *)b;
    return !((x[0] ^ y[0]) | (x[1] ^ y[1]) | (x[2] ^ y[2]) | (x[3] ^ y[3]) | (x[4] ^ y[4]) | (x[5] ^ y[5]) |
             (x[6] ^ y[6]) | (x[7] ^ y[7]));
}

static int same_ends(const uint8_t *a, const uint8_t *b, uint32_t n)
{
    uint32_t k = n < 32 ? n : 32, start = n - k;
    if (n >= 32 && !(((uintptr_t)a | (uintptr_t)b) & 3)) {
        start &= ~3u;
        if (!same_32(a, b) || !same_32(a + start, b + start)) return 0;
        for (start += 32; start < n; start++) {
            if (a[start] != b[start]) return 0;
        }
        return 1;
    }
    return same_bytes(a, b, k) && same_bytes(a + start, b + start, n - start);
}

/* Ranges the game stored for the GPU (DCFlushRange and the others, port/host/os.c): a model it rewrites in
 * place stores what it rewrote (texture coordinates, morphs). Each 1 KB page of the console's memory keeps the
 * number of the last store that touched it (dirty_count counts the stores): a model asks the pages of its
 * lists. (Comparing every model with every store since its last draw cost about 1.3 M instructions a game
 * frame in the heavy window, some 60 stores a draw.) */
#define DIRTY_PAGE 10
#define DIRTY_PAGES (GUEST_RAM_SIZE >> DIRTY_PAGE)
static uint32_t *dirty_pages;
static uint32_t dirty_count;

void port_nm_dirty(const void *address, uint32_t size)
{
    uintptr_t low = (uintptr_t)address - (uintptr_t)GUEST_RAM_BASE, high, page;
    if (enabled <= 0 || !size || !dirty_pages || low >= GUEST_RAM_SIZE) return;
    high = GUEST_RAM_SIZE - low < size ? GUEST_RAM_SIZE : low + size;
    dirty_count++;
    for (page = low >> DIRTY_PAGE; page <= (high - 1) >> DIRTY_PAGE; page++) dirty_pages[page] = dirty_count;
}

/* A store since the store numbered `since` touched the list. */
static int touched_since(const uint8_t *list, uint32_t bytes, uint32_t since)
{
    uintptr_t low = (uintptr_t)list - (uintptr_t)GUEST_RAM_BASE, page, last;
    if (!list || !bytes) return 0;
    if (low >= GUEST_RAM_SIZE) return 1;
    last = (low + bytes - 1) >> DIRTY_PAGE;
    if (last >= DIRTY_PAGES) last = DIRTY_PAGES - 1;
    for (page = low >> DIRTY_PAGE; page <= last; page++) {
        if ((int32_t)(dirty_pages[page] - since) > 0) return 1;
    }
    return 0;
}

/* The model's lists as converted. Comparing them whole at every draw costs more than drawing natively saves
 * (each byte is read again from memory, with the copy's: some 3 ms a retrace in the heavy window), so: the
 * lists' ends; the whole when a range stored for the GPU since the last draw touches them; and otherwise
 * SOAL_NM_CHECK bytes a draw, in turn (a writer that stores nothing for the GPU is seen late: deform.c). */
static uint32_t check_bytes;

static int unchanged(NmEntry *e, const uint8_t *vlist, const uint8_t *plist)
{
    uint32_t total = e->vbytes + e->pbytes, n, at;
    /* drawn again in the retrace it was compared in (another instance of the model): the ends and a part in turn
     * were compared then; what was stored for the GPU since is still looked at */
    int again = e->checked_at == port_frame + 1;
    if (again) {
        stats.again++;
    } else if ((vlist && !same_ends(e->copy, vlist, e->vbytes)) || !same_ends(e->copy + e->vbytes, plist, e->pbytes)) {
        return 0;
    }
    e->checked_at = port_frame + 1;
    if (e->why != WHY_NATIVE) return 1;
    if (e->dirty_seen != dirty_count) {
        int touched = touched_since(vlist, e->vbytes, e->dirty_seen) || touched_since(plist, e->pbytes, e->dirty_seen);
        e->dirty_seen = dirty_count;
        if (touched) {
            stats.dirty++;
            return (!vlist || same_bytes(e->copy, vlist, e->vbytes)) &&
                   same_bytes(e->copy + e->vbytes, plist, e->pbytes);
        }
    }
    if (again || !check_bytes || !total) return 1;
    at = e->check_at < total ? e->check_at : 0;
    n = total - at < check_bytes ? total - at : check_bytes;
    e->check_at = at + n;
    if (at < e->vbytes) {
        uint32_t k = e->vbytes - at < n ? e->vbytes - at : n;
        if (!same_bytes(e->copy + at, vlist + at, k)) return 0;
        at += k, n -= k;
    }
    return !n || same_bytes(e->copy + at, plist + (at - e->vbytes), n);
}

static NmEntry *entry_for(const uint8_t *vlist, const uint8_t *plist, int tree)
{
    unsigned bucket = bucket_of(vlist, plist);
    NmEntry **at = &buckets[bucket], *e;
    uint32_t walk = 0;

    for (e = *at; e; at = &e->next, e = e->next) {
        if (++walk > stats.walk) stats.walk = walk;
        if (e->plist != plist || e->vlist != vlist || e->tree != tree) continue;
        if (e->why == WHY_CHANGING) return e; /* one that kept changing stays so */
        if (unchanged(e, vlist, plist)) return e;
        /* changed since it was converted: again, a few times */
        {
            uint32_t changes = e->changes + 1;
            *at = e->next;
            free_entry(e);
            stats.changed++;
            e = nm_alloc(sizeof *e);
            e->vlist = vlist, e->plist = plist, e->changes = changes;
            convert(e, vlist, plist, tree);
            e->dirty_seen = dirty_count;
            if (changes > CHANGES_ALLOWED && e->why == WHY_NATIVE) e->why = WHY_CHANGING;
            e->next = buckets[bucket];
            buckets[bucket] = e;
            return e;
        }
    }
    if (memory_used > memory_limit) evict(memory_limit / 2, 120);
    e = nm_alloc(sizeof *e);
    e->vlist = vlist, e->plist = plist;
    convert(e, vlist, plist, tree);
    e->dirty_seen = dirty_count;
    stats.builds++;
    e->next = buckets[bucket];
    buckets[bucket] = e;
    return e;
}

/* -- for Ninja's code (extern/ninja) ------------------------------------------------------------------- */

static __attribute__((noinline, cold)) void log_stats(void)
{
    unsigned i;
    char line[512], fails[256];
    int at = 0, af = 0;

    for (i = 0; i < WHY_COUNT; i++) {
        if (stats.models[i]) {
            at += snprintf(line + at, sizeof line - (size_t)at, ", %s %u (%u vertices)", why_name[i], stats.models[i],
                           stats.model_vertices[i]);
        }
    }
    for (i = 0; i < FAIL_COUNT; i++) {
        if (stats.fails[i]) af += snprintf(fails + af, sizeof fails - (size_t)af, ", %s %u", fail_name[i], stats.fails[i]);
    }
    port_log("Ninja native, retraces %u-%u: models%s (skinned %u); not ready %u rigid (%u vertices), %u skinned (%u); drawn: batches %u, "
             "vertices %u (%u blended), bones %u, of them into display lists %u (%u vertices; no handle %u, given up before "
             "the list's call %u); strips the faithful way %u; slots made %u, lost %u; links %u",
             stats.since, port_frame, at ? line : " none", stats.skinned_models, stats.not_ready[0], stats.not_ready_vertices[0],
             stats.not_ready[1], stats.not_ready_vertices[1],
             stats.batches, stats.vertices, stats.blended, stats.bones, stats.list_batches, stats.list_vertices,
             stats.no_handle, stale_handles, stats.strip_fallbacks, stats.made_slots, stats.lost, stats.links);
    if (stats.tree_models[0] || stats.tree_models[1] || stats.tree_models[2])
        port_log("Ninja native, retraces %u-%u: models of fn_80287C14 %u native, %u the faithful way, %u not walkable then; "
                 "records made %u", stats.since, port_frame, stats.tree_models[0], stats.tree_models[1],
                 stats.tree_models[2], stats.made_records);
    if (stats.third_models[0] || stats.third_models[1] || stats.third_models[2])
        port_log("Ninja native, retraces %u-%u: models of fn_802890A4 %u native, %u more of type 0x2A, %u the faithful way",
                 stats.since, port_frame, stats.third_models[0], stats.third_models[2], stats.third_models[1]);
    if (stats.kept_native || stats.kept_faithful)
        port_log("Ninja native, retraces %u-%u: kept lists drawn by native models %u, of them the faithful way %u", stats.since,
                 port_frame, stats.kept_native + stats.kept_faithful, stats.kept_faithful);
    stale_handles = 0;
    if (cull > 0)
        port_log("Ninja native, retraces %u-%u: batches the screen shows nothing of, not drawn: %u into the pipe, %u into "
                 "display lists (%u lists told), %u when their list was called (%u vertices in all); not tested: %u "
                 "without a box, %u with the view not known; lists called with another view %u",
                 stats.since, port_frame, stats.hidden[0], stats.hidden[1], stats.view_marks, stats.hidden[2],
                 stats.hidden_vertices, stats.unboxed, stats.view_unknown, view_differed);
    if (model_cull > 0) port_log("Ninja native, retraces %u-%u: whole models not walked %u", stats.since, port_frame,
                                 stats.models_hidden);
    port_log("Ninja native: meshes made %u own, %u shared (vertices %u, %u blended: 2 terms %u, 3 %u, 4 %u, more %u; "
             "bones 1: %u, 2-7: %u, 8+: %u, most %u); not made%s; slots made another way %u, given up %u; models "
             "converted %u, changed %u, evicted %u (longest lookup %u, compared whole after a store %u of %u stores, drawn again in "
             "a retrace %u); %u KB",
             stats.built[0], stats.built[1], stats.built_vertices, stats.built_blended, stats.terms[0], stats.terms[1],
             stats.terms[2], stats.terms[3], stats.bone_sizes[0], stats.bone_sizes[1], stats.bone_sizes[2],
             stats.max_bones, af ? fails : " none", stats.mismatches, stats.given_up, stats.builds, stats.changed,
             stats.evicted, stats.walk, stats.dirty, dirty_count - stats.dirty_since, stats.again, memory_used >> 10);
    memset(&stats, 0, sizeof stats);
    stats.dirty_since = dirty_count;
    stats.since = port_frame;
}

/* fn_802873BC, before the vertex chunks: 1 when this model is drawn natively (its vertex chunks are then
 * not transformed), 0 for the faithful way, after the slots it reads that other models skipped are made.
 * `type` is the vertex type the model before left (aramSize), which a model without vertex chunks draws
 * with. */
static int model_begin(const uint8_t *vlist, const uint8_t *plist, const uint8_t *matrix, const uint8_t *base,
                       const uint8_t *scale, uint32_t type, int tree, int allowed);

int port_nm_model(const uint8_t *vlist, const uint8_t *plist, const uint8_t *matrix, const uint8_t *base,
                  const uint8_t *scale, uint32_t type)
{
    port_sound_poll(); /* the sound's interrupts that are due (port_host.h): a model is a place the game passes often */
    return model_begin(vlist, plist, matrix, base, scale, type, 0, 1);
}

/* fn_80287C14, before its vertex chunks (SOAL_NM_TREE, on on the 3DS; it needs SOAL_NM_WALK and SOAL_NINJA_NATIVE): 1 when
 * the model is drawn natively, its chunks of type 0x2A then met and not transformed (meet_records) and its poly list
 * walked in host code (nm_state.c port_nm_walk_tree), which draws its strips from meshes whose vertices carry the
 * records' colours. Only a model whose list that walk takes now (port_nm_tree_walkable); `type` is the vertex type the
 * model before left (lbl_80347E18). */
int port_nm_tree_walkable(const uint8_t *plist); /* nm_state.c */

int port_nm_tree_model(const uint8_t *vlist, const uint8_t *plist, const uint8_t *matrix, const uint8_t *base,
                       uint32_t type)
{
    int native;
    if (trees < 0) {
        trees = port_setting_number("SOAL_NM_TREE", NATIVE_DEFAULT) != 0;
        if (trees) port_log("Ninja's other drawer's models (fn_80287C14) drawn from meshes (SOAL_NM_TREE)");
    }
    current = NULL;
    externals_made = 0;
    port_sound_poll();
    if (!trees) return 0;
    if (plist && !port_nm_tree_walkable(plist)) {
        stats.tree_models[2]++;
        return model_begin(vlist, plist, matrix, base, NULL, type, 1, 0);
    }
    native = model_begin(vlist, plist, matrix, base, NULL, type, 1, 1);
    stats.tree_models[native ? 0 : 1]++;
    return native;
}

/* fn_802890A4, Ninja's third drawer (fn_80288FC8's object trees and single models), before its vertex chunks
 * (SOAL_NM_THIRD, on on the 3DS; it needs SOAL_NINJA_NATIVE): 1 when the model is drawn natively, its vertex chunks then
 * met and not transformed (fn_80289228's effects on Ninja's globals kept by the caller) and its strips drawn from
 * meshes. A model whose chunks are of type 0x2A (position, normal and colour) is met and drawn as fn_80287C14's are, by
 * its records (SOAL_NM_THIRD_RECORDS, default 1; nm_state.c port_nm_third_records). fn_80289228 transforms more vertex
 * types: a model with any of those goes the faithful way (its strips' slots made by port_nm_make). `type` is the vertex
 * type the model before left (lbl_80347E24). */
int port_nm_third_records(void); /* nm_state.c */
static int third_records = -1;
int port_nm_third_model(const uint8_t *vlist, const uint8_t *plist, const uint8_t *matrix, const uint8_t *base,
                        const uint8_t *scale, uint32_t type)
{
    const uint8_t *v;

    current = NULL;
    externals_made = 0;
    if (third < 0) {
        third = port_setting_number("SOAL_NM_THIRD", NATIVE_DEFAULT) != 0;
        if (third) port_log("Ninja's third drawer's models (fn_802890A4) drawn from meshes (SOAL_NM_THIRD)");
    }
    if (!third) return 0;
    port_sound_poll();
    for (v = vlist; v;) {
        uint32_t w = be32(v), t = w & 0xFF;
        if (t == 0xFF) break;
        if (t == 0x2A && v == vlist) { /* (chunks of another type after it: convert leaves the model to Ninja) */
            int native;
            if (third_records < 0) third_records = port_setting_number("SOAL_NM_THIRD_RECORDS", 1) != 0;
            if (!third_records) {
                stats.third_models[1]++;
                return 0;
            }
            native = model_begin(vlist, plist, matrix, base, NULL, type, 1, port_nm_third_records());
            stats.third_models[native ? 2 : 1]++;
            return native;
        }
        if (t != 0x29 && t != 0x2C) {
            stats.third_models[1]++;
            return 0;
        }
        v += 4 * (1 + (w >> 16));
    }
    if (model_begin(vlist, plist, matrix, base, scale, type, 0, 1)) {
        stats.third_models[0]++;
        return 1;
    }
    stats.third_models[1]++;
    return 0;
}

static int model_begin(const uint8_t *vlist, const uint8_t *plist, const uint8_t *matrix, const uint8_t *base,
                       const uint8_t *scale, uint32_t type, int tree, int allowed)
{
    NmEntry *e;
    unsigned i, s;
    float weight_scale = 0.0f;
    int way;

    current = NULL;
    externals_made = 0;
    if (enabled < 0) {
        enabled = port_setting_number("SOAL_NINJA_NATIVE", NATIVE_DEFAULT) != 0 && port_ninja_fast();
        memory_limit = (uint32_t)port_setting_number("SOAL_NM_MEMORY", 8 << 20);
        check_bytes = (uint32_t)port_setting_number("SOAL_NM_CHECK", 128);
        in_lists = port_setting_number("SOAL_NM_LISTS", 1) != 0;
        cull = port_setting_number("SOAL_NM_CULL", 1) != 0;
        vertex_models = port_setting_number("SOAL_NM_VERTEX_MODELS", 1) != 0;
        if (enabled) dirty_pages = calloc(DIRTY_PAGES, sizeof *dirty_pages);
        if (!dirty_pages) enabled = 0;
        stats.since = port_frame;
        if (enabled) port_log("Ninja's models drawn from meshes kept by the port (SOAL_NINJA_NATIVE)");
    }
    if (!enabled || (!plist && (!vlist || !vertex_models))) return 0;
    if (port_frame - stats.since >= LOG_RETRACES) {
        log_stats();
        evict(0, LOG_RETRACES);
        free_retired();
    }
    slot_base = base;
    e = entry_for(vlist, plist, tree);
    e->used = port_frame;
    if (e->why == WHY_NATIVE && !vlist && (type & 0xFF) != 0x29) {
        stats.models[WHY_TYPE]++;
        stats.model_vertices[WHY_TYPE] += e->strip_vertices;
    } else if (e->why == WHY_NATIVE &&
               (!allowed || (way = port_gx_native_way_now()) == 0 || (way == 2 && !in_lists))) {
        stats.not_ready[e->skinned]++;
        stats.not_ready_vertices[e->skinned] += e->strip_vertices;
    } else {
        stats.models[e->why]++;
        stats.model_vertices[e->why] += e->strip_vertices;
        if (e->why == WHY_NATIVE) {
            stats.skinned_models += (uint32_t)e->skinned;
            current = e;
            e->cursor = 0;
            current_events = event_head + 1;
            if (scale) memcpy(&weight_scale, &(uint32_t){be32(scale)}, 4);
            for (i = 0; i < e->chunk_count; i++) {
                if (e->chunks[i].kind == 0x2A) meet_records(&e->chunks[i], matrix);
                else meet(&e->chunks[i], matrix, weight_scale);
            }
            return 1;
        }
    }
    /* the faithful way: what its strips read that it does not store */
    if (port_nm_marks) {
        for (i = 0; i < e->external_count; i++) {
            for (s = e->external[i].first; s < (unsigned)e->external[i].first + e->external[i].count; s++) {
                if (pending(s)) make_slot(s);
            }
        }
    }
    /* then its own chunks store the rest its strips read: port_nm_make has nothing to do for them, unless they
     * may read what the conversion did not see (another model's kept strips, lists changed or not read whole) */
    externals_made = e->why != WHY_KEPT && e->why != WHY_CHANGING && e->why != WHY_LIMITS;
    return 0;
}

void port_nm_model_end(void)
{
    current = NULL;
    externals_made = 0;
}

/* The walk's chunk 5 (nm_state.c): the list kept at `kept` drawn now, for the current model. A native model's kept
 * list is drawn as a model without vertex chunks of the model's type: an entry of its own, whose strips' meshes are
 * made from the chains of the slots they read (the nodes' chunks met before, each a bone). Otherwise its strips go
 * the faithful way, after the slots they read are made. port_nm_kept_end puts back the model's state. */
void port_nm_kept_begin(NmKeptSave *save, const uint8_t *kept, uint32_t type)
{
    NmEntry *e;
    unsigned i, s;

    save->current = current;
    save->externals_made = externals_made;
    if (!current) { /* a faithful model: its strips' slots are made by port_nm_make */
        externals_made = 0;
        return;
    }
    e = entry_for(NULL, kept, 0);
    e->used = port_frame;
    if (e->why == WHY_NATIVE && (type & 0xFF) == 0x29) {
        current = e;
        e->cursor = 0;
        stats.kept_native++;
        return;
    }
    stats.kept_faithful++;
    current = NULL;
    externals_made = 0;
    if (port_nm_marks) {
        for (i = 0; i < e->external_count; i++) {
            for (s = e->external[i].first; s < (unsigned)e->external[i].first + e->external[i].count; s++) {
                if (pending(s)) make_slot(s);
            }
        }
    }
}

void port_nm_kept_end(const NmKeptSave *save)
{
    current = (NmEntry *)save->current;
    externals_made = save->externals_made;
}

int port_nm_active(void)
{
    return current != NULL;
}

/* A word nm_state.c keeps about list `list` while the current model's (or kept list's) entry holds it: the lists are
 * those the entry was converted from (entry_for), so what follows from their bytes alone stays true. NULL when no
 * entry holds the list. One word for each walk (0 port_nm_walk's, 1 port_nm_walk_third's): a model that both drawers
 * draw (Fina in her Lunar Light: herself and her shadow) keeps lists the one walks and the other leaves to Ninja. */
uint32_t *port_nm_walk_note(const uint8_t *list, int third_drawer)
{
    return current && current->plist == list ? &current->walk_notes[third_drawer] : NULL;
}

/* The slots strip chunk `p` reads (`strips` strips, `skip` more shorts a vertex) made, before it is drawn
 * the faithful way. */
void port_nm_make_records(const uint8_t *p, uint32_t strips, uint32_t shorts);

void port_nm_make(const uint8_t *p, uint32_t strips, uint32_t skip)
{
    port_nm_make_records(p, strips, 3 + skip);
}

/* The same for strips whose records are `shorts` shorts (the slot first): fn_802A2F84's are 1 + skip. */
void port_nm_make_records(const uint8_t *p, uint32_t strips, uint32_t shorts)
{
    unsigned step = 2 * shorts, k;
    if (!port_nm_marks || !slot_base || (externals_made && !current)) return;
    for (k = 0; k < strips; k++) {
        int length = (int16_t)be16(p), i;
        if (length < 0) length = -length;
        p += 2;
        for (i = 0; i < length; i++, p += step) {
            unsigned s = be16(p);
            if (s < SLOTS && pending(s)) make_slot(s);
        }
    }
}

uint32_t port_nm_strip_result(void)
{
    return nm_result;
}

/* The same for fn_802A52C4's strips (fn_80287C14's models: records of 28 bytes; `shorts` shorts a vertex, the record
 * first): the slots under each record made, which makes the records met there and not made yet. */
void port_nm_make_tree(const uint8_t *p, uint32_t strips, uint32_t shorts)
{
    unsigned step = 2 * shorts, k;
    if (!port_nm_marks || !slot_base) return;
    for (k = 0; k < strips; k++) {
        int length = (int16_t)be16(p), i;
        if (length < 0) length = -length;
        p += 2;
        for (i = 0; i < length; i++, p += step) {
            int r = (int16_t)be16(p);
            unsigned s, last;
            if (r < 0) continue;
            last = ((unsigned)r * RECORD_BYTES + RECORD_BYTES - 1) / SLOT_BYTES;
            for (s = (unsigned)r * RECORD_BYTES / SLOT_BYTES; s <= last && s < SLOTS; s++) {
                if (pending(s)) make_slot(s);
            }
        }
    }
}

/* The event of a bone now: the link `depth` before the newest of its slot's chain; for records (fn_80287C14's), the
 * record's chunk met, which must be the current model's. */
static const NmEvent *bone_event(const NmBone *b, int records)
{
    uint32_t l = slot_last[b->slot];
    unsigned d;
    if (records) {
        NmLink k;
        if (b->slot >= RECORDS || !link_get(record_last[b->slot], &k) || (int32_t)(k.event - current_events) < 0) {
            return NULL;
        }
        return &events[k.event & (EVENTS - 1)];
    }
    for (d = 0;; d++) {
        NmLink k;
        if (!link_get(l, &k)) return NULL;
        if (d == b->depth) return &events[k.event & (EVENTS - 1)];
        l = k.prev;
    }
}

void port_gx_vertex_kept(void);
extern unsigned int port_nm_draw_flags; /* nm_state.c: NM_NATIVE_STATE for a draw with the walk's state */
void port_nm_state_send(void);          /* ... which the stream gets when the draw is made */

/* fn_802A49F4's strip chunk at `p` of the current model (or fn_802A2F84's, format 0: chunk 0x40, records of a slot
 * and `skip` shorts), as one NM_DRAW; the stream after it, or NULL when it
 * cannot be (the faithful way then, after port_nm_make). The triangles of negative strips are always turned round, also
 * when nothing is culled: a floor drawn so and the layer of light over it, drawn with one side culled, then give each
 * triangle's corners in one order, and its depth is rounded alike in both (the layer had holes where it is clipped). */
const uint8_t *port_nm_strips(uint32_t format, uint32_t strips, const uint8_t *p, uint32_t skip)
{
    NmEntry *e = current;
    NmStrips *s = NULL;
    unsigned i, k;
    uint8_t *to, command[NM_DRAW_BYTES(NM_BONES)];
    uint32_t bytes;
    int listed, way;

    if (!e) return NULL;
    for (i = 0; i < e->strip_count; i++) {
        unsigned n = e->cursor + i; /* the cursor is at most strip_count: no division (a call on the ARM11) */
        if (n >= e->strip_count) n -= e->strip_count;
        if (e->strips[n].at == p) {
            s = &e->strips[n];
            e->cursor = n + 1;
            break;
        }
    }
    if (!s || s->faithful) {
        stats.strip_fallbacks++;
        return NULL;
    }
    if (s->batch && s->dependent) {
        uint32_t sum = 0;
        for (i = 0; i < s->slot_count; i++) sum += slot_hash[s->slots[i]];
        if (sum != s->expected) {
            retire_batch(s->batch, s->bytes);
            s->batch = NULL;
            stats.mismatches++;
        }
    }
    if (!s->batch) {
        if (s->builds >= BUILDS_ALLOWED || !build(s)) {
            if (++s->builds >= BUILDS_ALLOWED && !s->faithful) s->faithful = 1, stats.given_up++;
            stats.strip_fallbacks++;
            return NULL;
        }
        s->builds++;
    }
    nm_result = s->drawn | (s->last_negative ? 1u << 31 : 0);
    if (s->batch->index_count) {
        float m[12 * NM_BONES];
        for (i = 0; i < s->bone_count; i++) {
            const NmEvent *ev = bone_event(&s->bones[i], s->records);
            if (!ev) {
                stats.strip_fallbacks++;
                    stats.lost++;
                return NULL;
            }
            for (k = 0; k < 12; k++) m[12 * i + k] = be_float(ev->matrix + 4 * k);
        }
        bytes = NM_DRAW_BYTES(s->bone_count);
        way = port_gx_native_way_now();
        listed = way != 1;
        if (listed && (!in_lists || way != 2 || s->batch->handle == NM_NO_HANDLE)) {
            stats.strip_fallbacks++;
            return NULL;
        }
        if (cull > 0) { /* nothing of it on the screen: not drawn (above) */
            int hidden = 0;
            if (!s->batch->boxes) {
                stats.unboxed++;
            } else if (!port_gx_view_identity()) {
                stats.view_unknown++;
            } else if (!listed || !cull_at_call) {
                const NmView *v = view_now(listed);
                if (!v) stats.view_unknown++;
                else hidden = v->usable && view_hides(v, s->batch, m, s->bone_count);
                if (hidden && listed) view_mark(v);
            }
            if (hidden) {
                stats.hidden[listed]++;
                stats.hidden_vertices += s->batch->vertex_count;
                port_gx_vertex_kept(); /* as after a draw: the next GX draw's descriptor counts as written */
                goto after;
            }
        }
        if (port_nm_draw_flags & NM_NATIVE_STATE) port_nm_state_send(); /* nm_state.c: the walk's state, before its draw */
        /* GXBegin's state, without the flush primitive a draw after raster writes gets (GXSetMisc's
         * GX_MT_XF_FLUSH): NM_DRAW does not use the GX vertex state; the next draw sends none either, as after
         * the faithful strips with the vertex format memo. While a list is recorded, into the list. */
        port_gx_vertex_kept();
        __GXBeginState();
        to = listed ? command : port_gx_native_open(bytes);
        if (!to) {
            stats.strip_fallbacks++;
            return NULL;
        }
        memcpy(to + 8, m, 48 * s->bone_count);
        to[0] = listed ? NM_LIST_DRAW : NM_DRAW;
        to[1] = (uint8_t)(NM_FLIP | (format == 3 ? NM_FORMAT3 : 0) | (format == 0 ? NM_UNTEXTURED : 0) |
                          port_nm_draw_flags);
        to[2] = (uint8_t)s->bone_count;
        to[3] = 0;
        {
            uint32_t pointer = listed ? s->batch->handle : (uint32_t)(uintptr_t)s->batch;
            memcpy(to + 4, &pointer, 4);
        }
        if (listed) {
            port_gx_list_write(command, bytes);
            stats.list_batches++;
            stats.list_vertices += s->batch->vertex_count;
        } else {
            port_gx_native_close(bytes);
        }
        stats.batches++;
        stats.vertices += s->batch->vertex_count;
        stats.blended += s->batch->blended;
        stats.bones += s->bone_count;
    }
after:
    /* the stream after the chunk's strips: found when the model was converted, for the format its kind draws with */
    if ((format == 0) == (s->kind == 0x40) && strips == s->strips && skip == s->skip) return s->end;
    {
        const uint8_t *q = p;
        unsigned step = 2 * ((format == 0 ? 1 : 3) + skip);
        for (k = 0; k < strips; k++) {
            int length = (int16_t)be16(q);
            if (length < 0) length = -length;
            q += 2 + (unsigned)length * step;
        }
        return q;
    }
}

/* Whole models (SOAL_NM_MODEL_CULL, default 0): fn_802873BC, after fn_8029C8A0, asks whether the screen shows nothing
 * of the whole native model, every batch of its strips beyond an edge (the test of port_nm_strips). Its poly list is
 * then not walked: nm_state.c port_nm_walk_hidden leaves only what the walk would leave for what comes after (the last
 * blend, texture, strip material and culling, Ninja's pass and flags), or declines and the list is walked. Exact (x86
 * frames byte-identical), but no faster on the console: in the story scenes most models are off the screen (about 600
 * of 940 a game frame in 9782-10382), yet the test of every strip and the last texture and material cost what the walk
 * did. Leaving their state out entirely was 2.4 ms a retrace faster and changed pictures (a later model drew with the
 * state the hidden one would have left). Lists that keep their rest for a later chunk 5 are always walked. */

static int list_keeps(const uint8_t *p)
{
    for (;;) {
        int c = (int16_t)be16(p);
        unsigned kind = (unsigned)c & 0xFF;
        p += 2;
        if (c == 0xFF) return 0;
        if (kind < 8) {
            if (kind == 4 || kind == 5) return 1;
        } else if (kind < 0x10) {
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            p += 2 + 2 * (unsigned)(int16_t)be16(p);
        } else {
            p += 2 + 2 * (unsigned)be16(p);
        }
    }
}

int port_nm_model_hidden(void)
{
    NmEntry *e = current;
    const NmView *v;
    unsigned i, k;
    int listed, way;

    if (model_cull < 0) {
        model_cull = port_setting_number("SOAL_NM_MODEL_CULL", 0) != 0;
        if (model_cull) port_log("Ninja native: whole models the screen shows nothing of not walked (SOAL_NM_MODEL_CULL)");
    }
    if (!model_cull || cull <= 0 || !e || !e->strip_count || !e->plist) return 0;
    if (!e->whole_scan) e->whole_scan = list_keeps(e->plist) ? 2 : 1;
    if (e->whole_scan != 1 || !port_gx_view_identity()) return 0;
    way = port_gx_native_way_now();
    listed = way != 1;
    if (listed && (!in_lists || way != 2 || cull_at_call)) return 0;
    v = view_now(listed);
    if (!v || !v->usable) return 0;
    for (i = 0; i < e->strip_count; i++) {
        const NmStrips *s = &e->strips[i];
        float m[12 * NM_BONES];
        if (s->faithful || !s->batch || !s->batch->boxes) return 0;
        if (!s->batch->index_count) continue;
        if (s->dependent) {
            uint32_t sum = 0;
            for (k = 0; k < s->slot_count; k++) sum += slot_hash[s->slots[k]];
            if (sum != s->expected) return 0;
        }
        for (k = 0; k < s->bone_count; k++) {
            const NmEvent *ev = bone_event(&s->bones[k], s->records);
            unsigned j;
            if (!ev) return 0;
            for (j = 0; j < 12; j++) m[12 * k + j] = be_float(ev->matrix + 4 * j);
        }
        if (!view_hides(v, s->batch, m, s->bone_count)) return 0;
    }
    if (listed) view_mark(v);
    stats.models_hidden++;
    return 1;
}

/* A measuring aid (SOAL_NJ_PROBE, default 0): parts of Ninja's model drawing left out (ninja.c), to measure on
 * the console what each costs the game thread. The pictures are wrong while it is on. 1 the whole model; 2 all
 * but the vertex chunks' side effects; 3 the poly chunks; 4 the texture chunks; 5 the material state of strips;
 * 6 the strips' drawing; 7 4 and 5. Done twice: 8 the material state; 9 the texture chunks; 10 the strips.
 * In the strip drawer (ninja_802A44F0.c): 12 no strips while a display list is recorded; 13 strips drawn
 * straight: their state only, no draw. 14 (gfx_draw.c): the drawing thread draws nothing, the game thread does
 * all its work. Per strip chunk's material: 15 20 GX calls more that change nothing; 16 20 calls of a host
 * function that does nothing. Ninja's other drawer (fn_80287C14): 20 the whole model; 21 its poly list. The host walk
 * (nm_state.c): 22 its textures, materials, blends and culling not applied to the GX library; 24 its textures, colours and
 * materials not made (those of the chunk before kept). */
int port_nj_probe(void)
{
    static int probe = -1;
    if (probe < 0) probe = (int)port_setting_number("SOAL_NJ_PROBE", 0);
    return probe;
}

/* A census (SOAL_NJ_CENSUS=1, default 0): of the texture chunks (what 0) and the strip chunks' materials (what 1)
 * fn_80287610 meets, how many repeat the one met just before (the same values, and for a material the light
 * table not dirty), and how many of those with no display list called, recorded or framed in between; logged
 * every 600 retraces. */
extern uint32_t port_gx_list_epoch(void);
double port_sys_seconds(void);
void GXSetNumTexGens(uint8_t count);
void GXSetNumChans(uint8_t count);
void GXSetTevColorIn(int stage, int a, int b, int c, int d);
int port_gx_native_ready(void);
void port_nj_census(int32_t what, uint32_t a, uint32_t b, uint32_t c);

/* SOAL_NJ_PROBE=17: once, at retrace 4200, in a strip chunk's material, the time of 10000 calls each of GX
 * functions that change nothing, from host code, logged in nanoseconds a call. */
static void nj_bench(void)
{
    static int done;
    double t0, t1, t2, t3, t4;
    int i;
    if (done || port_frame < 4200 || !port_gx_native_ready_now()) return;
    done = 1;
    t0 = port_sys_seconds();
    for (i = 0; i < 10000; i++) GXSetNumTexGens(1);
    t1 = port_sys_seconds();
    for (i = 0; i < 10000; i++) GXSetNumChans(1);
    t2 = port_sys_seconds();
    for (i = 0; i < 10000; i++) GXSetTevColorIn(0, 15, 8, 10, 15);
    t3 = port_sys_seconds();
    for (i = 0; i < 10000; i++) port_nj_census(-1, 0, 0, 0);
    t4 = port_sys_seconds();
    {
        /* 10000 x 100 dependent adds: a million cycles of an ARM11 */
        uint32_t x = 0;
        double c0 = port_sys_seconds(), c1;
        for (i = 0; i < 10000; i++) {
#ifdef __arm__
            __asm__ volatile(".rept 100\n\tadd %0, %0, #1\n\t.endr" : "+r"(x));
#endif
        }
        c1 = port_sys_seconds();
        port_log("CPU clock: a million dependent adds in %.3f ms (%.0f MHz if one a cycle; x %u)", (c1 - c0) * 1e3,
                 1.0 / (c1 - c0), (unsigned)x);
    }
    port_log("GX bench (ns a call, typed way %s): GXSetNumTexGens %.0f, GXSetNumChans %.0f, GXSetTevColorIn %.0f, "
             "an empty host call %.0f", port_gx_native_ready_now() ? "open" : "closed", (t1 - t0) * 1e5, (t2 - t1) * 1e5,
             (t3 - t2) * 1e5, (t4 - t3) * 1e5);
}

void port_nj_census(int32_t what, uint32_t a, uint32_t b, uint32_t c)
{
    static int on = -1;
    static uint32_t last[2][3], epoch[2], total[2], same[2], same_quiet[2], since;
    uint32_t now;
    if (on < 0) on = port_setting_number("SOAL_NJ_CENSUS", 0) != 0, since = port_frame;
    if (what == 1 && port_nj_probe() == 17) nj_bench();
    if (!on || what < 0 || what > 1) return;
    now = port_gx_list_epoch();
    total[what]++;
    if (last[what][0] == a && last[what][1] == b && (what == 0 ? last[what][2] == c : c == 0)) {
        same[what]++;
        if (epoch[what] == now) same_quiet[what]++;
    }
    last[what][0] = a, last[what][1] = b, last[what][2] = c, epoch[what] = now;
    if (port_frame - since >= 600) {
        port_log("Ninja census, retraces %u-%u: texture chunks %u, repeated %u (%u with no list between); "
                 "strip materials %u, repeated %u (%u)", since, port_frame, total[0], same[0], same_quiet[0],
                 total[1], same[1], same_quiet[1]);
        since = port_frame;
        memset(total, 0, sizeof total), memset(same, 0, sizeof same), memset(same_quiet, 0, sizeof same_quiet);
    }
}

/* A census of Ninja's other drawer (SOAL_NJ_CENSUS=2, a measuring aid): the models fn_80287C14 meets, by the kinds
 * of their vertex chunks; their strip chunks by the model's type and the chunk's kind, with their vertices; and of the
 * textured strips (0x41, 0x42) of models of type 0x2A, how many read only slots the model's own chunks 0x2A store.
 * Logged every 600 retraces. */
extern int32_t fn_8029CFF0(void);
static uint32_t tree_marks[2], tree_counts[3];
static int tree_on;

/* After fn_80287C14's walks: what they began. */
void port_nj_census_tree_end(void)
{
    extern unsigned int port_gx_begin_count, port_gx_flush_count;
    tree_counts[0] += port_gx_begin_count - tree_marks[0];
    tree_counts[1] += port_gx_flush_count - tree_marks[1];
    tree_counts[2]++;
}

void port_nj_census_tree(const uint32_t *vlist, const int16_t *plist)
{
    enum { RANGES = 64 };
    static int on = -1;
    static uint32_t since, models, model_mask[16], mask_vertices[16], strips[3][4], strip_vertices[3][4];
    static uint32_t own, foreign, lighted, kept_lists, model_vertices, kept_calls, strip_count[3][4], env;
    extern unsigned int port_gx_begin_count, port_gx_flush_count;
    extern uint8_t lbl_803458A8[]; /* the kept lists (chunk 4), called by chunk 5 */
    uint16_t first[RANGES], count[RANGES];
    unsigned ranges = 0, mask = 0, type = 0, i, depth = 0;
    const uint8_t *v = (const uint8_t *)vlist, *p = (const uint8_t *)plist, *stack[4];

    if (on < 0) on = tree_on = port_setting_number("SOAL_NJ_CENSUS", 0) == 2, since = port_frame;
    if (!on) return;
    models++;
    tree_marks[0] = port_gx_begin_count, tree_marks[1] = port_gx_flush_count;
    while (v && (be32(v) & 0xFF) != 0xFF) {
        uint32_t w = be32(v), h = be32(v + 4), kind = w & 0xFF;
        type = w & 0x7FFF;
        if (kind == 0x29) mask |= 1;
        else if (kind == 0x2A) mask |= 2;
        else if (kind == 0x2C) mask |= 4;
        else mask |= 8;
        if (kind == 0x2A && ranges < RANGES) first[ranges] = (uint16_t)(h & 0xFFFF), count[ranges++] = (uint16_t)(h >> 16);
        model_vertices += h >> 16;
        mask_vertices[mask & 15] += h >> 16;
        v += 4 * (w >> 16) + 4;
    }
    if ((type & 0xFF) == 0x2C) type = 0x29;
    model_mask[mask & 15]++;
    while (p) {
        int c = (int16_t)be16(p), kind = c & 0xFF;
        p += 2;
        if (c == 0xFF) {
            if (!depth) break;
            p = stack[--depth]; /* back from a kept list */
            continue;
        }
        if (kind < 8) {
            if (kind == 4) {
                kept_lists++;
                if (!depth) break;
                p = stack[--depth];
                continue;
            }
            if (kind == 5 && depth < 4) { /* the kept list it calls, walked here as fn_80287F00 does */
                kept_calls++;
                stack[depth++] = p;
                p = (const uint8_t *)(uintptr_t)be32(lbl_803458A8 + 4 * (((unsigned)c >> 8) & 0xFF));
                if (!p) p = stack[--depth];
            }
        } else if (kind < 0x10) {
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            p += 2 + 2 * (int16_t)be16(p);
        } else {
            unsigned size = be16(p), cnt = be16(p + 2) & 0x3FFF, skip = (be16(p + 2) >> 14) & 3, t, k;
            const uint8_t *q = p + 4;
            int all_own = 1;
            uint32_t total = 0;
            t = (type & 0xFF) == 0x29 ? 0 : (type & 0xFF) == 0x2A ? 1 : 2;
            k = kind == 0x40 ? 0 : kind == 0x41 || kind == 0x42 ? 1 : kind < 0x48 ? 2 : 3;
            if (k == 1 && (c >> 8 & 0x40)) env++;
            strip_count[t][k] += cnt;
            for (i = 0; i < cnt; i++) {
                int length = (int16_t)be16(q);
                q += 2;
                if (length < 0) length = -length;
                total += (uint32_t)length;
                if (k == 1) {
                    while (length--) {
                        unsigned slot = be16(q), r, in = 0;
                        for (r = 0; r < ranges && !in; r++) in = slot - first[r] < count[r];
                        all_own &= in;
                        q += 2 * (3 + skip);
                    }
                } else {
                    break; /* not walked: their layouts differ */
                }
            }
            strips[t][k]++;
            strip_vertices[t][k] += total;
            if (t == 1 && k == 1) {
                if (all_own) own++;
                else foreign++;
                if (fn_8029CFF0()) lighted++;
            }
            p += 2 * (size + 1);
        }
    }
    if (port_frame - since >= 600) {
        port_log("Ninja tree census, retraces %u-%u: models %u (%u vertices); by vertex chunks (0x29 1, 0x2A 2, 0x2C 4, "
                 "other 8): 1 %u (%u), 2 %u (%u), 3 %u (%u), 4 %u, 5 %u, other %u; kept lists %u", since, port_frame,
                 models, model_vertices, model_mask[1], mask_vertices[1], model_mask[2], mask_vertices[2], model_mask[3],
                 mask_vertices[3], model_mask[4], model_mask[5],
                 models - model_mask[0] - model_mask[1] - model_mask[2] - model_mask[3] - model_mask[4] - model_mask[5],
                 kept_lists);
        port_log("Ninja tree census: strip chunks (untextured, textured, 0x43-0x47, other) of type 0x29: %u %u %u %u "
                 "(%u %u vertices); 0x2A: %u %u %u %u (%u %u); other: %u %u %u %u; textured 0x2A reading only their own "
                 "slots %u, others %u, with fn_8029CFF0 %u", strips[0][0], strips[0][1], strips[0][2], strips[0][3],
                 strip_vertices[0][0], strip_vertices[0][1], strips[1][0], strips[1][1], strips[1][2], strips[1][3],
                 strip_vertices[1][0], strip_vertices[1][1], strips[2][0], strips[2][1], strips[2][2], strips[2][3], own,
                 foreign, lighted);
        port_log("Ninja tree census: kept lists called %u; strips in the chunks of type 0x29 %u %u %u %u, 0x2A %u %u %u %u, "
                 "other %u %u %u %u; textured chunks with the normal's coordinates (flag 0x40) %u", kept_calls,
                 strip_count[0][0], strip_count[0][1], strip_count[0][2], strip_count[0][3], strip_count[1][0],
                 strip_count[1][1], strip_count[1][2], strip_count[1][3], strip_count[2][0], strip_count[2][1],
                 strip_count[2][2], strip_count[2][3], env);
        {
            static uint32_t all_begins, all_flushes, all_calls, all_bytes;
            extern unsigned int port_gx_list_calls, port_gx_list_call_bytes;
            port_log("Ninja tree census: in the walks (fn_80287F00) draws begun %u, flush primitives %u, walks %u; in all, "
                     "draws begun %u, flush primitives %u, display lists called %u (%u bytes)", tree_counts[0],
                     tree_counts[1], tree_counts[2], port_gx_begin_count - all_begins, port_gx_flush_count - all_flushes,
                     port_gx_list_calls - all_calls, port_gx_list_call_bytes - all_bytes);
            all_begins = port_gx_begin_count, all_flushes = port_gx_flush_count;
            all_calls = port_gx_list_calls, all_bytes = port_gx_list_call_bytes;
        }
        memset(tree_counts, 0, sizeof tree_counts);
        since = port_frame;
        models = model_vertices = own = foreign = lighted = kept_lists = kept_calls = env = 0;
        memset(strip_count, 0, sizeof strip_count);
        memset(model_mask, 0, sizeof model_mask), memset(mask_vertices, 0, sizeof mask_vertices);
        memset(strips, 0, sizeof strips), memset(strip_vertices, 0, sizeof strip_vertices);
    }
}

/* The strip material memo (SOAL_NJ_MATERIAL_MEMO, default 1). A strip chunk's material in fn_80287610 (type 0x29:
 * texture coordinate generation, colour channels, TEV, alpha compare, material and ambient colours) is about 40 GX
 * calls, and most materials repeat the one before. It is skipped when its GX state is already set:
 * - its inputs are those of the last material set: the caller's keys (ambient and diffuse alpha; texture, alpha,
 *   ambient flag), the light table's channel controls and ambient scale, and Ninja's alpha compare settings, which
 *   fn_8029CE6C and fn_8029CEA4 alone change (they call port_nj_material_forget);
 * - the lights are not dirty (the top bit of key1: fn_802A7D74 would load them);
 * - no GX setter of the registers it sets has been called since (port_gx_material_writes, counted by the host GX
 *   library; the memo is off when the library is the guest's), and no display list has been recorded or called
 *   since (port_gx_list_epoch);
 * - the GX calls go the typed way now, and did when the material was set (not into a display list).
 * The caller sets the material when this returns 0, then calls port_nj_material_set. */
unsigned int port_gx_material_writes;
extern unsigned int port_gx_native_pending;
void port_gx_native_sync(void);
unsigned int port_gx_texture_loads;
int port_gx_setters_counted;

/* The host GX library's (GXTransform.c); with the guest's (PORT_GX_GUEST=1) Ninja loads its matrices every time. */
__attribute__((weak)) int port_gx_matrices_kept(const float (*pos)[4], uint32_t id, const float (*tex)[4],
                                               uint32_t tex_id)
{
    (void)pos, (void)id, (void)tex, (void)tex_id;
    return 0;
}

static struct {
    int on, valid, pending;
    uint32_t key[2], writes, epoch;
    uint8_t chan[24], amb[4];
    uint32_t total, skipped, since;
} material_memo = {-1};

/* Counts the changes of Ninja's alpha compare settings, which only fn_8029CE6C and fn_8029CEA4 write, both through
 * port_nj_material_forget (nm_state.c's materials remembered by their inputs). */
uint32_t port_nj_alpha_epoch;

void port_nj_material_forget(void)
{
    material_memo.valid = 0;
    port_nj_alpha_epoch++;
}

int port_nj_material_same(uint32_t key0, uint32_t key1, const uint8_t *chan, const uint8_t *amb)
{
    if (material_memo.on < 0) {
        material_memo.on = port_setting_number("SOAL_NJ_MATERIAL_MEMO", 1) != 0 && port_gx_setters_counted;
        material_memo.since = port_frame;
        port_log("Ninja material memo %s", material_memo.on ? "on" : "off");
    }
    if (!material_memo.on) return 0;
    if (port_gx_native_pending & 2 /* NAT_MATERIAL */) port_gx_native_sync(); /* as the first of the calls would */
    material_memo.total++;
    if (port_frame - material_memo.since >= 600) {
        port_log("Ninja material memo, retraces %u-%u: strip materials %u, skipped %u", material_memo.since, port_frame,
                 material_memo.total, material_memo.skipped);
        material_memo.since = port_frame, material_memo.total = material_memo.skipped = 0;
    }
    if (material_memo.valid && !(key1 & 0x80000000u) && material_memo.key[0] == key0 && material_memo.key[1] == key1 &&
        material_memo.writes == port_gx_material_writes && material_memo.epoch == port_gx_list_epoch() &&
        !memcmp(material_memo.chan, chan, sizeof material_memo.chan) &&
        !memcmp(material_memo.amb, amb, sizeof material_memo.amb) && port_gx_native_ready_now()) {
        material_memo.skipped++;
        return 1;
    }
    /* Remembered as it will be once set: the lights loaded. */
    material_memo.valid = 0, material_memo.pending = 1;
    material_memo.key[0] = key0, material_memo.key[1] = key1 & ~0x80000000u;
    memcpy(material_memo.chan, chan, sizeof material_memo.chan);
    memcpy(material_memo.amb, amb, sizeof material_memo.amb);
    return 0;
}

/* After the material was set the faithful way: remember it, if it went the typed way. */
void port_nj_material_set(void)
{
    if (!material_memo.pending || !port_gx_native_ready_now()) {
        material_memo.valid = material_memo.pending = 0;
        return;
    }
    material_memo.pending = 0;
    material_memo.writes = port_gx_material_writes;
    material_memo.epoch = port_gx_list_epoch();
    material_memo.valid = 1;
}


/* The third drawer's material memo (SOAL_NJ_THIRD_MEMO, default 1). fn_80289390 (fn_802890A4's poly walk) sets before
 * every textured strip chunk of type 0x29 a coordinate generation, the channels (fn_8029DA24), the combiners and alpha
 * compare (fn_8029AE38 or fn_8029A4EC) and the colours and both lights (fn_802A1B54): some thirty GX calls, most of them
 * the same as the chunk's before. They are skipped when their inputs equal those of the last such material set (the
 * chunk's kind, mode, alpha, specular colour and diffuse alpha, the drawer's environment colours, Ninja's render mode and
 * alpha compare settings, the two light objects as that material left them), when no GX setter of those registers and
 * no apply of host code's writes (port_gx_material_writes), no load of a light (port_gx_light_loads) and no display list
 * recorded or called (port_gx_memo_epoch) came since. The walk's state kept from the GX library is given to it first, as
 * the first of those calls would. A skip leaves the flush primitive's flag as the last call (GXLoadLightObjImm) would;
 * state left dirty (the coordinate scales after a texture load) is written at the draw as after the calls, and genMode,
 * which the calls would mark dirty, holds their value already. */
unsigned int port_gx_light_loads; /* GXLight.c: lights loaded into the transform unit (a load that changes nothing apart) */
extern uint8_t lbl_80300760[], lbl_803457A8[];
uint32_t port_gx_memo_epoch(void);
void port_gx_bp_sent_set(int sent);
#define THIRD_KEY 9
/* fn_802A210C's writes of the two light objects (Ninja's light place and specular direction; ninja_802A20DC.c), the only
 * writer of them besides fn_802A1B54, whose writes follow from its inputs. */
unsigned int port_nj_light_writes;

static struct {
    int on, valid, pending;
    uint32_t key[THIRD_KEY];
    uint32_t writes, loads, light_writes, epoch;
    uint32_t total, skipped, since;
} third_memo = {-1};

int port_nj_third_same(int32_t kind, int32_t mode, int32_t tex, int32_t alpha, const uint8_t *spc, const uint8_t *dif)
{
    uint32_t key[THIRD_KEY], d = 0, epoch;
    unsigned i;

    if (third_memo.on < 0) {
        third_memo.on = port_setting_number("SOAL_NJ_THIRD_MEMO", 1) != 0 && port_gx_setters_counted;
        third_memo.since = port_frame;
        port_log("Ninja's third drawer's material memo %s (SOAL_NJ_THIRD_MEMO)", third_memo.on ? "on" : "off");
    }
    if (!third_memo.on) return 0;
    if (port_frame - third_memo.since >= LOG_RETRACES) {
        port_log("Ninja's third drawer's material memo, retraces %u-%u: strip materials %u, skipped %u", third_memo.since,
                 port_frame, third_memo.total, third_memo.skipped);
        third_memo.since = port_frame, third_memo.total = third_memo.skipped = 0;
    }
    third_memo.total++;
    if (port_gx_native_pending) { /* as the first of the calls would (GX_NATIVE_SYNC) */
        unsigned pending = port_gx_native_pending;
        uint32_t before = port_gx_material_writes;
        port_gx_native_sync();
        /* the walk's texture, blend or culling given to the library write none of the material's registers */
        if (!(pending & 2 /* NAT_MATERIAL */) && third_memo.writes == before) third_memo.writes = port_gx_material_writes;
    }
    key[0] = (uint32_t)(kind & 0xFFFF) | (uint32_t)(mode & 0xF) << 16 | (uint32_t)(tex != 0) << 20 |
             (uint32_t)(alpha != 0) << 21 | (uint32_t)(be16(lbl_803457A8 + 0x2A) == 1) << 22;
    memcpy(&key[1], spc, 4);
    key[2] = dif[3];
    for (i = 0; i < 5; i++) memcpy(&key[3 + i], lbl_80300760 + 0x0C + 4 * i, 4); /* f0c, f10, f14, f18[0..1] */
    memcpy(&key[7], lbl_80300760 + 0x20, 4);                                     /* f18[2] */
    key[8] = port_nj_alpha_epoch;
    epoch = port_gx_memo_epoch();
    if (third_memo.valid && epoch != ~0u && epoch == third_memo.epoch && third_memo.writes == port_gx_material_writes &&
        third_memo.loads == port_gx_light_loads && third_memo.light_writes == port_nj_light_writes) {
        for (i = 0; i < THIRD_KEY; i++) d |= key[i] ^ third_memo.key[i];
        if (d == 0) {
            port_gx_bp_sent_set(1); /* as GXLoadLightObjImm leaves it */
            third_memo.skipped++;
            return 1;
        }
    }
    third_memo.valid = 0, third_memo.pending = 1;
    memcpy(third_memo.key, key, sizeof key);
    return 0;
}

/* After such a material was set by Ninja's calls: remembered with the light objects as they left them. */
void port_nj_third_set(void)
{
    uint32_t epoch = port_gx_memo_epoch();

    if (!third_memo.pending || epoch == ~0u) {
        third_memo.valid = third_memo.pending = 0;
        return;
    }
    third_memo.pending = 0;
    third_memo.light_writes = port_nj_light_writes;
    third_memo.writes = port_gx_material_writes;
    third_memo.loads = port_gx_light_loads;
    third_memo.epoch = epoch;
    third_memo.valid = 1;
}

/* The strip vertex format memo (SOAL_NJ_VERTEX_MEMO, default 1). fn_802A49F4 sets at every strip chunk the same vertex
 * descriptor (position and normal direct, texture coordinate indexed) and the attribute formats of GX_VTXFMT2 or
 * GX_VTXFMT3 (each always the same): seven GX calls and, at the draw, the registers written again. Skipped when that
 * format was set by it before, and since then no GX setter of the vertex descriptor or formats has been called but
 * its own (port_gx_vertex_writes, counted by the host GX library), no display list has been recorded or called
 * (port_gx_list_epoch), and the typed way was open then and is now. The formats 2 and 3 are remembered apart: setting
 * one leaves the other. The caller sets them when this returns 0, then calls port_nj_vertex_set. A skip still marks
 * the descriptor as written (port_gx_vertex_kept): the game's GXSetMisc(GX_MT_XF_FLUSH, 8) makes GXBegin send a flush
 * primitive after raster register writes unless the descriptor was written since, as the faithful path does. */
unsigned int port_gx_vertex_writes;

static struct {
    int on, pending;
    uint8_t set[2]; /* GX_VTXFMT2, GX_VTXFMT3 */
    uint32_t writes, epoch;
    uint32_t total, skipped, since;
} vertex_memo = {-1};

/* The host GX library's (GXGeometry.c); the memo is off with the guest library, which has none. */
__attribute__((weak)) void port_gx_vertex_kept(void) {}

int port_nj_vertex_same(uint32_t fmt)
{
    int clean;
    if (vertex_memo.on < 0) {
        vertex_memo.on = port_setting_number("SOAL_NJ_VERTEX_MEMO", 1) != 0 && port_gx_setters_counted;
        vertex_memo.since = port_frame;
        port_log("Ninja vertex format memo %s", vertex_memo.on ? "on" : "off");
    }
    if (!vertex_memo.on) return 0;
    vertex_memo.total++;
    if (port_frame - vertex_memo.since >= 600) {
        port_log("Ninja vertex format memo, retraces %u-%u: strip chunks %u, skipped %u", vertex_memo.since, port_frame,
                 vertex_memo.total, vertex_memo.skipped);
        vertex_memo.since = port_frame, vertex_memo.total = vertex_memo.skipped = 0;
    }
    clean = port_gx_native_ready_now() && vertex_memo.writes == port_gx_vertex_writes &&
            vertex_memo.epoch == port_gx_list_epoch();
    if (!clean) {
        vertex_memo.set[0] = vertex_memo.set[1] = 0;
    } else if (vertex_memo.set[fmt & 1]) {
        vertex_memo.skipped++;
        port_gx_vertex_kept();
        return 1;
    }
    vertex_memo.pending = 1;
    return 0;
}

/* After the formats were set the faithful way: remember them, if they went the typed way. */
void port_nj_vertex_set(uint32_t fmt)
{
    if (vertex_memo.on <= 0) return;
    if (!vertex_memo.pending || !port_gx_native_ready_now()) {
        vertex_memo.set[0] = vertex_memo.set[1] = 0;
        vertex_memo.pending = 0;
        return;
    }
    vertex_memo.pending = 0;
    vertex_memo.set[fmt & 1] = 1;
    vertex_memo.writes = port_gx_vertex_writes;
    vertex_memo.epoch = port_gx_list_epoch();
}

/* Ninja's shadows in the stencil buffer on the 3DS (ninja_native.h, NM_STENCIL; SOAL_NJ_SHADOW_STENCIL, default
 * 1). The console counts the shadow volumes in the frame buffer's red and saves and restores the red with copies
 * of the screen, which the 3DS's drawing does not make (they come out black, and the red with them). A round of
 * shadows (draw_submission.c, drawRenderCaptureLists) begins with fn_802AB608, which sends CLEAR and, after its
 * quad, VOLUMES: the volumes' display lists are then called as recorded; fn_802AB460 sends SHADOW for its quad
 * and OFF. A mode not sent (the typed way closed) leaves the round to the console's way, or, after it began,
 * without its shadow; the drawing thread sets OFF at each frame's start. 0 when the mode was not sent. */
static struct {
    int on, round;
    uint32_t rounds, stenciled, unsent, since;
} shadow = {-1};

int port_nj_shadow(int mode)
{
#ifdef __3DS__
    uint8_t *to;
    if (shadow.on < 0) {
        shadow.on = port_setting_number("SOAL_NJ_SHADOW_STENCIL", 1) != 0;
        shadow.since = port_frame;
        port_log("Ninja shadows %s", shadow.on ? "in the stencil buffer" : "the console's way");
    }
    if (mode == NM_STENCIL_CLEAR) {
        shadow.round = 0;
        shadow.rounds++;
        if (port_frame - shadow.since >= 600) {
            port_log("Ninja shadows, retraces %u-%u: rounds %u, in the stencil %u, modes not sent %u", shadow.since,
                     port_frame, shadow.rounds, shadow.stenciled, shadow.unsent);
            shadow.since = port_frame, shadow.rounds = shadow.stenciled = shadow.unsent = 0;
        }
    }
    if (!shadow.on || (mode != NM_STENCIL_CLEAR && !shadow.round)) return 0;
    to = port_gx_native_open(2);
    if (!to) {
        shadow.unsent++;
        return 0;
    }
    to[0] = NM_STENCIL, to[1] = (uint8_t)mode;
    port_gx_native_close(2);
    if (mode == NM_STENCIL_CLEAR) shadow.round = 1, shadow.stenciled++;
    if (mode == NM_STENCIL_OFF) shadow.round = 0;
    return 1;
#else
    (void)mode;
    return 0;
#endif
}

/* Whether the round of shadows begun last goes the stencil's way. */
int port_nj_shadow_round(void)
{
    return shadow.round;
}

/* A census of renderer 1's models (fn_802890A4: fn_80288FC8's object trees and the game's single models; SOAL_NJ_CENSUS=3,
 * a measuring aid): per 600 retraces, the models, their vertex chunks by format and vertices, and the poly chunks they
 * would walk by the type (the last vertex chunk's format) and kind, with the strips and their vertices, the texture,
 * colour and kept-list chunks, and the passes (lbl_80346A50). */
void port_nj_census_r1(const uint32_t *vlist, const int16_t *plist, int32_t pass)
{
    static int on = -1;
    static uint32_t since, models, no_vlist, no_plist, vchunks[8], vverts[8], passes[8];
    static uint32_t poly[8][4], polystrips[8][4], polyverts[8][4], textures, colours, kept, called, other, flags[64];
    static const uint32_t formats[8] = {0x29, 0x2A, 0x2B, 0x2C, 0x22, 0x23, 0x24, 0};
    const uint8_t *v = (const uint8_t *)vlist, *p = (const uint8_t *)plist;
    unsigned type = 0, i, t, k;

    if (on < 0) on = port_setting_number("SOAL_NJ_CENSUS", 0) == 3, since = port_frame;
    if (!on) return;
    models++;
    passes[pass & 7]++;
    if (!v) no_vlist++;
    if (!p) no_plist++;
    while (v && (be32(v) & 0xFF) != 0xFF) {
        uint32_t w = be32(v), h = be32(v + 4);
        for (i = 0; i < 7 && formats[i] != (w & 0xFF); i++) {}
        vchunks[i]++, vverts[i] += h >> 16;
        type = w & 0xFF;
        if (type == 0x2C) type = 0x29;
        v += 4 * (w >> 16) + 4;
    }
    for (t = 0; t < 7 && formats[t] != type; t++) {}
    while (p) {
        int c = (int16_t)be16(p), kind = c & 0xFF;
        p += 2;
        if (c == 0xFF) break;
        if (kind < 8) {
            if (kind == 4) { kept++; break; }
            if (kind == 5) called++;
        } else if (kind < 0x10) {
            textures++;
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            int len = (int16_t)be16(p);
            colours++;
            p += 2 + 2 * len;
        } else {
            unsigned size = be16(p), cnt = be16(p + 2), n = cnt & 0x3FFF, s, verts = 0;
            const uint8_t *q = p + 4;
            k = kind == 0x40 ? 0 : kind == 0x41 ? 1 : kind == 0x42 ? 2 : 3;
            poly[t][k]++;
            flags[(c >> 8) & 0x3F]++;
            if (k == 1 || k == 2) {
                for (s = 0; s < n; s++) { /* a strip: its length (negative: the other side), then index + uv pairs */
                    int len = (int16_t)be16(q);
                    len = len < 0 ? -len : len;
                    verts += len;
                    q += 2 + len * 2 * (3 + (cnt >> 14));
                }
            }
            polystrips[t][k] += n, polyverts[t][k] += verts;
            p += 2 * (size + 1);
        }
    }
    if (port_frame - since >= 600) {
        char line[900];
        size_t used = 0;
        used += snprintf(line + used, sizeof line - used, "renderer 1, retraces %u-%u: %u models (no vlist %u, no plist %u), passes",
                         since, port_frame, models, no_vlist, no_plist);
        for (i = 0; i < 8; i++) if (passes[i]) used += snprintf(line + used, sizeof line - used, " %u:%u", i, passes[i]);
        used += snprintf(line + used, sizeof line - used, "; vertex chunks");
        for (i = 0; i < 8; i++) if (vchunks[i]) used += snprintf(line + used, sizeof line - used, " %02X:%u/%u", formats[i], vchunks[i], vverts[i]);
        used += snprintf(line + used, sizeof line - used, "; poly chunks (type kind: chunks/strips/vertices)");
        for (t = 0; t < 8; t++) for (k = 0; k < 4; k++) if (poly[t][k])
            used += snprintf(line + used, sizeof line - used, " %02X %s:%u/%u/%u", formats[t], k == 0 ? "40" : k == 1 ? "41" : k == 2 ? "42" : "4x",
                             poly[t][k], polystrips[t][k], polyverts[t][k]);
        used += snprintf(line + used, sizeof line - used, "; textures %u, colours %u, kept %u, called %u; flags", textures, colours, kept, called);
        for (i = 0; i < 64 && used < sizeof line - 16; i++) if (flags[i]) used += snprintf(line + used, sizeof line - used, " %02X:%u", i, flags[i]);
        port_log("%s", line);
        since = port_frame, models = no_vlist = no_plist = textures = colours = kept = called = other = 0;
        memset(vchunks, 0, sizeof vchunks), memset(vverts, 0, sizeof vverts), memset(passes, 0, sizeof passes);
        memset(poly, 0, sizeof poly), memset(polystrips, 0, sizeof polystrips), memset(polyverts, 0, sizeof polyverts);
        memset(flags, 0, sizeof flags);
    }
}
