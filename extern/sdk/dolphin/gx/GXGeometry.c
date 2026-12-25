#include "dolphin/gx.h"

#include "dolphin/gx/GXPriv.h"

void __GXSetDirtyState(void) {
#define dState __GXData->dirtyState

  if (dState & 1) {
    __GXSetSUTexRegs();
  }
  if (dState & 2) {
    __GXUpdateBPMask();
  }
  if (dState & 4) {
    __GXSetGenMode();
  }
  if (dState & 8) {
    __GXSetVCD();
  }
  if (dState & 0x10) {
    __GXSetVAT();
  }
  if (dState & 0x18) {
    __GXCalculateVLim();
  }
#ifdef PORT_GX_HOST
  if (dState & 0x20) {
    __GXData->bpSentNot = 1; /* as __GXSetVCD would have (port_gx_vertex_kept) */
  }
#endif

  __GXData->dirtyState = 0;
}

#ifdef PORT_GX_HOST
/* The vertex descriptor and formats a caller would set again are already set (ninja_native.c's vertex format memo):
 * the next draw flushes as if the descriptor had been written again, so it sends no flush primitive either. */
void port_gx_vertex_kept(void) {
  __GXData->dirtyState |= 0x20;
}
#endif

#ifdef PORT_GX_HOST
#include "../../../../port/include/port_gx_state.h"

unsigned port_gx_region_registers(GXData *d, unsigned id, unsigned ci, PortGxRegister *out, unsigned n); /* GXTexture.c */
unsigned port_gx_tlut_registers(unsigned id, unsigned name, PortGxRegister *out, unsigned n);
int port_gx_default_regions(void); /* GXInit.c */

/* __SetSURegs (GXTexture.c) on the shadow `d`, its writes collected instead of sent. */
static unsigned port_su_regs(GXData *d, PortGxRegister *out, unsigned n, u32 tmap, u32 tcoord) {
  u32 field;

  field = GET_REG_FIELD(d->tImage0[tmap], 10, 0);
  SET_REG_FIELD(d->suTs0[tcoord], 16, 0, field);
  field = GET_REG_FIELD(d->tImage0[tmap], 10, 10);
  SET_REG_FIELD(d->suTs1[tcoord], 16, 0, field);
  field = GET_REG_FIELD(d->tMode0[tmap], 2, 0) == 1;
  SET_REG_FIELD(d->suTs0[tcoord], 1, 16, field);
  field = GET_REG_FIELD(d->tMode0[tmap], 2, 2) == 1;
  SET_REG_FIELD(d->suTs1[tcoord], 1, 16, field);
  out[n].unit = 0x61, out[n++].value = d->suTs0[tcoord];
  out[n].unit = 0x61, out[n++].value = d->suTs1[tcoord];
  d->bpSentNot = 0;
  return n;
}

/* __GXSetSUTexRegs (GXTexture.c), the same way. */
static unsigned port_su_tex_regs(GXData *d, PortGxRegister *out, unsigned n) {
  u32 nStages, nIndStages, i, map, tmap, coord;
  u32 *ptref;

  if (d->tcsManEnab == 0xFF) {
    return n;
  }
  nStages = GET_REG_FIELD(d->genMode, 4, 10) + 1;
  nIndStages = GET_REG_FIELD(d->genMode, 3, 16);
  for (i = 0; i < nIndStages; i++) {
    tmap = GET_REG_FIELD(d->iref, 3, 6 * i);
    coord = GET_REG_FIELD(d->iref, 3, 6 * i + 3);
    if (!(d->tcsManEnab & (1 << coord))) {
      n = port_su_regs(d, out, n, tmap, coord);
    }
  }
  for (i = 0; i < nStages; i++) {
    ptref = &d->tref[i / 2];
    map = d->texmapId[i];
    tmap = map & 0xFFFFFEFF;
    coord = (i & 1) ? GET_REG_FIELD(*ptref, 3, 15) : GET_REG_FIELD(*ptref, 3, 3);
    if (tmap != 0xFF && !(d->tcsManEnab & (1 << coord)) && (d->tevTcEnab & (1 << i))) {
      n = port_su_regs(d, out, n, tmap, coord);
    }
  }
  return n;
}

/* The writes of port_gx_state.h merged into the shadow `d` as the GX calls that would make them leave it; the
 * registers that results in, in the order written, in `out` (room for 2 * count + 40): then the coordinate scales
 * and genMode, as GXBegin's state would write them (a draw of host code's own may follow, without GXBegin); the other
 * dirty state (vertex descriptor, formats) waits for the next GXBegin as before. */
static unsigned port_gx_merge(GXData *d, const PortGxWrite *w, unsigned count, PortGxRegister *out) {
  unsigned n = 0, i;
  u32 *shadow;
  u32 dirty = 0, xf = 0;

  for (i = 0; i < count; i++, w++) {
    switch (w->kind) {
    case PORT_GX_BP:
      out[n].unit = 0x61, out[n++].value = (u32)w->reg << 24 | (w->value & 0xFFFFFF);
      continue;
    case PORT_GX_XF:
      out[n].unit = 0x10, out[n].address = (u16)(0x1000 + w->reg), out[n++].value = w->value;
      xf = 1;
      continue;
    case PORT_GX_TEVC:
      shadow = &d->tevc[w->reg];
      break;
    case PORT_GX_TEVA:
      shadow = &d->teva[w->reg];
      break;
    case PORT_GX_TREF:
      shadow = &d->tref[w->reg];
      dirty |= 1;
      break;
    case PORT_GX_CMODE0:
      shadow = &d->cmode0;
      break;
    case PORT_GX_PECTRL:
      shadow = &d->peCtrl;
      break;
    case PORT_GX_GENMODE:
      d->genMode = (d->genMode & ~w->mask) | (w->value & w->mask);
      dirty |= 4;
      continue;
    case PORT_GX_AMB:
      d->ambColor[w->reg] = w->value;
      out[n].unit = 0x10, out[n].address = (u16)(0x100A + w->reg), out[n++].value = w->value;
      xf = 1;
      continue;
    case PORT_GX_MAT:
      d->matColor[w->reg] = w->value;
      out[n].unit = 0x10, out[n].address = (u16)(0x100C + w->reg), out[n++].value = w->value;
      xf = 1;
      continue;
    case PORT_GX_MATIDXA:
      d->matIdxA = (d->matIdxA & ~w->mask) | (w->value & w->mask);
      out[n].unit = 0x08, out[n].cp = 0x30, out[n++].value = d->matIdxA;
      out[n].unit = 0x10, out[n].address = 0x1018, out[n++].value = d->matIdxA;
      xf = 1;
      continue;
    case PORT_GX_STAGE:
      d->texmapId[w->reg] = w->value;
      if (w->mask) {
        d->tevTcEnab |= 1 << w->reg;
      } else {
        d->tevTcEnab &= ~(1 << w->reg);
      }
      dirty |= 1;
      continue;
    case PORT_GX_TEXTURE:
      d->tImage0[w->reg] = w->value;
      d->tMode0[w->reg] = w->mask;
      dirty |= 1;
      continue;
    case PORT_GX_REGION:
      n = port_gx_region_registers(d, w->reg, w->value, out, n);
      continue;
    case PORT_GX_TLUT:
      n = port_gx_tlut_registers(w->reg, w->value, out, n);
      continue;
    default:
      continue;
    }
    *shadow = (*shadow & ~w->mask) | (w->value & w->mask);
    out[n].unit = 0x61, out[n++].value = *shadow;
  }
  dirty |= d->dirtyState & 5;
  if (dirty & 1) {
    n = port_su_tex_regs(d, out, n);
  }
  if (dirty & 4) {
    out[n].unit = 0x61, out[n++].value = d->genMode;
  }
  d->dirtyState &= ~5u;
  /* Whether a raster register was written after the last transform unit write (the flush primitive of the next
   * GXBegin): as if the transform unit's came last, as the faithful calls of a material leave it. */
  d->bpSentNot = xf ? 1 : n ? 0 : d->bpSentNot;
  return n;
}

int port_gx_apply(const PortGxWrite *w, unsigned count) {
  PortGxRegister out[2 * 64 + 40];

  int live = port_gx_registers_ready();

  if (count > 64 || !(live || port_gx_recording()) || !port_gx_default_regions()) {
    return 0;
  }
  GX_MATERIAL_WRITE();
  if (live) {
    port_gx_registers(out, port_gx_merge(__GXData, w, count, out));
  } else {
    port_gx_registers_list(out, port_gx_merge(__GXData, w, count, out));
  }
  return 1;
}

int port_gx_apply_any(const PortGxWrite *w, unsigned count) {
  PortGxRegister out[2 * 64 + 40];

  if (port_gx_apply(w, count)) {
    return 1;
  }
  if (count > 64 || !port_gx_default_regions()) {
    return 0;
  }
  GX_MATERIAL_WRITE();
  port_gx_registers_list(out, port_gx_merge(__GXData, w, count, out)); /* through port_wg_write when no list */
  return 1;
}

/* For the walk's material memo (port/host/nm_state.c): writes the caller applied last are not applied again, nothing
 * having written their registers since; the shadow is left as port_gx_apply would leave it, the flush primitive's
 * flag `sent` (bpSentNot after that last apply). 0 when state is dirty (the coordinate scales or genMode would be
 * written): then the caller applies them. */
int port_gx_kept(int sent) {
  if (__GXData->dirtyState & 5) {
    return 0;
  }
  __GXData->bpSentNot = (u16)sent;
  return 1;
}

int port_gx_bp_sent(void) {
  return __GXData->bpSentNot;
}

void port_gx_raster_written(void) {
  __GXData->bpSentNot = 0;
}

/* nm_state.c, port_gx_native_sync: the flag as it was before the walk's kept state was given to the library. */
void port_gx_bp_sent_set(int sent) {
  __GXData->bpSentNot = (u16)sent;
}

/* Whether the triangles of a draw may come in any order with the blending, depth test and material set last, for Ninja's
 * strips (ninja_fast.c port_ninja_strip_groups; `kind` is port_ninja_strips.h's: 0 without a texture, 1 with one, 2 with a
 * colour a vertex too). Ninja draws nearly everything with blending by alpha, opaque models too, so the blending alone does
 * not tell. Any order will do for light added to the picture with no depth written; where the depth test keeps the nearest,
 * for a model that is not blended, or whose material's alpha is full; and for the shine laid over a model, of which only
 * what lies on that model's surface passes the test. A model seen through itself needs its own order, and its shine then
 * the same one: with one of them joined otherwise than the other, the PICA rounded the depths of the same triangles
 * differently (seen on the console alone, only with indexed draws), and the shine had holes while its model faded in. */
int port_gx_any_order(u32 kind) {
  static int below = 1; /* the answer for the last strips that wrote their depth: what a shine lies on */
  const u32 blend = __GXData->cmode0, depth = __GXData->zmode;
  const u32 from = blend >> 8 & 7, to = blend >> 5 & 7, test = depth >> 1 & 7;
  const int written = (depth & 0x11) == 0x11;

  if (blend & 2 && !(blend & 1)) { /* a logic operation */
    return 0;
  }
  if (blend & 1 && !written && to == GX_BL_ONE && from != GX_BL_DSTCLR && from != GX_BL_INVDSTCLR &&
      from != GX_BL_DSTALPHA && from != GX_BL_INVDSTALPHA) {
    return 1;
  }
  if (!(depth & 1) || (test != GX_LESS && test != GX_LEQUAL)) {
    return 0;
  }
  if (kind == 0) {
    return below;
  }
  if (!written) {
    return 0;
  }
  below = !(blend & 1) || (kind == 1 && (__GXData->matColor[0] & 0xFF) == 0xFF);
  return below;
}

/* A blend or cull write (PORT_GX_CMODE0, PORT_GX_GENMODE) that leaves the shadow as it is, no state dirty: the
 * caller, knowing the registers hold the shadow's values (no display list since it last applied one), need not
 * apply it. The shadow is left as port_gx_apply would leave it (a raster register written last). */
int port_gx_kept_write(const PortGxWrite *w) {
  GXData *d = __GXData;
  u32 *shadow;

  if (d->dirtyState & 5) {
    return 0;
  }
  switch (w->kind) {
  case PORT_GX_CMODE0:
    shadow = &d->cmode0;
    break;
  case PORT_GX_GENMODE:
    shadow = &d->genMode;
    break;
  default:
    return 0;
  }
  if (((*shadow & ~w->mask) | (w->value & w->mask)) != *shadow) {
    return 0;
  }
  d->bpSentNot = 0;
  return 1;
}

/* For the check of host code's writes (port_gx_state.h). */
unsigned port_gx_shadow_bytes(void) {
  return sizeof(GXData);
}

void port_gx_shadow_save(void *to) {
  __builtin_memcpy(to, __GXData, sizeof(GXData));
}

unsigned port_gx_simulate(const PortGxWrite *w, unsigned count, const void *before, PortGxRegister *out,
                          unsigned *differ) {
  static GXData d;
  unsigned n, i, bad = 0;

  if (count > 64) {
    *differ = 0;
    return 0;
  }
  __builtin_memcpy(&d, before, sizeof d);
  n = port_gx_merge(&d, w, count, out);
  for (i = 0; i < 16; i++) {
    bad |= (d.tevc[i] != __GXData->tevc[i]) ? PORT_GX_DIFFER_TEVC : 0;
    bad |= (d.teva[i] != __GXData->teva[i]) ? PORT_GX_DIFFER_TEVA : 0;
    bad |= (d.texmapId[i] != __GXData->texmapId[i]) ? PORT_GX_DIFFER_TEXMAP : 0;
  }
  for (i = 0; i < 8; i++) {
    bad |= (d.tref[i] != __GXData->tref[i]) ? PORT_GX_DIFFER_TREF : 0;
    bad |= (d.tImage0[i] != __GXData->tImage0[i]) ? PORT_GX_DIFFER_IMAGE : 0;
    bad |= (d.tMode0[i] != __GXData->tMode0[i]) ? PORT_GX_DIFFER_MODE : 0;
  }
  for (i = 0; i < 2; i++) {
    bad |= (d.ambColor[i] != __GXData->ambColor[i]) ? PORT_GX_DIFFER_AMB : 0;
    bad |= (d.matColor[i] != __GXData->matColor[i]) ? PORT_GX_DIFFER_MAT : 0;
  }
  bad |= (d.cmode0 != __GXData->cmode0) ? PORT_GX_DIFFER_CMODE0 : 0;
  bad |= (d.peCtrl != __GXData->peCtrl) ? PORT_GX_DIFFER_PECTRL : 0;
  bad |= (d.genMode != __GXData->genMode) ? PORT_GX_DIFFER_GENMODE : 0;
  bad |= (d.matIdxA != __GXData->matIdxA) ? PORT_GX_DIFFER_MATIDX : 0;
  bad |= (d.tevTcEnab != __GXData->tevTcEnab) ? PORT_GX_DIFFER_TCENAB : 0;
  bad |= (d.nextTexRgn != __GXData->nextTexRgn || d.nextTexRgnCI != __GXData->nextTexRgnCI) ? PORT_GX_DIFFER_REGION : 0;
  *differ = bad;
  return n;
}
#endif

#ifdef PORT_GUEST
/* Draws begun and flush primitives sent, for a census (ninja_native.c, SOAL_NJ_CENSUS=2). */
unsigned int port_gx_begin_count, port_gx_flush_count;
#define GX_COUNT_BEGIN() (port_gx_begin_count++)
#else
#define GX_COUNT_BEGIN()
#endif

void GXBegin(GXPrimitive type, GXVtxFmt vtxfmt, u16 nverts) {

  GX_SOUND_POLL();
  GX_COUNT_BEGIN();
  GX_NATIVE_SYNC();
  if (__GXData->dirtyState != 0) {
    __GXSetDirtyState();
  }

  if (*(u32 *)&__GXData->vNumNot == 0) { // checks both vNum and bpSentNot
    __GXSendFlushPrim();
  }
  GX_WRITE_U8(vtxfmt | type);
  GX_WRITE_U16(nverts);
}

#ifdef PORT_GUEST
/* GXBegin without its command: for a draw that host code then writes whole (port/host/ninja_fast.c). Without the flush
 * primitive either, eight vertices of zeros that the console's transform unit needs after a raster register's write: it
 * draws nothing, and the many of a set of strips drawn by runs (some 200 bytes each) overran the buffer that a frame's
 * display lists share, which the console's own fill by 1.45 of its 1.5 MB in Ramirez's Tempest Dance. */
void __GXBeginState(void) {

  GX_COUNT_BEGIN();
  GX_NATIVE_SYNC();
  if (__GXData->dirtyState != 0) {
    __GXSetDirtyState();
  }

  if (*(u32 *)&__GXData->vNumNot == 0) {
    __GXData->bpSentNot = 1; /* as after it */
  }
}
#endif

void __GXSendFlushPrim(void) {
  u32 i;
#ifdef PORT_GUEST
  port_gx_flush_count++;
#endif
  u32 numD = __GXData->vNum * __GXData->vLim;

  GX_WRITE_U8(0x98);
  GX_WRITE_U16(__GXData->vNum);
  for (i = 0; i < numD; i += 4) {
    GX_WRITE_U32(0);
  }
  __GXData->bpSentNot = 1;
}

void GXSetLineWidth(u8 width, GXTexOffset texOffsets) {

  SET_REG_FIELD(__GXData->lpSize, 8, 0, width);
  SET_REG_FIELD(__GXData->lpSize, 3, 16, texOffsets);
  GX_WRITE_RAS_REG(__GXData->lpSize);
  __GXData->bpSentNot = 0;
}

void GXSetPointSize(u8 pointSize, GXTexOffset texOffsets) {

  SET_REG_FIELD(__GXData->lpSize, 8, 8, pointSize);
  SET_REG_FIELD(__GXData->lpSize, 3, 19, texOffsets);
  GX_WRITE_RAS_REG(__GXData->lpSize);
  __GXData->bpSentNot = 0;
}

void GXEnableTexOffsets(GXTexCoordID coord, u8 line_enable, u8 point_enable) {

  GX_NATIVE_SYNC();
  SET_REG_FIELD(__GXData->suTs0[coord], 1, 18, line_enable);
  SET_REG_FIELD(__GXData->suTs0[coord], 1, 19, point_enable);
  GX_WRITE_RAS_REG(__GXData->suTs0[coord]);
  __GXData->bpSentNot = 0;
}

void GXSetCullMode(GXCullMode mode) {
  GXCullMode hwMode;

  GX_NATIVE_SYNC();
  switch (mode) {
  case GX_CULL_FRONT:
    hwMode = GX_CULL_BACK;
    break;
  case GX_CULL_BACK:
    hwMode = GX_CULL_FRONT;
    break;
  default:
    hwMode = mode;
    break;
  }

  SET_REG_FIELD(__GXData->genMode, 2, 14, hwMode);
  __GXData->dirtyState |= 4;
}

void GXSetCoPlanar(GXBool enable) {
  u32 reg;

  GX_NATIVE_SYNC();
  SET_REG_FIELD(__GXData->genMode, 1, 19, enable);
  reg = 0xFE080000;
  GX_WRITE_RAS_REG(reg);
  GX_WRITE_RAS_REG(__GXData->genMode);
}

void __GXSetGenMode(void) {
  GX_WRITE_RAS_REG(__GXData->genMode);
  __GXData->bpSentNot = 0;
}
