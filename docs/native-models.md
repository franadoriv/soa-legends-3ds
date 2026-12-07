# Native drawing of Ninja's chunk models: design

Status: a design, partly implemented in port/host/ninja_native.c (see "What is built" below; it differs from the design
in places). Paths are relative to the repository root. Marks used below: **[V]** read in the source named; **[G]** a
guess; **[M]** to be measured on the console, or on x86 where said.

## Plan of 2026-12-06: the whole model native, materials and textures included
Why: what was built (below) moved vertices and strips but left the poly-chunk walk, the materials and the textures in
Ninja's guest code, with ~40 GX calls a material; the per-model work stayed, and the gain was nil. Measured in the heavy
window (4100-4700): the chunk models are ~27 of the game thread's ~37 ms a retrace; a GX call costs 200-600 ns however
its writes travel; becc's byte swaps themselves under 1 ms (AGENTS.md). So the walk itself must leave guest code and the
GX library.

**Per frame, game thread, per model** (host code, `port_nm_draw` in draw_model): the cull test (fn_80288C68, ported with
the same arithmetic); the cooked model's side effects on Ninja's globals (counters, `lbl_80346620`, `aramSize`,
`lbl_80347EA0`, `lbl_80347FB4`, `lbl_80347EF0`); the program run for the pass(es) on host data, resolving what changes
at run time (texlist entries, `_nj_control_3d_flag_` and the constant material and attributes, the light table's
channels and ambient, the alpha-compare and z-compare globals, the blend globals, the filter and LOD fields); one ring
command NM_MODEL: Ninja's matrix (or the bones), then per batch drawn: the batch, a material state id, a texture state
id, the cull modes. No GX call, no vertex, no pipe byte.

**Material and texture states** are GX register values, computed in host code from those inputs by an encoder of
Ninja's few setups (fn_8029AA14, fn_80299BD8, fn_8029A1C8 TEV stages; fn_8029D8B0 channels; fn_802A7D74 colours;
set_blend; alpha compare and z-compare location; the identity texgen; fn_8029D0F4's texture object with the game's LOD
callback, a pure function of its index, and its TLUT loads). Writes that only change some fields carry a mask (TEV order
pairs, the alpha stages' swap fields, the blend register, the z-compare bit, genMode's counts): the other fields stay as
the registers hold them, as the GX library's read-modify-write leaves them. States are interned (a hash of their
inputs, then an id), so a frame computes nothing it has seen.

**The states' writes stay, as the faithful calls' do**: a later draw may rely on what a model left (a model
without a blend chunk draws with the blend of the one before), so nothing is put back. Applying a state on the game
thread is a loop over its writes: the GX library's shadow of each register (`__GXData`: TEV stages, orders, blend,
pixel control, genMode, channel colours, the texture map's image and mode for the coordinate scales) and the framer's
copy of the registers (gfx_fifo.c, SOAL_GX_SAME) are updated, and only the writes that change a register go into the
ring, as typed commands. So the GX library, Ninja's GX caches, the framer and the drawing thread keep agreeing, and a
material costs tens of stores and compares instead of ~40 GX calls (200-600 ns each).

**Drawing thread, NM_MODEL**: the register writes are executed as any; each batch is drawn from its mesh with the
PICA state derived as for any draw (so the pictures are those of today's conversion by construction). Later, on
measurement: the PICA state derived per (material, texture) kept, so a batch costs a state bind and a draw.

**Display lists**: a model drawn while one is recorded writes the same NM_MODEL bytes into the list; the ids it names
stay alive until no list recorded since can be called (states and meshes freed two frames after their last use).

**Checks**: x86 (CPU back end) frames byte-identical with the module on and off; an x86 check mode that computes each
material's and texture's state with the encoder and compares it, under the masks, with the registers the faithful calls
wrote, over the attract demo; on the console, both windows measured and the usual shots.

**Order**: (1) the encoder and its x86 check, nothing drawn differently; (2) the cooked program, NM_MODEL and its
execution for immediate draws of rigid textured models, the rest faithful (counted by reason); (3) recorded display
lists; (4) untextured strips, skinned models, kept lists 4/5, 0x2A and env; (5) the derived PICA state kept per state
pair on the drawing thread; (6) lights sent when the light table changes (today they are loaded at every object).

## What is built (SOAL_NINJA_NATIVE, on by default on the 3DS)
- The hook is `port_nm_model` in draw_model and `port_nm_strips` in fn_802A49F4 (only the textured strips of type
  0x29, drawn straight away; a model drawn while a display list is recorded stays faithful: "not ready").
- Not the symbolic slot map of §3.1 but chains: each slot keeps the links that wrote it since its last store (a link: a
  chunk met in a model drawn natively, with Ninja's matrix then, and the record). A strip chunk's mesh is made at its
  first draw from the chains of the slots it reads: each vertex is its terms (local position, weight, store or add),
  oldest first, and its last term's normal; each different chunk met is a bone (at most 32). A hash per slot (which
  chunks of which models, in which order) is summed over the slots a mesh reads: when a later frame's sum differs the
  mesh is made again (6 times at most, then faithful). A mesh whose bones are all the model's own chunks needs no check.
  A bone's matrix is found again by a witness: a slot and a depth in its chain.
- Faithful readers make the slots they read from their chains, oldest link first, with port_ninja_pairs and
  port_ninja_weighted: models drawn the faithful way (their `external` ranges), every faithful strip chunk of
  fn_802A49F4, and the host transforms' reads (an add) and partial writes.
- NM_DRAW: opcode, flags, bones n, a byte unused, the batch pointer, then n × 12 floats: 8 + 48n bytes.
- The drawing thread writes the batch's vertices into the frame's vertex buffer at each draw (no meshes in linear
  memory yet): a vertex of one bone with weight 1 in that bone's palette slot (7 slots; slot 0 then holds the
  console's matrices alone), any other blended on the CPU (`nm_vertex_after`, the arithmetic of the host transforms).
- Change detection: comparing every native model's lists with a copy at each draw cost 3.1 ms a retrace in the heavy
  window (the bytes are read again from memory, with the copy's). Now: the lists' first and last 32 bytes; the whole
  lists when a range the game stored for the GPU (DCFlushRange, DCStoreRange and the others, port/host/os.c) touched
  them since the model's last draw: the UV writers and the morph flush what they rewrite; otherwise SOAL_NM_CHECK
  (128) bytes a draw, in turn. deform.c stores nothing for the GPU: its changes are seen late.
- Census in the attract demo (both windows): no mesh reads another node's slots, no vertex has more than one term, every
  weighted chunk met stores with weight 1 into its model's own slots. The skinned path is built and runs, but these
  scenes do not exercise blending or shared meshes.

## 0. Summary
- The hook is `draw_model`, the body of fn_802873BC (extern/ninja/src/ninja/ninja.c, under PORT_GUEST). It runs once
  per model (one per node). Ninja's tree walk, its motion and the game's node callbacks stay as they are.
- The first time a model is seen, a mesh is built from its chunks. Vertices stay in the space Ninja's vertex chunks give
  (before the current matrix), in a layout the PICA reads directly. Each material's strips become indexed triangles (a
  "batch"). The material, texture and blend chunks become a short "program".
- Each frame the game thread runs that program in host code. It makes the same GX calls Ninja makes for materials and
  textures, ported one for one. For each strip batch it then writes one new ring command, NM_DRAW, with the mesh, the
  batch and the matrices that batch needs. The game thread transforms no vertex and writes none to the pipe.
- The drawing thread draws an NM_DRAW with the GX state it already holds. TEV, blending, alpha, depth, culling and
  lighting therefore go through the code that makes today's pictures. Vertices come from the mesh in linear memory; the
  shader's palette is filled from the command.
- Weighted vertex chunks spread one skinned vertex over several nodes. The build turns that into per-vertex influences;
  the shader blends up to 4 influences from a palette of 8 bones per draw.
- The game records some models into display lists (translucent models, drawn later in sorted order). Those lists get
  the same NM_DRAW bytes instead of vertices.
- Anything the module cannot represent stays on the faithful path. That choice is made per model at build time and
  counted.

## 1. The chunk format as fn_802873BC reads it
**Model and node [V ninja_lib.h].** `NjModel`: `vlist` (u32 words), `plist` (s16 words), the bounding-sphere centre,
then the radius `r`. `NjObj` holds evalflags, the model, the position, rotation (angles, or a quaternion with flag 0x400),
scale, the child and the sibling.

**Vertex chunks (VtxChunksR1a) [V ninja.c].**
- Layout: word 0 = type (bits 0-7) | flags (bits 8-15) | size (bits 16-31, in words, counted after word 0); word 1 = slot
  offset (bits 0-15) | count (bits 16-31); then the records. Type 0xFF ends the list. Every chunk is stepped over by its
  size, including types not handled.
- 0x29: 24-byte records (position, normal). fn_802A21C4 writes them to 24-byte slots at `lbl_80347EFC + 24*(off+i)`:
  P = M·p and N = M3x3·n, where M is the current matrix `lbl_80347EB4`. N is not inverse-transposed and not normalised.
  Subnormals are flushed to zero (port/guest/ninja_asm.c; the host-code version is port_ninja_pairs).
- 0x2A: 28-byte records (position, normal, colour word) go to 28-byte slots at `base + 28*(off+i)` (fn_802A5D20). The
  same buffer is addressed with another stride, so the tracking below works in bytes, not slot numbers.
- 0x2C: 28-byte records (position, normal, tag), each into the 24-byte slot `off + (tag & 0xFFFF)`.
  - Weight = (tag >> 16) × `lbl_80347ED8`. That scale is 1/255, set at boot (src/game/system/main.c, fn_80288F4C).
  - Flags bits 8-15 equal to 0 mean "store": slot = w·P, w·N. Otherwise "add": slot P = P·w + old P.
  - On add, the normal becomes N·w + N and the old normal is ignored. That is the assembly's own behaviour, kept in
    port_ninja_weighted.
  - After a 0x2C chunk the model's type counts as 0x29.
- Side effects:
  - `lbl_80346620.{n,data,dst}` and the counters `lbl_80347EF4`/`EF8` are updated for every chunk.
  - `aramSize` (0x80347E10) gets the last chunk's `w & 0x7FFF` (0x29 after a 0x2C). This is done only when `vlist` is
    non-null; a model without a vlist keeps the previous model's type.
  - No reader of the counters `lbl_80347EF0/EF4/EF8` was found (searched in extern/ninja/src and src/game).
- Other writers of the slot buffer: renderer fn_802A7680 (via `lbl_80346620`) and the game's two-point-lit drawer
  (src/game/model/model_chunk_utilities.c, `modelTransformTwoPointLitVertexChunks`).

**Poly chunks (fn_80287610) [V ninja.c].** An s16 stream. Header c: kind = c & 0xFF, flags = c >> 8. The value 0x00FF
ends the list.
- Kinds 0-7:
  - 1 = blend (`set_blend`, ninja_blend.h): source factor from bits 11-13, destination from bits 8-10, through a table.
    With `_nj_control_3d_flag_` & 0x8000, `lbl_80347EE0` replaces the chunk's mode. It calls `GXSetBlendMode` with the
    runtime `lbl_803457A8.blendType/blendOp`.
  - 4 = keep the rest of the list in `lbl_803458A8[c>>8]`, increment `lbl_80347F24`, and stop.
  - 5 = draw that kept list here with the current data, then decrement `lbl_80347F24`.
  - Other kinds below 8: nothing.
- Kinds 8-0xF, texture (fn_8029D0F4, nj-05_ninja_8029D010.inc):
  - One more short follows. Bits 0-12 are a texture number in the current texlist (`lbl_803457A8.texlist`), resolved at
    draw time. Bits 14-15 give the filter mode (`lbl_803457A8.f18`).
  - Header flags: 0x2000 and 0x1000 clamp S and T; 0x8000 and 0x4000 mirror them.
  - Bits 8-11 are passed to the game's callback `lbl_80347F78`. That is texApplyLodBiasIndex, installed by
    src/game/model/actor_draw.c; it sets the LOD bias and the edge and anisotropy fields.
  - It builds a GXTexObj (CI textures with TLUT loads when `lbl_80346A2C` is set), calls GXInitTexObjLOD, then
    GXLoadTexObj(TEXMAP0).
  - Quirk: if the next short & 0x18 is non-zero, 8 shorts are skipped. Its meaning is unknown; the builder copies it.
- Kinds 0x10-0x3F, material (fn_8029D698):
  - A length short, then (kind − 0x10) bit 0 diffuse, bit 1 ambient, bit 2 specular, each colour as 2 shorts.
  - `_nj_control_3d_flag_` & 0x10 replaces the diffuse with `_nj_constant_material_`; & 0x20 adds it.
  - Then the blend as for kind 1.
- Kinds 0x40 and above, strips:
  - A size short (counts the shorts after it), then a count short: bits 0-13 = strips, bits 14-15 = `nuv`, the extra
    shorts per vertex.
  - With `_nj_control_3d_flag_` & 0x800, the flags first go through `_nj_constant_attr_and_/or_` (runtime values).
  - Flag 0x200 picks the one-stage TEV (fn_8029AA14); without it, the five-stage TEV (fn_80299BD8).
  - Flag 0x800 marks alpha: pass filtering and the "alpha" compare/z-compare globals.
  - Flag 0x2000 goes to `lbl_80347EA0`.
  - Flag 0x400 is masked out (`& 0x2A`), so `ambf` is always 0.
  - Then come GXSetTexCoordGen2(TEXCOORD0, MTX2x4, TEX0, IDENTITY, 0, PTIDENTITY), fn_8029D8B0 (channel controls from the
    light table), the TEV and fn_802A7D74:
    - material colour = (255,255,255, diffuse alpha) for textured strips, the full diffuse for kind 0x40;
    - ambient = chunk ambient × table ambient >> 8;
    - the lights are loaded when the table is dirty; fn_802872D4 marks it dirty for each object.
  - `fn_802A8F40(1)` runs for every strip chunk the pass does not skip, drawn or not.
  - Which function draws, by (kind, type): (0x41/0x42, 0x29) fn_802A49F4; (0x41/0x42, 0x2A) fn_802A4FC8 with env
    (`lbl_80347F7C`) or fn_802A52C4; (0x40, 0x29) fn_802A2F84; (0x40, 0x2A) fn_802A33EC with env or fn_802A35F0.
  - Kinds 0x43 and above draw nothing here.
- Ninja names, mapped from the SDK conventions [G]: 0x200 "ignore specular", 0x800 "use alpha", 0x2000 "flat".

**Strips (fn_802A49F4) [V ninja_802A44F0.c].**
- Each strip: a length (negative = the other culling table), then records of (3 + nuv) shorts: slot index, u, v, then
  the user shorts.
- GX format: position F32 and normal F32 direct from the slot. TEX0 is index16, where the index is the vertex's number
  in the strip, into an array starting at the strip's first u with stride 6. So with nuv ≠ 0 the UVs read are not the
  records' own; the builder copies this exactly.
- Formats: VTXFMT2 (UV/256) for 0x41, VTXFMT3 (UV/1024) for 0x42.
- Culling: `lbl_803008C0[1][E20]` for positive strips, `lbl_80300898[1][E20]` for negative ones (both tables are data in
  the DOL).
- Before the walk, fn_8029C8A0 loads `lbl_803007C8` into XF position and normal slot 3 and TEXMTX0 from
  `lbl_803464A0`. `lbl_803007C8` is also the matrix stack's first entry (njInitMatrix), probably the identity [G].

**Passes [V].** `lbl_80346A50` sets E20 = `lbl_80347E20`: 1→0 (everything), 2→1 (opaque only), 3→2 (alpha only), 4→3 then
4 (alpha, twice), 5→3, 6→4. The draw queue sets the pass (fn_802A8D64/fn_802A8E50 in src/game/graphics/draw_submission.c,
also with a null buffer for immediate opaque draws). fn_802A8BA4 sets it back to 1.

**What the scenes use.** From the code [V]:
- The texture LOD callback is always installed, and the weight scale is set at boot, so weighted chunks are expected.
- Title, presentation and battle-transition code set `_nj_control_3d_flag_` and the constant attribute/material.
- Env mode (fn_8029CFF8) is switched around requests with flag 0x2000.
- Translucent models are recorded into display lists each frame and replayed sorted (comment in port/host/gfx_fifo.c).
- Shape morphs draw through fn_802873BC (src/game/model/nj_motion_shape_draw.c).
- The game rewrites chunk data in place:
  - strip UVs: src/game/model/motion_uv_and_moonfish.c `modelApplyUvSnapshotOffset`, and the UV-wrap code in
    model_chunk_utilities.c;
  - texture clamp flags: `modelNodeClearTextureClamp`;
  - vertex positions: src/game/model/deform.c;
  - shape morphs: fn_80296424 called from fn_80295EB8.
- Which chunk types, nuv values, influence counts and chunk 4/5 uses the data actually holds is not known [M: step 0].
  Measured in the heavy window 4100-4700 (fn_802873BC only; a PICA frame every 2 retraces): of 29-33k vertices a
  frame, fn_802873BC's strips are about 14k; the rest come from other renderers. Per retrace: 95 models native
  (3,970 strip vertices), 41 recorded into display lists (2,260), 8 with untextured strips (520), 3 changing (330),
  15 kept-list calls. Weighted: see "What is built".

## 2. The hook
**Level.** Per model, in `draw_model`: `r = port_nm_draw(m); if (r != PORT_NM_OLD) return r;`, then the faithful body.
- Every fn_802873BC path passes there:
  - fn_802872D4 through fn_80288DE4;
  - the motion walkers fn_80295E6C, fn_80295140, fn_8029638C;
  - the shape walkers fn_802A9338 and fn_802A9B94;
  - draw_submission.c's direct call.
- Why not per object tree: the walkers call the game's node callback `lbl_80347E60` (modelRunNodeCallbacks;
  b_get_mot_mat.c captures node matrices). They also toggle evalflags 8 per motion key (fn_8029518C), and they use the
  model's return value (−1 = culled) to skip children (flag 0x100) [V]. Keeping the walk keeps all of that.
- Data shared across nodes (skinning, kept lists 4/5, models without a vlist) goes through a tracker (§3.1, §5).

**What `port_nm_draw` reads** (guest memory, big-endian):
- `_nj_control_3d_flag_`: 0x100 sphere cull, 0x10/0x20 constant material, 0x800 constant attribute, 0x8000 blend
  override. Also `_nj_constant_*` and `lbl_80347EE0`.
- `lbl_80347EB4`, the current matrix.
- `lbl_80346A50` and the cull tables.
- The cull test's inputs: `lbl_80347EA4`, `lbl_80345828`, `lbl_80345850`, `lbl_80345878`, with fn_80288C68 ported in the
  same order of operations.
- The light table `lbl_80344DE0`: dirty flag, channel masks and functions, ambient, lights' view positions.
- `lbl_803457A8`: texlist, blend type/op, `mode`, filter, wraps, LOD fields, the caches w48/w4c.
- The alpha-compare and z-compare globals (`lbl_80346A38`…`lbl_80347F64`, `lbl_80347F50`, `lbl_80346A40`).
- The TLUT globals (`lbl_80346A2C`, `lbl_80346A20/24/28`, `lbl_80347F3C`).
- `lbl_80347F78` (callback), `lbl_80347F7C` (env), Ninja's GX caches `lbl_80347F74/F70/F6C/F68`, `aramSize`, and the
  display-list state (`lbl_80347FA0`; the CP control link bit that gfx_fifo.c's `record` reads).

**What it must write, as the faithful path does:**
- `lbl_80347E20`, `aramSize`, `lbl_80346620.*`, the counters EF0/EF4/EF8, `lbl_80347EA0`, `lbl_80347FB4`,
  `lbl_803458A8`/`lbl_80347F24`;
- the `lbl_803457A8` fields and Ninja's GX caches, through the ported functions;
- the return value (0, or −1 when culled).

## 3. The cache
**3.1 Build at first sight.** The builder copies fn_80287610 step for step, but on symbols:
- Material, texture and blend chunks become program ops: BLEND(c), TEXTURE(c, id), MATERIAL(c, colour shorts),
  STRIP(c, batch), KEEP(n), CALL(n).
- Slot references go through a symbolic slot map: each byte range maps to a list of terms (contributor, raw weight,
  local position, local normal). A store replaces the list; an add appends to it.
- The tracker, per object draw: each model's vertex chunks record which slot ranges they wrote, and keep a copy of that
  model's matrix. It is filled from cooked per-model chunk lists, so the cost is per chunk, not per vertex.
- A model is self-contained (rigid) when every slot its strips read gets a store from its own vlist. Otherwise it
  depends on the contributors in the tracker; the group palette is [contributors…, the model itself].
- A mesh vertex is (terms, raw u, raw v[, colour]), deduplicated.
- Anything not representable marks the entry OLD with a reason, counted in the status.
- Builds per frame are capped. Over the cap, the model draws on the faithful path that frame.

**3.2 Key, lifetime, invalidation.**
- Key: the plist address, plus the vlist address and a fingerprint (the first two words and the length of each list).
  A dependent model's key also includes the sequence of its contributors (model, chunk).
- Lookup: open addressing on the plist address, then the fingerprint check (a few loads).
- Kept-list suffixes (chunk 4/5) are programs keyed by their own start address.
- Invalidation:
  1. Frees: a PORT_GUEST hook in OSFreeToHeap (extern/sdk/dolphin/os/OSAlloc.c) drops entries whose lists lie in the
     freed block.
  2. Disc reads and ARAM transfers into RAM (port/host/dvd.c and the ARAM code) drop entries in the target range.
  3. Known rewriters call `port_nm_dirty(p, bytes)`: fn_80296424 (morph), the deform.c writers, the UV writers. These
     mark the entry dynamic. `modelNodeClearTextureClamp` forces one rebuild.
  4. The fingerprint check on every lookup.
  5. `SOAL_NM_VERIFY=1` hashes every cached model's lists every frame and logs differences, to find writers not yet known
     (x86 and console).
- Lifetime: entries live in the port's heap with LRU eviction past `SOAL_NM_HEAP` [G 6 MB]. A dropped mesh is sent as
  NM_FREE; the drawing thread frees it after the frame that used it, as gfx_pica.c retires textures.

**3.3 PICA vertex layout.**
- Stream A, static:
  - position: 3 floats (12 bytes). Quantising to s16 with a scale per mesh is a later, measured option.
  - normal: 3 s16, normalised (6 bytes + 2 padding). The shader normalises anyway (pica.v.pica, as gfx_draw.c's CPU
    path does [V]).
  - colour: 4 u8, only for 0x2A meshes.
- Stream B, UV: 2 s16, raw GX fixed point (4 bytes). It is a separate buffer so a UV-dynamic mesh replaces only this.
- Skinned meshes add: positions 2-4 (12 bytes each), 4 u8 bone slots, and 4 s16 raw weights (tag >> 16, scaled by
  `lbl_80347ED8` in the shader).
- Size: rigid 24 bytes a vertex; with K influences, 24 + 12(K−1) + 12.
- The CPU copy keeps the exact source floats, weights and term order, for the CPU back end (§4.3).

**3.4 Batches and indices.**
- One batch per strip chunk. Indices are u16 triangles in strip order, with GX's winding: the formula of gfx_pica.c's
  `fast_indices`.
- Negative strips are stored twice:
  - "flipped": winding reversed, in one range. Used when the two tables give opposite modes, as port_ninja_strip_set
    does today with `flip`.
  - "runs": in original order, cut into runs of the same sign. Used for the other combinations; each run gets its own
    cull mode.
- Batches over 8 bones are cut sequentially at the 9th bone, which keeps triangle order (§5).
- A batch records: kind (UV/256, UV/1024, or none), raw c, strip vertex count for `lbl_80347EF0`, bone map, index
  ranges.

**3.5 Memory [G].** Rigid: about 24 bytes a vertex on the GPU, plus about 6 bytes of indices, plus about 40 bytes on the
CPU. 30k-80k unique vertices in a scene would be 2-5 MB in all [M]. Meshes get a linear pool of their own (`SOAL_NM_LINEAR`
[G 4 MB], LRU), so they do not fight the texture cache. The frame's vertex buffer (VERTEX_BYTES, 8 MB) can shrink once
Ninja's vertices stop passing through it [M].

## 4. Per-frame work and hand-over
**4.1 Game thread, per model (host code).**
1. Cull test.
2. Lookup.
3. Vertex side effects from cooked values, and record the chunks and matrix in the tracker.
4. fn_8029C8A0, ported (same caches).
5. For each pass E20: run the program. MATERIAL and BLEND compute colours at draw time (they depend on the constant
   material flags). TEXTURE resolves texlist → NjTexRef → body and does fn_8029D0F4's GX calls. STRIP does:
   - the pass filter;
   - the GX calls of texgen, fn_8029D8B0, the TEV (fn_8029AA14, fn_80299BD8 or fn_8029A1C8) and fn_802A7D74;
   - `__GXBeginState()`, so dirty GX state (genMode: TEV stage and texgen counts, cull) reaches the ring before the draw,
     as port_ninja_strip_set does [V];
   - the NM_DRAW command;
   - `lbl_80347EF0 +=`.
6. At the end of the model, leave GX as fn_802A49F4 leaves it: GXSetCullMode(last), vertex descriptor (POS, NRM
   direct; TEX0 index16) and the formats of fmt 2/3. These are host GX calls; writes that change nothing are dropped by
   SOAL_GX_SAME.

**4.2 Ring commands.** Port-private opcodes; gfx_fifo.c already uses 0xF1-0xF5 [V], and GX itself never uses 0xF6-0xF8.
- `NM_DRAW 0xF6`: bones n (1-8), cull A, cull B, mesh id (u32), batch (u16), flags (u16), then n × 12 floats in host
  order: Ninja's matrix for each bone, by value. Size 12 + 48n bytes.
- `NM_FREE 0xF7`: mesh id.
- `NM_UV 0xF8`: mesh id, version, byte count, the new UV stream.
- Order with the GX draws around it is kept because everything goes through the one ring. Emission follows
  `port_gx_draw_open`'s rules: the typed path must be open with nothing pending in the byte pipe.
- While a display list is being recorded, the same bytes go through `port_wg_write` into the list (`record`). The list
  framing (GXCallDisplayList) passes them through.
- Matrices are sent by value, so a list replayed later in the frame still has the matrices of its recording, and no
  slot ids need managing. Kept frames (`keep`/`draw_late`) replay them unchanged.

**4.3 Drawing thread.**
- On NM_DRAW: flush the pending GX batch, `prepare_pica()` as for any draw, then `gpu_ok`.
- Bone k: position rows = XF_pos[current] × M_k; normal rows = XF_nrm[current] × M_k(3×3). Current is
  `default_matrix(0)`; the XF rows are as `matrix_slot` reads them. This matches the faithful composition: fn_8029C8A0's
  slot 3 in immediate mode, and whatever slot 3 holds when a list is replayed.
- Upload those rows to the existing m/n slots, set the `native` bool and the UV-scale uniform, bind mesh streams A and
  B, then C3D_DrawElements for each range with `set_cull`.
- Afterwards restore: `bind_window()`, the PicaVertex AttrInfo, `reset_palette()` (the m/n rows were overwritten), and
  `native` off.
- Meshes are uploaded to linear memory the first time they are used.
- CPU back end: used when `gpu_ok` is 0 (more than 6 lights, or alpha lit unlike colour) and on x86. It rebuilds, from
  the CPU copy and the matrices, the exact bytes fn_802A49F4 would have sent:
  - the slot values, with the faithful transform's arithmetic (fmadds on x86, port_ninja_* on the 3DS) in tree order;
  - the same strips;
  - a layout built directly, not taken from the registers;
  and runs them through gfx_draw.c. So x86 frames must stay byte-identical with the module on.

**4.4 What it must cost.**
- Heavy window, timers on: model 5.6, vertices 4.5, strips 8.5, material 4.3, texture-state 3.6 (26.5 in all); lists
  4.9, motion 1.5, game 13.2.
- Timers off: game thread 41.2 ms; the timers cost about 4.5 ms.
- Target: Ninja's model drawing ≤ 2.5 ms and lists ≤ 1 ms a retrace. That would put the game thread near 18 ms [G].
- 16.7 ms then also needs the rest of the game trimmed, and the drawing thread under 16.7 ms [M].
- With 300-500 models and 500-800 batches a retrace [G; census], that is about 1 µs per model and 2.5 µs per batch on the
  804 MHz ARM11. The ring carries about 60 bytes per rigid batch, against 80 KB of pipe a frame today.

## 5. Skinning
- A mesh vertex holds up to K = 4 influences (bone slot, raw weight, local position). The shader computes
  pos = Σ w_i (B[b_i]·p_i), the same sum Ninja builds in the slot over the tree walk.
- Normal: faithfully it is (1 + w)·N_last·n_last, or w·N·n for a lone store. Normalised, that is N_last·n_last. The mesh
  therefore stores the last term's local normal and bone, and puts that influence first.
  - A store with w = 0 gives a zero normal, which the shader keeps at zero (`min` with 1e18) [V]. It is marked.
- Uniforms: the PICA has 96 float vec4 uniforms [V C3D_FVUNIF_COUNT]. pica.v.pica uses 87 plus 2 constants, 89 in all:
  projection 4, final 4, m/n palette 48, lights 24, channel 7.
- Native drawing reuses the m/n palette for 8 bones, with separate normal rows, and adds one UV-scale row: 90 in use.
- When a batch's influences need more than 8 bones, the batch is cut sequentially at build time. A vertex with more than
  4 influences, or a group palette over 64, sends the model to the faithful path.
- Option, if cuts turn out frequent [M]: 16 bones whose normal rows come from the position rows. That is valid when
  XF_nrm ∝ XF_pos(3×3), which the drawing thread checks per draw; else it uses 8 bones.
- Rigid batches set K = 1 through an integer uniform, with a fixed weight via `C3D_FixedAttribSet`.
- Inputs: at most 9 attributes of the 12; the shader stays far under 512 instructions.
- Weights above 255 would need s16. The raw value already is one.

## 6. Material and lighting
- GX state stays the interface, so the pictures stay those of today's conversion: `environment()`, `set_blend`,
  `alpha_compare`, `set_cull` and the shader lighting of `set_transform`/`upload_lights` (gfx_pica.c [V]).
- The native module makes Ninja's own GX calls, ported to host code one for one:
  - fn_8029D010/set_blend, fn_8029D698, fn_8029D0F4 (with the game's LOD callback, still called);
  - fn_8029D8B0, fn_8029AA14, fn_80299BD8, fn_8029A1C8, fn_802A7D74, fn_8029C8A0, fn_80288C68.
- What it replaces: vertex descriptor, formats, GXSetArray, GXBegin and the vertices.
- Lighting: COLOR0 lit with the table's mask and functions; ALPHA0 unlit [V]. More than 6 lights goes to the CPU back end.
- UVs: the texgen is the identity from TEX0 [V]. The shader computes st = (u·s₀, 1 − v·s₁), with s = (1/256 or 1/1024) ×
  the PICA texture's scale for unit 0 (`units[0].scale`).
- Environment mapping happens only for 0x2A with `lbl_80347F7C`: a texgen from the normal through TEXMTX0. Those batches
  stay on the faithful path at first. Later, an in-shader texgen from B·n needs 2-3 rows, which fit among the 6 spare.
- Fog is not drawn by the PICA path today [V]; nothing changes there.
- The open "green tint" issue comes from that conversion and will look the same.

## 7. Consistency with the GX path
- **Game thread.** Every state change is a host GX call, so `__GXData`, the framer's known registers (SOAL_GX_SAME) and
  the drawing thread's registers agree by construction.
  - `__GXBeginState` before every NM_DRAW.
  - The end-of-model calls of §4.1 leave the vertex descriptor, formats and cull mode as the faithful path does. The TEX0
    array base is not restored: every reader sets its own.
  - Ninja's caches (`lbl_803457A8.*`, `lbl_80347F74/F70/F6C/F68`) are updated by the ported functions.
- **Slot buffer.** Native models do not write the slot buffer. If an old-path draw reads slots last written natively,
  the tracker "materialises" them first: it replays their writers' transforms with the saved matrices (host code), in
  order.
- **Faithful writes are noted.** Faithful transforms (port/guest/ninja_asm.c) and the two-point-lit drawer mark their
  ranges "real". A native group that would read such a range goes to the faithful path.
- **Drawing thread.** After an NM_DRAW it restores the PICA's own state (§4.3). The `gfx` registers are untouched, so the
  next GX draw needs nothing more.

## 8. What stays on the faithful path
Decided per model at build time and counted by reason:
- vertex types other than 0x29/0x2C (0x2A until step 6), and empty vlists;
- 0x2A with env;
- kept lists 4/5 until step 6;
- more than 4 influences, a palette over 64, or a contributor that went faithful or wrote "real" ranges;
- dynamic models: morphs (shape motion), deform.c, UV-scrolled until UV-dynamic meshes exist (step 6);
- any draw while the module is off (`SOAL_NINJA_NATIVE=0`).

Renderers other than fn_802873BC (fn_802A7680, fn_80287C14, fn_802890A4, fn_8028AB48, fn_802A6184, fn_802A1160) and the
game's two-point-lit drawer are out of scope; the census counts them.

## 9. Order of implementation
For each step: `remote.py measure 2510 3068 --shots 3080,3200` and `measure 4100 4700 --shots 4300,4400`, compared with
the current shots. Steps marked "x86 =" must give byte-identical x86 dumps: frames 600-3240 and 3300-4740 every 60, with
the CPU back end. Gains are game-thread time a retrace in the heavy window [G].

| # | Step | Expected gain | Check |
|---|------|---------------|-------|
| 0 | Census (`SOAL_NM_CENSUS=1`): models and batches a frame; chunk types/kinds; nuv; 4/5; no-vlist models; dependent vs rigid; influences; bones per batch; env; flags seen; draws while recording; unique vertices; verify-mode rewrites | 0 | same pictures |
| 1 | Program interpreter and the material/texture/cull functions in host code; vertices still faithful (port_ninja_strip_set) | −4 to −8 ms | x86 =, shots |
| 2 | Meshes for rigid self-contained models, immediate draws only; NM_DRAW; GPU path (K=1) and CPU back end; free/DVD/dirty hooks | −7 to −10 ms | x86 =, shots (float24 differences only) |
| 3 | NM_DRAW in recorded display lists | lists 4.9 → ~1, plus recorded models: −4 to −6 ms | x86 =, shots |
| 4 | Tracker for dependent models, weighted vertices, 8-bone cuts, materialisation | −2 to −5 ms (characters) | x86 =, shots of skinned characters |
| 5 | Skip GX calls a batch would repeat (a GX-write epoch since the module's last call); TLUT loads remembered | −0.5 to −1.5 ms | shots |
| 6 | Coverage: 0x2A, env texgen in the shader, kept lists 4/5, UV-dynamic meshes (NM_UV) | small, coverage | x86 =, shots |
| 7 | Cooking: a tool built from the same builder source reads the models from the user's own disc image and writes a cache outside the repository; runtime build stays the fallback | no steady gain; no build hitches | dumps |

Steps 2 to 6 convert models when they are first drawn. That is a temporary step; the intended end state is step 7. The
cooked data comes from the disc, so it is never committed.

## 10. Risks and open questions
- **Precision.** The PICA transforms in 24-bit floats where Ninja used 32-bit on the CPU. The current path already rounds
  view-space positions to 24 bits, so errors should be similar, but a large node translation can move z-fighting, cracks
  or decals [M by screenshot]. A fallback is to compose B·M on the CPU per batch, which is already done.
- **Unknown writers of model data** could leave stale meshes. Mitigations: the verify mode on long x86 runs, the free,
  DVD and ARAM hooks, and the fingerprint check.
- **Drawing thread cost per NM_DRAW**: AttrInfo/BufInfo switches and up to 48 uniform rows [M]. If it becomes the limit,
  cache PICA state blocks per material.
- **Uniforms are near the limit** (90 of 96). Picasso aliasing of m/n as one 48-row array needs checking.
- **Linear memory** is shared with the texture cache, and first-sight build hitches appear at scene loads (capped
  builds, then step 7).
- **The meaning of `*p & 0x18` after a texture chunk** is unknown; it is copied as-is.
- **Uncommon cases.** Whether a model ever reads slots written in another object draw, and whether the data has nuv ≠ 0
  or weights above 255, are unknown [M: census]. The design copies whatever happens.
- **Draw count.** The faithful path already makes about one GX draw per strip chunk. Bone cuts and run splits could add
  some draws [M].
- **Reaching 16.7 ms needs more than this design.** It also needs the game's other work (~13 ms "game", motion) trimmed,
  and the drawing thread measured once Ninja's vertex decoding leaves it.

### Critical files for implementation
- extern/ninja/src/ninja/ninja.c (draw_model, VtxChunksR1a, fn_80287610, material/TEV functions)
- extern/ninja/src/ninja/ninja_802A44F0.c and port/host/ninja_fast.c (strip semantics, cull handling, the ring draw path)
- port/host/gfx_fifo.c (ring commands, display-list recording and framing, keep/late frames)
- port/3ds/gfx_pica.c and port/3ds/pica.v.pica (palette, lighting uniforms, the native draw and its shader branch)
- src/game/graphics/draw_submission.c (passes, display-list recording) and port/guest/ninja_asm.c (faithful transforms)
