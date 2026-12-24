/* The graphics command stream: parsing, the registers, frame buffer copies and frame dumps. Host code.
 *
 * Bytes arrive from the game through the write-gather pipe (becc_rt.c) and are executed as soon as a
 * command is complete, so data a command points to (vertex arrays, textures, display lists) is read
 * while the game still has it in place. With SOAL_GX_THREAD another thread executes them ("The drawing
 * thread" below). */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gfx.h"
#include "ninja_native.h"
#include "port_gx_state.h"

Gfx gfx;

static uint8_t pipe_bytes[1 << 22];
static uint32_t pipe_start, pipe_count, pipe_need = 1;
static uint16_t draw_sync_token;
static uint32_t unknown_commands;
static uint8_t history[32]; /* the last bytes received, for the report of a command that makes no sense */
static unsigned history_at;

/* Set on the drawing thread of SOAL_GX_THREAD ("the drawing thread" below), which gets draws with their
 * indexed data and palettes with their bytes already collected (KEPT_REFERENCES, KEPT_TLUT), display
 * lists and matrix loads from arrays already spelled out. */
static _Thread_local int on_drawing_thread;
/* The retrace at which the game made the display copy the drawing thread is at: with SOAL_GX_AHEAD the
 * game's own count (port_frame) may be a frame further on. */
static uint32_t drawn_frame;
#define FRAME_NUMBER (on_drawing_thread ? drawn_frame : port_frame)

/* For the drawing thread's screenshots (gfx_pica.c): the retrace at which the game made the frame being drawn. */
uint32_t gfx_frame_made_at(void)
{
    return FRAME_NUMBER;
}

/* -- frame dumps ------------------------------------------------------------------------------------ */

/* SOAL_DUMP names a folder for PNG files, one for every SOAL_DUMP_EVERY-th finished frame from
 * retrace SOAL_DUMP_FROM on. SOAL_VIDEO names a file that gets the picture on the screen at every
 * second retrace from SOAL_VIDEO_FROM on, as raw 640x480 RGB: a 29.97 Hz video stream that runs
 * with the sound file (sound.c). */
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

static const char *dump_directory, *video_path;
static long dump_every, dump_from, video_from;
static uint32_t display_copies, texture_copies;
static uint8_t screen[SCREEN_WIDTH * SCREEN_HEIGHT * 3]; /* the last finished frame */
static FILE *video;

static void read_dump_settings(void)
{
    static int done;

    if (done) return;
    done = 1;
    dump_directory = port_setting("SOAL_DUMP", NULL);
    dump_every = port_setting_number("SOAL_DUMP_EVERY", 30);
    dump_from = port_setting_number("SOAL_DUMP_FROM", 0);
    video_path = port_setting("SOAL_VIDEO", NULL);
    video_from = port_setting_number("SOAL_VIDEO_FROM", 0);
    if (dump_every < 1) dump_every = 1;
}

/* Will the frame that the next display copy shows be looked at? Frames nobody looks at are not
 * drawn (SOAL_RENDER=1 draws them all, for effects that read every earlier frame back; a single
 * capture of the screen is seen to below, "frames that are not drawn"). */
static int next_frame_wanted(void)
{
    read_dump_settings();
    if (port_setting_number("SOAL_RENDER", 0)) return 1;
    if (port_live_open() && !port_fast) {
#ifndef __3DS__
        if (!dump_directory && !video_path) return !port_live_behind();
#endif
        return 1;
    }
    if (video_path && (long)FRAME_NUMBER + 4 >= video_from) return 1;
    return dump_directory && (long)FRAME_NUMBER + 4 >= dump_from && display_copies % (uint32_t)dump_every == 0;
}

static void show_frame(int left, int top, int width, int height)
{
    char path[600];
    int x, y;

    int dumping;

    read_dump_settings();
    if (gfx.skip_drawing) return;
    dumping = dump_directory && (long)FRAME_NUMBER >= dump_from && display_copies % (uint32_t)dump_every == 0;
    if (gfx.gl && !dumping && !video_path) return; /* the graphics card shows its own picture: nobody reads this */
    memset(screen, 0, sizeof screen);
    for (y = 0; y < height && y < SCREEN_HEIGHT && top + y < EFB_HEIGHT; y++) {
        for (x = 0; x < width && x < SCREEN_WIDTH && left + x < EFB_WIDTH; x++) {
            uint32_t pixel = gfx.color[(top + y) * EFB_WIDTH + left + x];
            uint8_t *out = screen + (y * SCREEN_WIDTH + x) * 3;
            out[0] = (uint8_t)pixel;
            out[1] = (uint8_t)(pixel >> 8);
            out[2] = (uint8_t)(pixel >> 16);
        }
    }
    if (!dump_directory || (long)FRAME_NUMBER < dump_from || display_copies % (uint32_t)dump_every != 0) return;
    snprintf(path, sizeof path, "%s/frame-%06u.png", dump_directory, FRAME_NUMBER);
    if (!port_write_png(path, screen, SCREEN_WIDTH, height < SCREEN_HEIGHT ? height : SCREEN_HEIGHT)) {
        port_log("cannot write %s", path);
    }
    if (port_trace("textures")) gfx_dump_textures(dump_directory);
}

/* Called at every retrace (vi.c). */
void port_video_frame(void)
{
    port_live_frame(screen);
    read_dump_settings();
    if (!video_path || (long)port_frame < video_from || (port_frame & 1)) return;
    if (!video) {
        video = fopen(video_path, "wb");
        if (!video) {
            port_log("cannot write %s", video_path);
            video_path = NULL;
            return;
        }
    }
    fwrite(screen, 1, sizeof screen, video);
}

/* -- registers -------------------------------------------------------------------------------------- */

/* GXAttr.c: GXSetVtxDesc, GXSetVtxAttrFmt, GXSetArray; GXTransform.c: __GXSetMatrixIndex. */
static void cp_write(unsigned reg, uint32_t value)
{
    if (gfx_native_swapped && (reg & 0xF0) == 0x30) gfx_native_restore();
    switch (reg & 0xF0) {
    case 0x30: gfx.matrix_index_a = value; break;
    case 0x40: gfx.matrix_index_b = value; break;
    case 0x50: gfx.vcd_lo = value; break;
    case 0x60: gfx.vcd_hi = value; break;
    case 0x70: gfx.vat_a[reg & 7] = value; break;
    case 0x80: gfx.vat_b[reg & 7] = value; break;
    case 0x90: gfx.vat_c[reg & 7] = value; break;
    case 0xA0: gfx.array_base[reg & 15] = value; break;
    case 0xB0: gfx.array_stride[reg & 15] = value & 0xFF; break;
    default: break;
    }
}

static void xf_write(unsigned address, uint32_t value)
{
    if (address < 0x800) {
        if (gfx.xf_memory[address] != value) { /* for a back end that keeps it on the graphics card (gfx.h) */
            if (!gfx.xf_written) gfx.xf_clock++, gfx.xf_written = 1;
            gfx.xf_row_stamp[address >> 2] = gfx.xf_clock;
#ifdef __3DS__
            if (address >= 0x600 && address < 0x680) gfx.xf_light_stamp = gfx.xf_clock;
#endif
        }
        gfx.xf_memory[address] = value;
    } else if (address >= 0x1000 && address < 0x1080) {
        if (gfx_native_swapped && gfx_native_xf[address - 0x1000]) gfx_native_restore();
        /* The game sets most registers again before every draw; only a new value changes anything. */
        if (gfx.xf_register[address - 0x1000] != value) gfx.state_changed = 1;
        gfx.xf_register[address - 0x1000] = value;
    }
}

/* words[0..count) = value, eight at a time (a 32-bit ARM stores them with one instruction) */
static void fill_words(uint32_t *words, uint32_t value, int count)
{
    while (count >= 8) {
        words[0] = value, words[1] = value, words[2] = value, words[3] = value;
        words[4] = value, words[5] = value, words[6] = value, words[7] = value;
        words += 8, count -= 8;
    }
    while (count-- > 0) *words++ = value;
}

static void clear_frame_buffer(int left, int top, int width, int height)
{
    /* GXFrameBuf.c, GXSetCopyClear: 0x4F holds alpha and red, 0x50 green and blue, 0x51 depth. */
    uint32_t color = GFX_RGBA(gfx.bp[0x4F] & 0xFF, gfx.bp[0x50] >> 8 & 0xFF, gfx.bp[0x50] & 0xFF,
                              gfx.bp[0x4F] >> 8 & 0xFF);
    uint32_t depth = gfx.bp[0x51] & 0xFFFFFF, keep = 0;
    int x, y, right = left + width < EFB_WIDTH ? left + width : EFB_WIDTH;
    int depth_update = (gfx.bp[0x40] & 1 << 4) != 0;

    if (gfx.gl) {
        gfx_gl_clear(left, top, width, height);
        return;
    }
    if (!(gfx.bp[0x41] & 1 << 3)) keep |= 0x00FFFFFF; /* colour update off */
    if (!(gfx.bp[0x41] & 1 << 4)) keep |= 0xFF000000; /* alpha update off */
    for (y = top; y < top + height && y < EFB_HEIGHT; y++) {
        uint32_t *colors = &gfx.color[y * EFB_WIDTH], *depths = &gfx.depth[y * EFB_WIDTH];
        if (!keep) {
            fill_words(colors + left, color, right - left);
        } else if (keep != 0xFFFFFFFFu) {
            for (x = left; x < right; x++) colors[x] = (colors[x] & keep) | (color & ~keep);
        }
        if (depth_update) fill_words(depths + left, depth, right - left);
    }
}

/* -- frames that are not drawn ---------------------------------------------------------------------- */

/* A frame nobody looks at only keeps the registers up to date (gfx.skip_drawing). One thing such a
 * frame can leave behind is then missing: a copy of the frame buffer in a texture that later frames
 * draw with, like the screen that the change to a battle breaks into pieces (graphics/texture_cache.c,
 * fn_80226D14). So the commands of a frame that is not drawn are kept, with the registers as they were
 * when it began; when the frame copies to a texture that none of the frames just before it copied to,
 * it is drawn after all: the registers go back, the kept commands run again with drawing on, and the
 * rest of the frame is drawn as it comes. Copies made in every frame (an effect within the frame; the
 * game alternates between two pairs of buffers for one) do not start this; they are skipped with
 * their frame.
 *
 * The commands are kept as they were executed: a display list as its contents, a matrix load from an
 * array as its values, and a draw with the data it reads by index before it (KEPT_REFERENCES, a
 * command of this file's own), since the game reuses that memory within a frame. Textures and
 * palettes are read when the frame is drawn, late. */
#define KEPT_REFERENCES 0xF1 /* then the size in 4 bytes, then the data for the draw that follows */
#ifdef __3DS__
#define GX_THREAD_DEFAULT 1 /* SOAL_GX_THREAD ("the drawing thread" below) */
#define GX_DIRECT_DEFAULT 1 /* SOAL_GX_DIRECT ("the typed way" below) */
#else
#define GX_THREAD_DEFAULT 0
#define GX_DIRECT_DEFAULT 0
#endif
#define KEPT_TLUT 0xF2       /* then the size in 4 bytes, a GXLoadTlut's register write, the palette's bytes */
#define FRAME_STAMP 0xF4     /* then the retrace of the display copy that follows, 4 bytes (the drawing thread's) */
#define LIST_MARK 0xF5       /* then 1: the commands that follow come from a display list; 0: no more (the drawing thread's) */
#define HUD_ANCHOR 0xFB      /* then a signed byte: where the flat draws that follow go (port_hud_anchor), in the ring only */
#define REGISTER_BYTES offsetof(Gfx, color)
#define COPY_TARGETS 32
#define COPY_FRAMES 4 /* a destination used this many frames ago or less is an effect of every frame */

static uint8_t *kept, *frame_start;
static uint32_t kept_count, kept_room;
static int drawing_late;
static struct { uint32_t address, frame; } copy_target[COPY_TARGETS]; /* destinations, and when last */

static uint32_t command(const uint8_t *p, uint32_t available, uint32_t *need);

static const uint8_t *tlut_given; /* a palette's bytes, from KEPT_TLUT */

static int keeping = -1; /* SOAL_LATE=0: keep nothing, never draw a frame late (a measurement) */

static void keep(const uint8_t *bytes, uint32_t count)
{
    if (!gfx.skip_drawing || drawing_late || !keeping) return;
    if (kept_count + count > kept_room) {
        kept_room = (kept_count + count) * 2 + 0x10000;
        kept = realloc(kept, kept_room);
        if (!kept) port_fatal("GX: no memory for the commands of a frame");
    }
    memcpy(kept + kept_count, bytes, count);
    kept_count += count;
}

static void frame_begins(void)
{
    kept_count = 0;
    if (keeping < 0) keeping = port_setting_number("SOAL_LATE", 1) != 0;
    if (!gfx.skip_drawing || !keeping) return;
    if (!frame_start) frame_start = malloc(REGISTER_BYTES);
    if (!frame_start) port_fatal("GX: no memory for the registers of a frame");
    memcpy(frame_start, &gfx, REGISTER_BYTES);
}

/* Returns whether one of the last frames copied to the same place, and notes this copy. Frames are
 * counted by their display copies; the count starts at 1 so that an empty entry is an old one. */
static int copied_lately(uint32_t address)
{
    uint32_t now = display_copies + 1;
    unsigned i, oldest = 0;

    for (i = 0; i < COPY_TARGETS; i++) {
        if (copy_target[i].address == address && copy_target[i].frame) {
            int lately = now - copy_target[i].frame <= COPY_FRAMES;
            copy_target[i].frame = now;
            return lately;
        }
        if (copy_target[i].frame < copy_target[oldest].frame) oldest = i;
    }
    copy_target[oldest].address = address;
    copy_target[oldest].frame = now;
    return 0;
}

static void draw_late(void)
{
    uint32_t at = 0, need = 0;

    memcpy(&gfx, frame_start, REGISTER_BYTES);
    gfx.xf_floor = ++gfx.xf_clock; /* the transform unit's memory went back */
    gfx.xf_written = 1;
    gfx.skip_drawing = 0;
    gfx.state_changed = 1;
    gfx.draws = gfx.triangles = texture_copies = 0;
    drawing_late = 1;
    while (at < kept_count) {
        uint32_t used = command(kept + at, kept_count - at, &need);
        if (!used) break;
        at += used;
    }
    drawing_late = 0;
    gfx.state_changed = 1;
    if (port_trace("gx")) {
        port_log("GX: frame %u is drawn after all, for a copy to a texture: %u bytes of commands, %u draws",
                 FRAME_NUMBER, kept_count, gfx.draws);
    }
    kept_count = 0;
}

/* GXFrameBuf.c: GXCopyDisp and GXCopyTex end in register 0x52. */
static void frame_buffer_copy(uint32_t control)
{
    int left = (int)(gfx.bp[0x49] & 0x3FF), top = (int)(gfx.bp[0x49] >> 10 & 0x3FF);
    int width = (int)(gfx.bp[0x4A] & 0x3FF) + 1, height = (int)(gfx.bp[0x4A] >> 10 & 0x3FF) + 1;

    read_dump_settings();
    if (control & 1 << 14) { /* to the display buffer: a frame is finished */
        if (gfx.gl) {
            if (dump_directory || video_path) gfx_gl_read(left, top, width, height, 0);
            gfx_gl_present(left, top, width, height);
        }
        show_frame(left, top, width, height);
        if (port_trace("gx")) {
            port_log("GX: frame %u: display copy %u, %u draws, %u triangles, %u copies to textures%s", FRAME_NUMBER,
                     display_copies, gfx.draws, gfx.triangles, texture_copies, gfx.skip_drawing ? " (not drawn)" : "");
        }
        display_copies++;
        gfx.draws = gfx.triangles = texture_copies = 0;
        gfx_anchor = 0; /* an anchor's end that did not reach the ring ends with its frame */
    } else if (!copied_lately(gfx.bp[0x4B] << 5) && gfx.skip_drawing && keeping) {
        /* A capture in a frame that is not being drawn: draw the frame, then make the copy. The
         * registers the copy reads were written by commands that have just run again. */
        draw_late();
        gfx.bp[0x52] = control;
        gfx.bp_mask = 0xFFFFFF;
    }
    if (!(control & 1 << 14) && !gfx.skip_drawing) {
        unsigned format = (control >> 4 & 7) | (control >> 3 & 1) << 3;
        if (gfx.gl) gfx_gl_read(left, top, width, height, (gfx.bp[0x43] & 7) == 3);
        texture_copies++;
        if (port_trace("gx")) {
            port_log("GX: frame %u: copy to texture at %08X: from %d,%d %dx%d, format %X, row of %u bytes, control %06X",
                     FRAME_NUMBER, gfx.bp[0x4B] << 5, left, top, width, height, format, (gfx.bp[0x4D] & 0x3FF) * 32,
                     control & 0xFFFFFF);
        }
        /* GXSetTexCopyDst: register 0x4D holds the 32-byte units of a row of the destination's tiles. */
        port_time_push(PORT_TIME_TEXTURE);
        gfx_copy_to_texture(gfx.bp[0x4B] << 5, left, top, width, height, format, control >> 15 & 1,
                            control >> 9 & 1, (gfx.bp[0x43] & 7) == 3, (gfx.bp[0x4D] & 0x3FF) * 32);
#ifdef __3DS__
        /* nothing draws into gfx.color there: the GPU copies its own frame, and draws sample that copy */
        if (gfx.gl) gfx_gl_copy(gfx.bp[0x4B] << 5, left, top, width, height, format, control >> 15 & 1, control >> 9 & 1,
                                (gfx.bp[0x43] & 7) == 3);
#endif
        port_time_pop();
    }
    if (control & 1 << 11) clear_frame_buffer(left, top, width, height);
    if (control & 1 << 14) {
        gfx.skip_drawing = !next_frame_wanted();
        frame_begins();
    }
    gfx.copies++;
    /* Textures are compared with their source again only when the copy may have written over one: not
     * after every display copy, which made every texture be summed again every frame. Register 0x4D
     * holds the bytes of a row (of lines, or of tiles) in 32-byte units; twice the lines, and eight more,
     * cover a display copy's vertical scaling. */
    if (gfx_texture_overlaps(gfx.bp[0x4B] << 5, (gfx.bp[0x4D] & 0x3FF) * 32 * (uint32_t)(2 * height + 8))) {
        gfx.texture_epoch++;
    }
}

static void bp_write(uint32_t command)
{
    unsigned reg = command >> 24;
    uint32_t value = command & 0xFFFFFF;

    if (reg == 0xFE) { /* the mask for the next write only */
        gfx.bp_mask = value;
        return;
    }
    if (gfx_native_swapped && gfx_native_bp[reg]) gfx_native_restore();
    value = (gfx.bp[reg] & ~gfx.bp_mask) | (value & gfx.bp_mask);
    gfx.bp_mask = 0xFFFFFF;
    if (gfx.bp[reg] != value) {
        gfx.state_changed = 1;
#ifdef __3DS__
        gfx.bp_clock++;
#endif
    }
    gfx.bp[reg] = value;
    if ((reg == 0x40 || reg == 0x41 || reg == 0xF3) && !gfx.skip_drawing && port_trace("state")) {
        /* Who sets the depth mode, the blend mode or the alpha compare (tools/build/callers.py names them). */
        port_log("GX: register %02X = %06X", reg, value);
        port_sys_backtrace();
    }
    switch (reg) {
    case 0x47: /* GXMisc.c, GXSetDrawSync: the token, then the token with its interrupt */
    case 0x48:
        draw_sync_token = (uint16_t)value;
        break;
    case 0x52:
        frame_buffer_copy(value);
        break;
    case 0x66: /* GXTexture.c, GXInvalidateTexAll: the game has changed texture data */
        gfx.texture_epoch++;
        break;
    case 0x65: { /* GXTexture.c, GXLoadTlut: copy a palette into texture memory */
        uint32_t offset = (value & 0x3FF) << 9, bytes = (value >> 10 & 0x7FF) << 5;
        const uint8_t *source;
        if (offset + bytes > GFX_TLUT_BYTES) bytes = GFX_TLUT_BYTES - offset;
        source = tlut_given ? tlut_given : gfx_ram(gfx.bp[0x64] << 5, bytes);
        if (source) memcpy(gfx.tlut + offset, source, bytes);
        break;
    }
    default:
        if (reg >= 0xE0 && reg <= 0xE7) { /* GXTev.c, GXSetTevColor and GXSetTevKColor */
            int index = (int)(reg - 0xE0) >> 1, konst = (int)(value >> 23 & 1);
            int low = (int)(value & 0x7FF), high = (int)(value >> 12 & 0x7FF);
            int (*target)[4] = konst ? gfx.tev_konst : gfx.tev_register;
            if (konst) {
                low &= 0xFF;
                high &= 0xFF;
            } else { /* signed 11 bits */
                low = (low ^ 0x400) - 0x400;
                high = (high ^ 0x400) - 0x400;
            }
            /* The same register number holds a colour register and a konstant in turn, so its last
             * value does not tell whether either changed: compare with what is kept. */
            if (target[index][reg & 1 ? 2 : 0] != low || target[index][reg & 1 ? 1 : 3] != high) gfx.state_changed = 1;
            if (reg & 1) { /* blue and green */
                target[index][2] = low;
                target[index][1] = high;
            } else { /* red and alpha */
                target[index][0] = low;
                target[index][3] = high;
            }
        }
        break;
    }
}

/* -- commands --------------------------------------------------------------------------------------- */

static void run_list(uint32_t address, uint32_t size);

/* The pipe's k-th last byte (k from 1 to 32): still in pipe_bytes, or in the history of those dropped
 * from it, for the report of a command that is not known. */
static uint8_t received(uint32_t k)
{
    return k <= pipe_count ? pipe_bytes[pipe_count - k] : history[(history_at - (k - pipe_count)) & 31];
}

/* Execute the command at `p` if all of it is there. Returns the bytes used, or 0 with *need set to
 * the bytes the command takes. */
static uint32_t command(const uint8_t *p, uint32_t available, uint32_t *need)
{
    unsigned opcode = p[0];
    uint32_t size, i;

    if (opcode >= 0x80 && opcode < 0xC0) { /* draw: vertex count, then the vertices */
        if (available < 3) return *need = 3, 0;
        size = 3 + (uint32_t)be16(p + 1) * gfx_vertex_size(opcode & 7);
        if (available < size) return *need = size, 0;
        if (gfx.skip_drawing && !drawing_late && keeping && !on_drawing_thread) {
            uint32_t bytes;
            const uint8_t *data = gfx_draw_references(opcode & 7, be16(p + 1), p + 3, &bytes);
            if (data) {
                uint8_t head[5] = {KEPT_REFERENCES, (uint8_t)(bytes >> 24), (uint8_t)(bytes >> 16), (uint8_t)(bytes >> 8),
                                   (uint8_t)bytes};
                keep(head, 5);
                keep(data, bytes);
            }
        }
        port_time_push(gfx.in_list ? PORT_TIME_DRAW_LIST : PORT_TIME_DRAW);
        gfx_draw(opcode >> 3 & 7, opcode & 7, be16(p + 1), p + 3);
        port_time_pop();
        if (on_drawing_thread) gfx_draw_with(NULL); /* a draw not drawn leaves its data unused */
        keep(p, size);
        return size;
    }
    if (opcode == KEPT_REFERENCES && (drawing_late || on_drawing_thread)) {
        gfx_draw_with(p + 5);
        keep(p, 5 + be32(p + 1)); /* on the drawing thread: kept as it came */
        return 5 + be32(p + 1);
    }
    if (opcode == FRAME_STAMP) {
        if (available < 5) return *need = 5, 0;
        drawn_frame = be32(p + 1);
        return 5;
    }
    if (opcode == LIST_MARK) {
        if (available < 2) return *need = 2, 0;
        gfx.in_list = p[1];
        return 2;
    }
    if (opcode == NM_DRAW) { /* a batch of one of Ninja's models (ninja_native.c), in the ring only */
        uint32_t size;
        if (available < 3) return *need = 3, 0;
        size = NM_DRAW_BYTES(p[2]);
        if (available < size) return *need = size, 0;
        port_time_push(PORT_TIME_DRAW);
        gfx_native_draw(p);
        port_time_pop();
        keep(p, size);
        return size;
    }
    if (opcode == NM_STATE) { /* Ninja's strip state for the draws that follow (nm_state.c), in the ring or a list */
        if (available < sizeof(NmState)) return *need = sizeof(NmState), 0;
        gfx_native_state(p);
        keep(p, sizeof(NmState));
        return sizeof(NmState);
    }
    if (opcode == HUD_ANCHOR) {
        if (available < 2) return *need = 2, 0;
        if (gfx_anchor != (int8_t)p[1]) {
            gfx_anchor = (int8_t)p[1];
            gfx.state_changed = 1; /* the next draw sets its projection again */
        }
        keep(p, 2);
        return 2;
    }
    if (opcode == NM_STENCIL) { /* the stencil mode of the draws that follow (ninja_native.c), in the ring only */
        if (available < 2) return *need = 2, 0;
        gfx_gl_stencil(p[1]);
        keep(p, 2);
        return 2;
    }
    if (opcode == KEPT_TLUT) {
        tlut_given = p + 9;
        bp_write(be32(p + 5));
        tlut_given = NULL;
        keep(p, 9 + be32(p + 1));
        return 9 + be32(p + 1);
    }
    switch (opcode) {
    case 0x00: /* no operation */
    case 0x44:
    case 0x48: /* invalidate the vertex cache */
        return 1;
    case 0x08:
        if (available < 6) return *need = 6, 0;
        cp_write(p[1], be32(p + 2));
        keep(p, 6);
        return 6;
    case 0x10: /* transform unit load: count - 1, first address, values */
        if (available < 5) return *need = 5, 0;
        size = 5 + 4 * ((uint32_t)be16(p + 1) + 1);
        if (available < size) return *need = size, 0;
        for (i = 0; i <= be16(p + 1); i++) xf_write(be16(p + 3) + i, be32(p + 5 + 4 * i));
        keep(p, size);
        return size;
    case 0x20:
    case 0x28:
    case 0x30:
    case 0x38: { /* transform unit load from an array (GXTransform.c, GXLoadPosMtxIndx and friends) */
        unsigned array = 12 + (opcode - 0x20) / 8, index, count, address;
        const uint8_t *source;
        if (available < 5) return *need = 5, 0;
        index = be16(p + 1);
        count = (be16(p + 3) >> 12) + 1;
        address = be16(p + 3) & 0xFFF;
        source = gfx_ram(gfx.array_base[array] + index * gfx.array_stride[array], count * 4);
        for (i = 0; source && i < count; i++) xf_write(address + i, be32(source + 4 * i));
        if (source) { /* kept as the load of these values */
            uint8_t load[5] = {0x10, 0, (uint8_t)(count - 1), (uint8_t)(address >> 8), (uint8_t)address};
            keep(load, 5);
            keep(source, count * 4);
        }
        return 5;
    }
    case 0x40: /* call a display list */
        if (available < 9) return *need = 9, 0;
        run_list(be32(p + 1), be32(p + 5));
        return 9;
    case 0x61:
        if (available < 5) return *need = 5, 0;
        bp_write(be32(p + 1));
        /* Not the display copy, which ends the frame; and nothing of a frame that is drawn after all. */
        if (p[1] != 0x52 || !(p[3] & 0x40)) keep(p, 5);
        return 5;
    default:
        if (unknown_commands++ < 8) {
            port_log("GX: unknown command %02X at frame %u; before it: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
                     opcode, port_frame, received(12), received(11), received(10), received(9), received(8),
                     received(7), received(6), received(5), received(4), received(3), received(2), received(1));
        }
        return 1;
    }
}

static void run_list(uint32_t address, uint32_t size)
{
    const uint8_t *list = gfx_ram(address, size);
    uint32_t at = 0, need = 0;

    if (!list) {
        port_log("GX: display list outside RAM (%08X, %u bytes)", address, size);
        return;
    }
    gfx.in_list = 1;
    while (at < size) {
        uint32_t used = command(list + at, size - at, &need);
        if (!used) break; /* a list that ends inside a command */
        at += used;
    }
    gfx.in_list = 0;
}

/* A display list being recorded. GXBeginDisplayList points the processor's write pipe at a buffer in
 * RAM instead of the graphics processor (GXFifo.c, GXSetCPUFifo: the bus interface's FIFO base, top
 * and write pointer registers, and the command processor's control register, whose "link" bit is
 * clear meanwhile). The pipe's bytes then go to memory at the write pointer, which the hardware moves
 * in whole bursts of 32 bytes; GXEndDisplayList reads it back to learn the list's size, after a
 * GXFlush of 32 zero bytes. The game records its translucent models this way and draws the lists
 * later, sorted by distance (graphics/draw_submission.c, fn_801CF248 and fn_801D0BC0). */
#define CP_CONTROL ((uint8_t *)GUEST_PTR(0xCC000002u))    /* 16 bits; bit 4: the pipe feeds the graphics processor */
#define PI_FIFO_TOP ((uint8_t *)GUEST_PTR(0xCC003010u))   /* the last word of the buffer, a physical address */
#define PI_FIFO_WRITE ((uint8_t *)GUEST_PTR(0xCC003014u)) /* physical address, 32-byte steps; bit 26: wrapped around */

void port_wg_write(const uint8_t *bytes, int count);
static int linked_once, started;
static uint32_t list_start, list_written, shown = 0xFFFFFFFFu; /* the display list being recorded */
static uint32_t list_epoch; /* counts the display lists recorded into and framed (port_gx_list_epoch) */

/* Changes when a display list has been recorded into or called (framed) since the last look: the registers
 * may then differ from what the game's GX calls last set. */
uint32_t port_gx_list_epoch(void)
{
    return list_epoch;
}

/* For host code that remembers what it wrote (nm_state.c's memos): a number that stays the same while the registers
 * (the framer's copy, or what the display list being recorded has set) still hold what was written under it. While
 * the pipe feeds the graphics processor with the typed way open: list_epoch, which changes when a list is recorded or
 * framed. While a list is recorded: the list's own number, new with each list and each list called into it (the
 * list's earlier writes stay before what the list goes on to write; none before its first write, when the write
 * pointer GXSetCPUFifo set is not yet the one shown). Otherwise 0xFFFFFFFF: nothing kept. */
static uint32_t list_number;

void port_gx_list_called(void)
{
    list_number++;
}


/* The pipe feeds the graphics processor again: the list recorded (if one was) is done. */
static void list_ended(void)
{
    if (shown != 0xFFFFFFFFu && !gfx.skip_drawing && port_trace("draw")) {
        port_log("GX: display list recorded: %u bytes at %08X", list_written, list_start);
    }
    shown = 0xFFFFFFFFu;
}

static int record(const uint8_t *bytes, int count)
{
    uint32_t top, i;

    if (be16(CP_CONTROL) & 0x10) {
        if (!linked_once || shown != 0xFFFFFFFFu) list_ended();
        linked_once = 1;
        return 0;
    }
    if (!linked_once) return 0; /* before GXInit has set the FIFO up */
    list_epoch++;
    if (be32(PI_FIFO_WRITE) != shown) { /* a new list: GXSetCPUFifo has set the write pointer */
        list_start = be32(PI_FIFO_WRITE) & 0x03FFFFE0u;
        list_written = 0;
        list_number++;
    }
    top = (be32(PI_FIFO_TOP) & 0x03FFFFFFu) + 4;
    {
        /* the whole write at once when all of it lands below the top in RAM, as byte by byte */
        uint8_t *target = list_start + list_written + (uint32_t)count <= top
                              ? (uint8_t *)gfx_ram(0x80000000u + list_start + list_written, (uint32_t)count) : NULL;
        if (target) {
            memcpy(target, bytes, (size_t)count);
            list_written += (uint32_t)count;
            count = 0;
        }
    }
    for (i = 0; i < (uint32_t)count; i++) {
        uint8_t *target = list_start + list_written < top ? (uint8_t *)gfx_ram(0x80000000u + list_start + list_written, 1) : NULL;
        if (target) *target = bytes[i];
        list_written++;
    }
    shown = (list_start + (list_written & ~31u)) | (list_start + list_written > top ? 0x04000000u : 0);
    put_be32(PI_FIFO_WRITE, shown);
    return 1;
}

/* The quick way in (becc_rt.c): most stores add a few bytes to a command that is not complete yet (a
 * vertex of a primitive). After every write, port_wg_write leaves here where the next byte goes and how
 * many bytes can be appended there before the waiting command is complete; becc_rt.c appends those
 * itself, and sets the room to 0 when the game writes the command processor's or the processor
 * interface's registers. A command still runs at the write that completes it, as before. While a display
 * list is being recorded the quick way leads into the list in RAM, as far as the write pointer stays
 * where it is (it moves at each 32 bytes, and the game reads it): the write that moves it is record()'s. */
PortWgQuick port_wg_quick;
static uint8_t *quick_list; /* where the quick way into a display list began; NULL: it leads into the pipe */
static int list_quick = -1; /* SOAL_GX_LIST_QUICK (open_quick) */

/* The typed way (SOAL_GX_DIRECT, with the drawing thread): between commands, while the pipe feeds the
 * graphics processor, the quick way leads into typed_bytes instead of the pipe, four bytes at first (the
 * opcode and what follows it, short of a register write's word), then as far as the byte before the
 * command is complete. The write that completes it frames it
 * there and then (frame_command), without the pipe's bookkeeping, record() or open_quick: most commands
 * take one call here instead of two or three. A draw goes on in the pipe from its first bytes. becc_rt.c
 * closes the typed way (port_wg_quick.typed) with the quick way when the game writes the command
 * processor's or the processor interface's registers; what it held then goes to the pipe. */
#define TYPED_BYTES 512
#define TYPED_ROOM 4 /* the room of the empty typed way */
/* typed_bytes and typed_open are seen by host code elsewhere (ninja_native.h port_gx_native_ready_now) */
#define typed_bytes port_gx_typed_bytes
#define typed_open port_gx_typed_open
uint8_t typed_bytes[TYPED_BYTES];
static int direct = -1; /* SOAL_GX_DIRECT */
static int drop_same = -1; /* SOAL_GX_SAME (below) */
int typed_open;  /* the quick way leads into typed_bytes */
#define list_way_ok port_gx_list_way_ok /* (seen by ninja_native.h port_gx_native_way_now) */
int list_way_ok; /* threaded, direct, started and linked_once: once all are so, they stay so (gfx_fifo_stop) */
static int threaded;    /* SOAL_GX_THREAD: another thread executes the commands */
static uint32_t frame_command(const uint8_t *p, uint32_t available, uint32_t *need);
static void note_framed(const uint8_t *p);
static void publish(void);
static void pipe_write(const uint8_t *bytes, int count);

static void open_quick(void)
{
    uint32_t have = pipe_count - pipe_start, room = 0;

    quick_list = NULL;
    typed_open = 0;
    if (!started || !linked_once) {
    } else if (be16(CP_CONTROL) & 0x10) {
        if (shown == 0xFFFFFFFFu && have == 0 && direct > 0) {
            typed_open = 1;
            port_wg_quick.typed = 1;
            port_wg_quick.at = typed_bytes;
            port_wg_quick.room = TYPED_ROOM;
            return;
        }
        if (shown == 0xFFFFFFFFu && have + 1 < pipe_need) {
            room = pipe_need - have - 1;
            if (room > sizeof pipe_bytes - pipe_count) room = (uint32_t)(sizeof pipe_bytes - pipe_count);
        }
    } else if (shown == be32(PI_FIFO_WRITE)) { /* recording, and no new list since the last write */
        uint32_t at = list_start + list_written, top = (be32(PI_FIFO_TOP) & 0x03FFFFFFu) + 4;
        uint8_t *target;
        if (list_quick < 0) list_quick = port_setting_number("SOAL_GX_LIST_QUICK", 1) != 0;
        /* as far as the list's top (the write pointer then lags: port_gx_fifo_sync), or the next 32 bytes */
        room = list_quick && top > at + 32 ? top - at - 1 : 31 - (list_written & 31);
        if (room > (1u << 20)) room = 1u << 20;
        target = at + room <= top ? (uint8_t *)gfx_ram(0x80000000u + at, room) : NULL;
        if (room && target) {
            quick_list = port_wg_quick.at = target;
            port_wg_quick.room = room;
            return;
        }
        room = 0;
    }
    port_wg_quick.at = pipe_bytes + pipe_count;
    port_wg_quick.room = room;
}

static int typed_fast(uint32_t value, int count);

/* The quick way into a display list goes on past the write pointer's 32 bytes (SOAL_GX_LIST_QUICK, default 1): a
 * write of the pipe that leaves it, or the GX library's look at the pointer, moves it (port_gx_fifo_sync). Each 32
 * bytes of a list took a call through pipe_write and record() before. */
void port_gx_fifo_sync(void)
{
    uint32_t top;

    if (!quick_list || typed_open || port_wg_quick.at == quick_list) return;
    list_written += (uint32_t)(port_wg_quick.at - quick_list);
    quick_list = port_wg_quick.at;
    top = (be32(PI_FIFO_TOP) & 0x03FFFFFFu) + 4;
    shown = (list_start + (list_written & ~31u)) | (list_start + list_written > top ? 0x04000000u : 0);
    put_be32(PI_FIFO_WRITE, shown);
}

/* A store of 1, 2 or 4 bytes to the pipe that did not fit the quick way, the value's bytes taken from
 * the most significant. */
void port_wg_store(uint32_t value, int count)
{
    uint8_t bytes[4];

    if (typed_open && typed_fast(value, count)) return;
    if (count == 4) {
        bytes[0] = (uint8_t)(value >> 24), bytes[1] = (uint8_t)(value >> 16), bytes[2] = (uint8_t)(value >> 8), bytes[3] = (uint8_t)value;
    } else if (count == 2) {
        bytes[0] = (uint8_t)(value >> 8), bytes[1] = (uint8_t)value;
    } else {
        bytes[0] = (uint8_t)value;
    }
    port_wg_write(bytes, count);
}

/* The size of the command typed_bytes begins with, as far as its first `have` bytes tell; a command not
 * known is one byte, as frame_command takes it. */
static uint32_t typed_size(uint32_t have)
{
    switch (typed_bytes[0]) {
    case 0x08: return 6;
    case 0x10: return have < 5 ? 5 : 5 + 4 * ((uint32_t)be16(typed_bytes + 1) + 1);
    case 0x20:
    case 0x28:
    case 0x30:
    case 0x38:
    case 0x61: return 5;
    case 0x40: return 9;
    default: return 1;
    }
}

/* A write that did not fit the typed way's room: it completes a command, or begins a draw, or the way was
 * closed (port_wg_quick.typed). */
static void typed_write(const uint8_t *bytes, int count)
{
    uint32_t have = (uint32_t)(port_wg_quick.at - typed_bytes), size, need;

    if (port_wg_quick.typed && have + (uint32_t)count <= TYPED_BYTES) {
        memcpy(typed_bytes + have, bytes, (size_t)count);
        have += (uint32_t)count;
        bytes = NULL, count = 0;
        for (;;) {
            if (typed_bytes[0] >= 0x80 && typed_bytes[0] < 0xC0) break; /* a draw: the pipe's */
            size = typed_size(have);
            if (size > TYPED_BYTES) break;
            if (have < size) {
                port_wg_quick.at = typed_bytes + have;
                port_wg_quick.room = size - have - 1;
                return;
            }
            frame_command(typed_bytes, size, &need);
            note_framed(typed_bytes);
            port_wg_quick.typed_commands++;
            /* The frame's end goes to the drawing thread at once, not with the next kilobyte. */
            if (typed_bytes[0] == 0x61 && (typed_bytes[1] == 0x52 || typed_bytes[1] == 0x47)) publish();
            have -= size;
            if (!have) {
                port_wg_quick.at = typed_bytes;
                port_wg_quick.room = TYPED_ROOM;
                return;
            }
            memmove(typed_bytes, typed_bytes + size, have); /* a write that went past the command's end */
        }
    }
    /* On in the pipe: what typed_bytes holds, then the write. */
    typed_open = 0;
    port_wg_quick.room = 0;
    port_wg_quick.pipe_bytes += have + (uint32_t)count;
    if (have) pipe_write(typed_bytes, (int)have);
    if (count) pipe_write(bytes, count);
    open_quick();
}

void port_wg_write(const uint8_t *bytes, int count)
{
    if (typed_open) {
        typed_write(bytes, count);
        return;
    }
    /* what came the quick way */
    if (quick_list) {
        list_written += (uint32_t)(port_wg_quick.at - quick_list);
    } else if (port_wg_quick.at) {
        port_wg_quick.pipe_bytes += (uint32_t)(port_wg_quick.at - pipe_bytes) - pipe_count + (uint32_t)count;
        pipe_count = (uint32_t)(port_wg_quick.at - pipe_bytes);
    }
    pipe_write(bytes, count);
    open_quick();
}

static int ahead;    /* SOAL_GX_AHEAD: and the game may run a frame ahead of it */
static void drawing_thread(void);

static void start_drawing(void)
{
    gfx.bp_mask = 0xFFFFFF;
    gfx.texture_epoch = 1;
    gfx.skip_drawing = !next_frame_wanted();
    frame_begins();
    /* Live, the graphics card draws (SOAL_GFX=soft keeps the software rasterizer). */
    gfx.gl = port_live_open() && strcmp(port_setting("SOAL_GFX", "gl"), "soft") != 0 && gfx_gl_start();
}

static void pipe_write(const uint8_t *bytes, int count)
{
    uint32_t at = 0;

    if (!started) {
        long wanted = port_setting_number("SOAL_GX_THREAD", GX_THREAD_DEFAULT);
        started = 1;
#ifndef __3DS__
        if (port_live_open()) wanted = 0; /* the window's OpenGL context belongs to this thread */
#endif
        drawn_frame = port_frame;
        threaded = wanted && port_sys_thread(drawing_thread);
        direct = threaded && port_setting_number("SOAL_GX_DIRECT", GX_DIRECT_DEFAULT) != 0;
        drop_same = threaded && port_setting_number("SOAL_GX_SAME", 1) != 0;
        if (threaded) {
            atexit(gfx_fifo_stop);
            ahead = port_setting_number("SOAL_GX_AHEAD", 1) != 0;
            port_log("GX: the commands are executed on a thread of their own (SOAL_GX_THREAD)%s%s",
                     ahead ? ", the game a frame ahead of it (SOAL_GX_AHEAD)" : "",
                     direct ? ", framed as they are written (SOAL_GX_DIRECT)" : "");
        } else {
            start_drawing();
        }
    }
    if (record(bytes, count)) return;
    /* The bytes not yet executed are pipe_bytes[pipe_start..pipe_count); those before were, and are
     * dropped only now and then (with a copy of their end in the history), so that the buffer stays
     * small in the cache and is not moved after every command. */
    if (pipe_start >= 16384 || pipe_count + (uint32_t)count > sizeof pipe_bytes) {
        for (at = pipe_start > 32 ? pipe_start - 32 : 0; at < pipe_start; at++) history[history_at++ & 31] = pipe_bytes[at];
        memmove(pipe_bytes, pipe_bytes + pipe_start, pipe_count - pipe_start);
        pipe_count -= pipe_start;
        pipe_start = 0;
        if (pipe_count + (uint32_t)count > sizeof pipe_bytes) port_fatal("GX: a command of more than 4 MB");
    }
    if (count == 4) { /* most writes: a word */
        uint8_t *to = pipe_bytes + pipe_count;
        to[0] = bytes[0], to[1] = bytes[1], to[2] = bytes[2], to[3] = bytes[3];
    } else {
        memcpy(pipe_bytes + pipe_count, bytes, (size_t)count);
    }
    pipe_count += (uint32_t)count;
    while (pipe_count - pipe_start >= pipe_need) {
        uint32_t used = threaded ? frame_command(pipe_bytes + pipe_start, pipe_count - pipe_start, &pipe_need)
                                 : command(pipe_bytes + pipe_start, pipe_count - pipe_start, &pipe_need);
        if (!used) break;
        if (threaded) note_framed(pipe_bytes + pipe_start);
        pipe_start += used;
        pipe_need = 1;
    }
}

/* -- the drawing thread (SOAL_GX_THREAD) ------------------------------------------------------------ */

/* On a system with a core to spare (a New 3DS), the game's thread only frames the commands and another
 * executes them: registers, vertices, the GPU. The framing thread hands over whole commands through a
 * ring, with what they read from memory collected when they arrive, as for a frame drawn late (above):
 * a draw's indexed data, a display list's commands, a matrix load's values, a palette's bytes. Textures
 * are read when the drawing thread gets to them, as the console's graphics processor reads them when it
 * gets to them. The game waits for the drawing thread where it would wait for the graphics processor:
 * for the token at the end of a frame (GXReadDrawSync), GXWaitDrawDone and GXPeekZ, GXPeekARGB. */
#define RING_BYTES (1u << 22)
#define RING_MASK (RING_BYTES - 1)
#define RING_WRAP 0xF3 /* the rest of the ring is unused: go on at its start */

static uint8_t ring[RING_BYTES];
static uint32_t ring_written;             /* the framing thread's */
static uint32_t ring_handed, ring_seen;   /* its ring_published as last stored, ring_read as last loaded */
/* Shared: what was handed over, what was executed. Each has a cache line of its own (32 bytes on the 3DS),
 * away from what either thread keeps to itself: a line that both cores write goes back and forth between
 * them at every write. */
static struct { uint32_t value; } __attribute__((aligned(32))) shared_line[2];
#define ring_published (shared_line[0].value)
#define ring_read (shared_line[1].value)
static uint32_t drawing_stop, drawing_stopped;
static GfxCp framer;                      /* the command processor's registers, as the framing thread knows them */
#define framer_mask port_gx_framer_mask /* (seen by ninja_native.h port_gx_native_way_now) */
static uint32_t framer_bp[256];
uint32_t framer_mask = 0xFFFFFF;

/* Writes that leave a register as it was are dropped here, before the ring (SOAL_GX_SAME=0 keeps them):
 * the game sets most of the state again before every draw (Ninja its whole material before every strip),
 * and each write cost the game's thread its way into the ring and the drawing thread its parsing, for
 * nothing: the drawing thread's registers are state alone, but for the writes kept below. The framer
 * sees every command in the order the drawing thread executes them, the display lists' included
 * (frame_list), so what it remembers is what the drawing thread holds. */
static uint8_t framer_bp_known[256], framer_cp_known[256], framer_xf_known[0x880];
static uint32_t framer_cp[256], framer_xf[0x880]; /* XF memory 0..0x7FF, then registers 0x1000..0x107F */

/* A raster register's write (24 bits, the mask full) that changes nothing: not the tokens, the copy, the
 * mask, a palette load or the texture cache's invalidation, which act when written. */
static int bp_same(unsigned reg, uint32_t value)
{
    if (drop_same <= 0 || framer_mask != 0xFFFFFF) return 0;
    switch (reg) {
    case 0x45: case 0x47: case 0x48: case 0x52: case 0x65: case 0x66: case 0xFE: return 0;
    default: return framer_bp_known[reg] && framer_bp[reg] == value;
    }
}

/* A command processor register's write that changes nothing; remembered either way. */
static int cp_same(unsigned reg, uint32_t value)
{
    int same;
    if ((reg & 0xF0) < 0x30 || (reg & 0xF0) > 0xB0) return 0;
    same = drop_same > 0 && framer_cp_known[reg] && framer_cp[reg] == value;
    framer_cp_known[reg] = 1;
    framer_cp[reg] = value;
    return same;
}

/* A transform unit write of `count` big-endian words from `address` that changes nothing; remembered
 * either way. */
static uint32_t framer_view_changes; /* counts the changes of the words view_words gives (below) */

static int xf_same(uint32_t address, const uint8_t *words, uint32_t count)
{
    uint32_t i, at;
    int changed = 0;

    if (address < 0x800 && address + count <= 0x800) at = address;
    else if (address >= 0x1000 && address + count <= 0x1080) at = 0x800 + address - 0x1000;
    else return 0;
    for (i = 0; i < count; i++) {
        uint32_t word = be32(words + 4 * i);
        if (!framer_xf_known[at + i] || framer_xf[at + i] != word) changed = 1;
        framer_xf_known[at + i] = 1;
        framer_xf[at + i] = word;
    }
    if (changed && at <= 0x826 && at + count > 0x805) framer_view_changes++; /* the clip mode, viewport, projection */
    return drop_same > 0 && !changed;
}

/* For the GX library (host): would a transform unit load of `count` big-endian words at `address` (guest memory)
 * change nothing? Only while the typed way is open and empty, so that the framer has seen every command before
 * it: then the load is one frame_command would drop (xf_same), and the library need not write it (the caller
 * counts it as dropped). SOAL_GX_XF_EARLY=0 leaves every load to the framer. */
int port_gx_xf_same(uint32_t address, const void *words, uint32_t count)
{
    static int early = -1;
    const uint8_t *w = (const uint8_t *)words;
    uint32_t i;

    if (!typed_open || !port_wg_quick.typed || port_wg_quick.at != typed_bytes || drop_same <= 0) return 0;
    if (early < 0) early = port_setting_number("SOAL_GX_XF_EARLY", 1) != 0;
    if (!early) return 0;
    if (address >= 0x800 || address + count > 0x800) return 0;
    if (!((uintptr_t)w & 3)) { /* a matrix: aligned words */
        typedef uint32_t __attribute__((may_alias)) Word;
        const Word *word = (const Word *)w;
        for (i = 0; i < count; i++)
            if (framer_xf[address + i] != __builtin_bswap32(word[i]) || !framer_xf_known[address + i]) return 0;
        return 1;
    }
    for (i = 0; i < count; i++)
        if (!framer_xf_known[address + i] || framer_xf[address + i] != be32(w + 4 * i)) return 0;
    return 1;
}

/* The same for words in the program's byte order (an object of the GX library's own: a light, GXLight.c). */
int port_gx_xf_same_words(uint32_t address, const uint32_t *words, uint32_t count)
{
    uint32_t i, at;

    if (!typed_open || !port_wg_quick.typed || port_wg_quick.at != typed_bytes || drop_same <= 0) return 0;
    /* memory, or the registers (0x1000 on, at 0x800 in the framer's copy, as xf_same keeps them) */
    if (address < 0x800 && address + count <= 0x800) at = address;
    else if (address >= 0x1000 && address + count <= 0x1080) at = 0x800 + address - 0x1000;
    else return 0;
    /* (port_gx_xf_same of no words: whether SOAL_GX_XF_EARLY allows it) */
    if (!port_gx_xf_same(0, NULL, 0)) return 0;
    for (i = 0; i < count; i++)
        if (!framer_xf_known[at + i] || framer_xf[at + i] != words[i]) return 0;
    return 1;
}

/* Whether raster writes `words` (the register in the top byte, the value below, no mask) would all change nothing:
 * while the typed way is open and empty the framer has seen everything, and bp_same would drop each. Then the caller
 * need not write them (GXSetFog: the field's fog set again before most draws, 114 times a game frame in the ship's
 * rooms). */
int port_gx_ras_same_words(const uint32_t *words, uint32_t count)
{
    uint32_t i;

    if (!port_gx_xf_same(0, NULL, 0)) return 0; /* the typed way open and empty, SOAL_GX_XF_EARLY */
    for (i = 0; i < count; i++)
        if (!bp_same(words[i] >> 24, words[i] & 0xFFFFFF)) return 0;
    port_wg_quick.dropped += count;
    return 1;
}

/* What a vertex's place on the screen comes from (ninja_native.h, NM_VIEW_WORDS), as the framer's copy of the
 * registers holds it; 0 when it does not know one of them. */
static int view_words(uint32_t *w)
{
    unsigned i;
    for (i = 0; i < 7; i++) {
        if (!framer_xf_known[0x820 + i]) return 0;
        w[i] = framer_xf[0x820 + i];
    }
    for (i = 0; i < 6; i++) {
        if (!framer_xf_known[0x81A + i]) return 0;
        w[7 + i] = framer_xf[0x81A + i];
    }
    if (!framer_bp_known[0x59] || !framer_xf_known[0x805]) return 0;
    w[13] = framer_bp[0x59];
    w[14] = framer_xf[0x805];
    return 1;
}

/* Whether the framer's position matrix `id` is the identity. */
static int view_identity(unsigned id)
{
    static const uint32_t identity[12] = {0x3F800000u, 0, 0, 0, 0, 0x3F800000u, 0, 0, 0, 0, 0x3F800000u, 0};
    unsigned i;
    for (i = 0; i < 12; i++)
        if (!framer_xf_known[id * 4 + i] || framer_xf[id * 4 + i] != identity[i]) return 0;
    return 1;
}

/* ... for a draw that host code is about to write into the pipe: only while the typed way is open and empty, so that
 * the framer has seen every command before it. */
int port_gx_view_framed(uint32_t *words)
{
    if (!typed_open || !port_wg_quick.typed || port_wg_quick.at != typed_bytes || framer_mask != 0xFFFFFF) return 0;
    return view_words(words);
}

/* Whether port_gx_view_framed could be asked now, and in `*epoch` a number that is another after any of its words
 * changed: the same number, the same words (asked once). */
int port_gx_view_framed_epoch(uint32_t *epoch)
{
    *epoch = framer_view_changes;
    return typed_open && port_wg_quick.typed && port_wg_quick.at == typed_bytes && framer_mask == 0xFFFFFF;
}

/* The same for the matrix indices (CP 0x30 and XF 0x1018, which __GXSetMatrixIndex writes): do both hold `value`? */
int port_gx_matrix_index_same(uint32_t value)
{
    if (!typed_open || !port_wg_quick.typed || port_wg_quick.at != typed_bytes || drop_same <= 0) return 0;
    return framer_cp_known[0x30] && framer_cp[0x30] == value && framer_xf_known[0x818] && framer_xf[0x818] == value;
}

static uint32_t load_acquire(const uint32_t *p) { return __atomic_load_n(p, __ATOMIC_ACQUIRE); }
static void store_release(uint32_t *p, uint32_t value) { __atomic_store_n(p, value, __ATOMIC_RELEASE); }

/* Everything framed, to the drawing thread. With SOAL_GX_DIRECT the ring is handed over a kilobyte at a
 * time, at the frame's end and before every wait for the drawing thread, not after every command: each
 * handing over is a barrier between the cores. */
static void publish(void)
{
    if (ring_handed != ring_written) store_release(&ring_published, ring_handed = ring_written);
}

/* While the game's thread waits for the drawing thread, the sound goes on (sound.c port_sound_keep). */
static void wait_pause(void)
{
    if (!on_drawing_thread) port_sound_keep();
    port_sys_pause();
}

/* The framing thread waits until the drawing thread has executed everything handed over. */
static void drain(void)
{
    if (!threaded || on_drawing_thread) return;
    publish();
    if (load_acquire(&ring_read) == ring_written) return;
    port_time_push(PORT_TIME_GX_WAIT);
    while (load_acquire(&ring_read) != ring_written) wait_pause();
    port_time_pop();
}

/* The game's thread waits until the drawing thread has drawn everything handed over (the 3DS's menu, menu_3ds.c,
 * before the game waits for it). */
void gfx_fifo_drain(void)
{
    drain();
}

/* `bytes` in a row in the ring, waiting for room if need be; NULL for more than half the ring. The
 * drawing thread's count is loaded again only when the one last loaded leaves too little room. */
static uint8_t *ring_reserve(uint32_t bytes)
{
    uint32_t at = ring_written & RING_MASK, need = bytes + (at + bytes > RING_BYTES ? RING_BYTES - at : 0);

    if (need > RING_BYTES / 2) return NULL;
    if (RING_BYTES - (ring_written - ring_seen) < need &&
        RING_BYTES - (ring_written - (ring_seen = load_acquire(&ring_read))) < need) {
        publish();
        port_time_push(PORT_TIME_GX_WAIT);
        while (RING_BYTES - (ring_written - (ring_seen = load_acquire(&ring_read))) < need) wait_pause();
        port_time_pop();
    }
    if (at + bytes > RING_BYTES) {
        ring[at] = RING_WRAP;
        ring_written += RING_BYTES - at;
        at = 0;
    }
    return ring + at;
}

static void ring_commit(uint32_t bytes)
{
    ring_written += bytes;
    if (direct <= 0 || ring_written - ring_handed >= 1024) publish();
}

/* A command too big for the ring: executed here, once the drawing thread has caught up and waits. */
static void execute_here(const uint8_t *p, uint32_t size)
{
    uint32_t need = 0;
    drain();
    command(p, size, &need);
}

static void emit(const uint8_t *p, uint32_t size)
{
    uint8_t *to = ring_reserve(size);
    if (!to) {
        execute_here(p, size);
        return;
    }
    memcpy(to, p, size);
    ring_commit(size);
}

/* A command preceded by one of this file's own that carries its data. */
static void emit_with(uint8_t opcode, const uint8_t *data, uint32_t bytes, const uint8_t *p, uint32_t size)
{
    uint8_t *to = ring_reserve(5 + bytes + size);
    if (!to) {
        execute_here(p, size);
        return;
    }
    to[0] = opcode;
    put_be32(to + 1, bytes);
    memcpy(to + 5, data, bytes);
    memcpy(to + 5 + bytes, p, size);
    ring_commit(5 + bytes + size);
}

/* A measuring aid (SOAL_LIST_CENSUS=1): what the called display lists hold, logged every 600 retraces. */
static int list_census_on = -1;
static struct {
    uint32_t from, calls, repeats, unchanged, last[64], sum[64];
    uint64_t bytes, references, kinds[6], kind_bytes[6], drops[6];
    uint32_t reg_writes[3][0x90], reg_drops[3][0x90]; /* transform (address / 16), raster, processor */
} list_census;

static void list_census_top(unsigned unit, const char *name)
{
    char text[700];
    int n = snprintf(text, sizeof text, "GX lists, %s registers written (dropped):", name), k;
    uint32_t done[0x90] = {0};
    for (k = 0; k < 24 && n > 0 && n < (int)sizeof text; k++) {
        unsigned i, best = 0x90;
        for (i = 0; i < 0x90; i++)
            if (!done[i] && list_census.reg_writes[unit][i] && (best == 0x90 || list_census.reg_writes[unit][i] > list_census.reg_writes[unit][best])) best = i;
        if (best == 0x90) break;
        done[best] = 1;
        n += snprintf(text + n, sizeof text - n, " %02X %u (%u)", best, list_census.reg_writes[unit][best], list_census.reg_drops[unit][best]);
    }
    port_log("%s", text);
}

static void list_census_framed(const uint8_t *list, uint32_t size)
{
    static const char *const names[6] = {"transform", "raster", "processor", "draws", "Ninja batches", "other"};
    uint32_t at = 0, need = 0, i, key = (uint32_t)(uintptr_t)list ^ size * 2654435761u;
    if (port_frame >= list_census.from + 600) {
        if (list_census.calls) {
            char text[600];
            int n = snprintf(text, sizeof text, "GX lists, retraces %u-%u: %u called (%u again, %u unchanged), %llu bytes, references %llu bytes;",
                             list_census.from, list_census.from + 600, list_census.calls, list_census.repeats, list_census.unchanged,
                             (unsigned long long)list_census.bytes, (unsigned long long)list_census.references);
            for (i = 0; i < 6 && n > 0 && n < (int)sizeof text; i++)
                n += snprintf(text + n, sizeof text - n, " %s %llu (%llu bytes, %llu dropped)", names[i],
                              (unsigned long long)list_census.kinds[i], (unsigned long long)list_census.kind_bytes[i],
                              (unsigned long long)list_census.drops[i]);
            port_log("%s", text);
            list_census_top(0, "transform (address / 16, 80+ the registers)");
            list_census_top(1, "raster (/ 2)");
            list_census_top(2, "processor (/ 2)");
        }
        memset(&list_census, 0, sizeof list_census);
        list_census.from = port_frame - port_frame % 600;
    }
    list_census.calls++;
    list_census.bytes += size;
    {
        uint32_t sum = 2166136261u, j;
        for (j = 0; j < size; j++) sum = (sum ^ list[j]) * 16777619u;
        for (i = 0; i < 64; i++) if (list_census.last[i] == key) break;
        if (i < 64) {
            list_census.repeats++;
            list_census.unchanged += list_census.sum[i] == sum;
            list_census.sum[i] = sum;
        } else {
            list_census.last[list_census.calls & 63] = key;
            list_census.sum[list_census.calls & 63] = sum;
        }
    }
    while (at < size) {
        unsigned opcode = list[at], kind;
        unsigned dropped = port_wg_quick.dropped;
        uint32_t used;
        if (opcode >= 0x80 && opcode < 0xC0) kind = 3;
        else if (opcode == 0x10 || (opcode >= 0x20 && opcode <= 0x38 && !(opcode & 7))) kind = 0;
        else if (opcode == 0x61) kind = 1;
        else if (opcode == 0x08) kind = 2;
        else if (opcode == NM_LIST_DRAW) kind = 4;
        else kind = 5;
        if (kind == 3 && size - at >= 3) {
            uint32_t bytes = 0;
            if (gfx_frame_references(&framer, opcode & 7, be16(list + at + 1), list + at + 3, &bytes)) list_census.references += bytes;
        }
        used = frame_command(list + at, size - at, &need);
        if (!used) break;
        at += used;
        if (kind == 5 && opcode == 0) continue;
        list_census.kinds[kind]++;
        list_census.kind_bytes[kind] += used;
        list_census.drops[kind] += port_wg_quick.dropped != dropped;
        if (kind <= 2) {
            const uint8_t *q = list + at - used;
            unsigned slot = kind == 0 ? (q[0] == 0x10 ? (be16(q + 3) >= 0x1000 ? 0x80 + ((be16(q + 3) - 0x1000) >> 4 & 7) : be16(q + 3) >> 4 & 0x7F)
                                                      : (be16(q + 3) & 0xFFF) >> 4 & 0x7F)
                            : kind == 1 ? q[1] >> 1 : q[1] >> 1;
            if (slot < 0x90) {
                list_census.reg_writes[kind][slot]++;
                list_census.reg_drops[kind][slot] += port_wg_quick.dropped != dropped;
            }
        }
    }
}

static void frame_list(uint32_t address, uint32_t size)
{
    list_epoch++;
    const uint8_t *list = gfx_ram(address, size);
    uint32_t at = 0, need = 0;

    if (!list) {
        port_log("GX: display list outside RAM (%08X, %u bytes)", address, size);
        return;
    }
    static const uint8_t begin[2] = {LIST_MARK, 1}, end[2] = {LIST_MARK, 0};

    emit(begin, 2);
    if (list_census_on < 0) list_census_on = port_setting_number("SOAL_LIST_CENSUS", 0) != 0;
    if (list_census_on) {
        list_census_framed(list, size);
        emit(end, 2);
        return;
    }
    while (at < size) {
        uint32_t used = frame_command(list + at, size - at, &need);
        if (!used) break;
        at += used;
    }
    emit(end, 2);
}

/* command(), for the framing thread: the command at `p`, if all of it is there, goes to the ring with
 * what it reads from memory. Returns the bytes used, or 0 with *need set. */
static uint32_t frame_command(const uint8_t *p, uint32_t available, uint32_t *need)
{
    unsigned opcode = p[0];
    uint32_t size, value;

    if (opcode >= 0x80 && opcode < 0xC0) {
        const uint8_t *data;
        uint32_t bytes;
        if (available < 3) return *need = 3, 0;
        size = 3 + (uint32_t)be16(p + 1) * gfx_frame_vertex_size(&framer, opcode & 7);
        if (available < size) return *need = size, 0;
        data = gfx_frame_references(&framer, opcode & 7, be16(p + 1), p + 3, &bytes);
        if (data) emit_with(KEPT_REFERENCES, data, bytes, p, size);
        else emit(p, size);
        return size;
    }
    switch (opcode) {
    case 0x00:
    case 0x44:
    case 0x48:
        return 1;
    case 0x08:
        if (available < 6) return *need = 6, 0;
        value = be32(p + 2);
        if (cp_same(p[1], value)) {
            port_wg_quick.dropped++;
            return 6;
        }
        switch (p[1] & 0xF0) {
        case 0x50: framer.vcd_lo = value; break;
        case 0x60: framer.vcd_hi = value; break;
        case 0x70: framer.vat_a[p[1] & 7] = value; break;
        case 0x80: framer.vat_b[p[1] & 7] = value; break;
        case 0x90: framer.vat_c[p[1] & 7] = value; break;
        case 0xA0: framer.array_base[p[1] & 15] = value; break;
        case 0xB0: framer.array_stride[p[1] & 15] = value & 0xFF; break;
        default: break;
        }
        emit(p, 6);
        return 6;
    case 0x10:
        if (available < 5) return *need = 5, 0;
        size = 5 + 4 * ((uint32_t)be16(p + 1) + 1);
        if (available < size) return *need = size, 0;
        if (xf_same(be16(p + 3), p + 5, size / 4 - 1)) {
            port_wg_quick.dropped++;
            return size;
        }
        emit(p, size);
        return size;
    case 0x20:
    case 0x28:
    case 0x30:
    case 0x38: { /* a matrix load from an array: as a load of its values */
        unsigned array = 12 + (opcode - 0x20) / 8, count, address;
        const uint8_t *source;
        if (available < 5) return *need = 5, 0;
        count = (be16(p + 3) >> 12) + 1;
        address = be16(p + 3) & 0xFFF;
        source = gfx_ram(framer.array_base[array] + be16(p + 1) * framer.array_stride[array], count * 4);
        if (source && xf_same(address, source, count)) {
            port_wg_quick.dropped++;
        } else if (source) {
            uint8_t *to = ring_reserve(5 + count * 4);
            if (to) {
                to[0] = 0x10, to[1] = 0, to[2] = (uint8_t)(count - 1), to[3] = (uint8_t)(address >> 8), to[4] = (uint8_t)address;
                memcpy(to + 5, source, count * 4);
                ring_commit(5 + count * 4);
            }
        }
        return 5;
    }
    case 0x40:
        if (available < 9) return *need = 9, 0;
        frame_list(be32(p + 1), be32(p + 5));
        return 9;
    case NM_STATE: { /* Ninja's strip state recorded into the list (ninja_native.h): to the ring as it is */
        uint8_t *to;
        if (available < sizeof(NmState)) return *need = sizeof(NmState), 0;
        to = ring_reserve(sizeof(NmState));
        if (to) {
            memcpy(to, p, sizeof(NmState));
            ring_commit(sizeof(NmState));
            port_wg_quick.typed_commands++;
        }
        return sizeof(NmState);
    }
    case NM_LIST_VIEW: { /* batches were left out of the list for these registers' values (ninja_native.h) */
        uint32_t then[NM_VIEW_WORDS], now[NM_VIEW_WORDS];
        if (available < NM_LIST_VIEW_BYTES) return *need = NM_LIST_VIEW_BYTES, 0;
        memcpy(then, p + 4, sizeof then);
        if (!view_words(now) || memcmp(then, now, sizeof now)) port_nm_view_differs();
        return NM_LIST_VIEW_BYTES;
    }
    case NM_LIST_DRAW: { /* a batch of one of Ninja's models recorded into the list (ninja_native.h) */
        const NmBatch *batch;
        if (available < 3) return *need = 3, 0;
        size = NM_DRAW_BYTES(p[2]);
        if (available < size) return *need = size, 0;
        memcpy(&value, p + 4, 4);
        batch = port_nm_batch(value);
        if (batch && batch->boxes && p[2] <= NM_BONES && port_nm_cull_at_call()) { /* tested now: the registers are known */
            uint32_t words[NM_VIEW_WORDS];
            float matrices[12 * NM_BONES];
            unsigned bones = p[2];
            memcpy(matrices, p + 8, 48 * bones);
            if (framer_xf_known[0x818] && view_identity(framer_xf[0x818] & 0x3F) && view_words(words) &&
                port_nm_hidden(batch, matrices, bones, words)) {
                batch = NULL;
            }
        }
        if (batch) {
            uint8_t *to = ring_reserve(size);
            if (to) {
                uint32_t pointer = (uint32_t)(uintptr_t)batch;
                memcpy(to, p, size);
                to[0] = NM_DRAW;
                memcpy(to + 4, &pointer, 4);
                ring_commit(size);
                port_wg_quick.typed_commands++;
            }
        }
        return size;
    }
    case 0x61: {
        unsigned reg;
        if (available < 5) return *need = 5, 0;
        value = be32(p + 1);
        reg = value >> 24;
        value &= 0xFFFFFF;
        if (reg == 0x52 && (value & 1 << 14)) { /* the display copy: with the retrace it is made at */
            uint8_t stamp[5] = {FRAME_STAMP, (uint8_t)(port_frame >> 24), (uint8_t)(port_frame >> 16),
                                (uint8_t)(port_frame >> 8), (uint8_t)port_frame};
            emit(stamp, 5);
        }
        if (reg == 0xFE) {
            framer_mask = value;
        } else {
            if (bp_same(reg, value)) {
                port_wg_quick.dropped++;
                return 5;
            }
            framer_bp[reg] = (framer_bp[reg] & ~framer_mask) | (value & framer_mask);
            framer_bp_known[reg] |= framer_mask == 0xFFFFFF;
            framer_mask = 0xFFFFFF;
            if (reg == 0x59) framer_view_changes++;
            if (reg == 0x65) { /* GXLoadTlut: with the palette's bytes as they are now */
                uint32_t offset = (framer_bp[0x65] & 0x3FF) << 9, bytes = (framer_bp[0x65] >> 10 & 0x7FF) << 5;
                const uint8_t *source;
                if (offset + bytes > GFX_TLUT_BYTES) bytes = GFX_TLUT_BYTES - offset;
                source = gfx_ram(framer_bp[0x64] << 5, bytes);
                uint8_t *to = source ? ring_reserve(9 + bytes) : NULL;
                if (to) {
                    to[0] = KEPT_TLUT;
                    put_be32(to + 1, bytes);
                    memcpy(to + 5, p + 1, 4);
                    memcpy(to + 9, source, bytes);
                    ring_commit(9 + bytes);
                    return 5;
                }
            }
        }
        emit(p, 5);
        return 5;
    }
    default:
        emit(p, 1);
        return 1;
    }
}

/* A frame ahead (SOAL_GX_AHEAD). The game ends a frame with the display copy, then writes a token and
 * waits until the graphics processor has passed it (main.c, gfxEndFrame; gp_check.c,
 * gpCheckWaitDrawSyncOrAbortFrame), so that on the console the processor and the game share no frame.
 * Here such a token is answered once the drawing thread has finished the frame before it: the game
 * builds the next frame while this one is drawn. A token anywhere else (two places in the game wait in
 * the middle of a frame, for a copy to a texture that they then use) waits for everything handed over.
 * What the drawing thread still reads from memory then is the textures: one the game changes for the
 * next frame is drawn changed a frame early. */
static uint16_t framed_token;
static int after_display_copy, token_ends_frame;
static uint32_t frame_end, frame_end_before; /* the ring's count after the last two tokens that end a frame */

static void note_framed(const uint8_t *p)
{
    if (p[0] == 0x00 || p[0] == 0x44 || p[0] == 0x48 || (p[0] == 0x61 && p[1] == 0xFE)) return;
    if (p[0] == 0x61 && p[1] == 0x52 && (p[3] & 0x40)) {
        after_display_copy = 1;
        return;
    }
    if (p[0] == 0x61 && (p[1] == 0x47 || p[1] == 0x48)) { /* GXSetDrawSync: 0x48, then 0x47 */
        framed_token = (uint16_t)be16(p + 3);
        if (p[1] == 0x47) {
            token_ends_frame = after_display_copy;
            if (token_ends_frame) frame_end_before = frame_end, frame_end = ring_written;
            after_display_copy = 0; /* the token at the next frame's start (gpCheckBeginFrame) ends nothing */
        }
        return;
    }
    /* GXCopyDisp with a clear sets the depth and blend modes back after the copy: registers may follow
     * it, nothing else. */
    if (p[0] == 0x61) return;
    after_display_copy = 0;
}

/* The commonest commands the typed way completes, framed at once: a register write to the raster units
 * (0x61 and a word) or to the command processor (0x08, the register and a word), when the word completes
 * it; what typed_write, frame_command and note_framed do for them, without their way through. The raster
 * registers frame_command treats apart (the display copy, the tokens, the mask, a palette load) take
 * the usual way. A write to the transform unit (0x10, a word with the count and the address, the words)
 * takes two: its first word gives the quick way room for the rest but the last word's, and that one
 * frames it. */
static int typed_fast(uint32_t value, int count)
{
    uint32_t have = (uint32_t)(port_wg_quick.at - typed_bytes), reg = value >> 24, size;
    uint8_t *to;

    if (count != 4 || !port_wg_quick.typed) return 0;
    if (typed_bytes[0] == 0x10) {
        if (have == 1) {
            size = 5 + 4 * ((value >> 16) + 1);
            if (size > TYPED_BYTES) return 0;
            put_be32(typed_bytes + 1, value);
            port_wg_quick.at = typed_bytes + 5;
            port_wg_quick.room = size - 5 - 1;
            return 1;
        }
        size = 5 + 4 * ((uint32_t)be16(typed_bytes + 1) + 1);
        if (have < 5 || have + 4 != size) return 0;
        put_be32(typed_bytes + have, value);
        after_display_copy = 0;
        if (xf_same(be16(typed_bytes + 3), typed_bytes + 5, size / 4 - 1)) {
            port_wg_quick.dropped++;
        } else {
            to = ring_reserve(size);
            memcpy(to, typed_bytes, size);
            ring_commit(size);
        }
    } else if (have == 1 && typed_bytes[0] == 0x61) {
        if (reg == 0x52 || reg == 0x47 || reg == 0x48 || reg == 0xFE || reg == 0x65) return 0;
        if (bp_same(reg, value & 0xFFFFFF)) {
            port_wg_quick.dropped++;
        } else {
            framer_bp[reg] = (framer_bp[reg] & ~framer_mask) | (value & framer_mask);
            framer_bp_known[reg] |= framer_mask == 0xFFFFFF;
            framer_mask = 0xFFFFFF;
            if (reg == 0x59) framer_view_changes++;
            to = ring_reserve(5);
            to[0] = 0x61;
            put_be32(to + 1, value);
            ring_commit(5);
        }
    } else if (have == 2 && typed_bytes[0] == 0x08) {
        reg = typed_bytes[1];
        after_display_copy = 0;
        if (cp_same(reg, value)) {
            port_wg_quick.dropped++;
            port_wg_quick.at = typed_bytes;
            port_wg_quick.room = TYPED_ROOM;
            return 1;
        }
        switch (reg & 0xF0) {
        case 0x50: framer.vcd_lo = value; break;
        case 0x60: framer.vcd_hi = value; break;
        case 0x70: framer.vat_a[reg & 7] = value; break;
        case 0x80: framer.vat_b[reg & 7] = value; break;
        case 0x90: framer.vat_c[reg & 7] = value; break;
        case 0xA0: framer.array_base[reg & 15] = value; break;
        case 0xB0: framer.array_stride[reg & 15] = value & 0xFF; break;
        default: break;
        }
        to = ring_reserve(6);
        to[0] = 0x08;
        to[1] = (uint8_t)reg;
        put_be32(to + 2, value);
        ring_commit(6);
        after_display_copy = 0;
    } else {
        return 0;
    }
    port_wg_quick.typed_commands++;
    port_wg_quick.at = typed_bytes;
    port_wg_quick.room = TYPED_ROOM;
    return 1;
}

/* A draw that host code writes whole (port_host.h). When the typed way is open with nothing in it and the
 * draw's size is the one the framed registers give, it is written straight into the ring, after room for
 * its indexed data, which is collected when it is complete: the record frame_command would make, without
 * the bytes going through the pipe store by store. Otherwise it is written into a buffer that then goes
 * through the pipe as the game's own stores would (a display list being recorded, no drawing thread). */
static uint8_t *draw_ring, *draw_command, *draw_buffer;
static uint32_t draw_total, draw_size, draw_room;
static int draw_collected, draw_in_list; /* written straight into the display list being recorded (open_quick) */

/* Whole commands (port_host.h): framed one by one as typed_write frames them, when the typed way is open
 * with nothing in it; otherwise, or for what is not a whole command, through the pipe. */
void port_gx_write(const uint8_t *bytes, uint32_t count)
{
    uint32_t used, need;

    while (count && typed_open && port_wg_quick.typed && port_wg_quick.at == typed_bytes &&
           (bytes[0] < 0x80 || bytes[0] >= 0xC0) && (used = frame_command(bytes, count, &need)) != 0) {
        note_framed(bytes);
        port_wg_quick.typed_commands++;
        if (bytes[0] == 0x61 && (bytes[1] == 0x52 || bytes[1] == 0x47)) publish();
        bytes += used, count -= used;
    }
    if (count) port_wg_write(bytes, (int)count);
}

uint8_t *port_gx_draw_open(unsigned opcode, unsigned count, uint32_t bytes)
{
    uint8_t *to = NULL;
    uint32_t refs = 0;

    draw_ring = NULL;
    draw_collected = 0;
    draw_in_list = 0;
    draw_size = 3 + bytes;
    if (typed_open && port_wg_quick.typed && port_wg_quick.at == typed_bytes && count &&
        count * gfx_frame_vertex_size(&framer, opcode & 7) == bytes) {
        refs = count * gfx_frame_reference_size(&framer, opcode & 7);
        draw_total = (refs ? 5 + refs : 0) + draw_size;
        draw_ring = ring_reserve(draw_total);
    }
    if (draw_ring) {
        to = draw_ring;
        if (refs) {
            to[0] = KEPT_REFERENCES;
            put_be32(to + 1, refs);
            to += 5 + refs;
        }
    } else if (quick_list && !typed_open && port_wg_quick.room >= draw_size) {
        to = port_wg_quick.at;
        draw_in_list = 1;
    } else {
        if (draw_size > draw_room) {
            draw_room = draw_size * 2 + 0x1000;
            draw_buffer = realloc(draw_buffer, draw_room);
            if (!draw_buffer) port_fatal("GX: no memory for a draw");
        }
        to = draw_buffer;
    }
    to[0] = (uint8_t)opcode;
    to[1] = (uint8_t)(count >> 8);
    to[2] = (uint8_t)count;
    draw_command = to;
    return to + 3;
}

/* For a caller that knows what the draw reads by index (port_host.h). */
uint8_t *port_gx_draw_references(unsigned at, unsigned array, unsigned bytes, uint32_t base, uint32_t stride)
{
    if (!draw_ring || draw_command == draw_ring || framer.array_base[array] != base ||
        framer.array_stride[array] != stride || !gfx_frame_one_reference(&framer, draw_command[0] & 7, at, array, bytes)) {
        return NULL;
    }
    draw_collected = 1;
    return draw_ring + 5;
}

void port_gx_draw_close(void)
{
    if (draw_in_list) {
        port_wg_quick.at += draw_size;
        port_wg_quick.room -= draw_size;
        draw_in_list = 0;
        return;
    }
    if (!draw_ring) {
        port_wg_write(draw_command, (int)draw_size);
        return;
    }
    if (draw_command != draw_ring && !draw_collected) {
        gfx_frame_collect(&framer, draw_command[0] & 7, be16(draw_command + 1), draw_command + 3, draw_ring + 5);
    }
    ring_commit(draw_total);
    after_display_copy = 0; /* note_framed, for a draw */
    port_wg_quick.typed_commands++;
    draw_ring = NULL;
}

/* A draw opened and not wanted after all (port_host.h): nothing of it was handed over. */
void port_gx_draw_cancel(void)
{
    draw_ring = NULL;
    draw_in_list = 0;
}

/* The pipe feeds the graphics processor again after a display list was recorded, and nothing has been written since:
 * the typed way opened now, as record() and open_quick do at the next write, so that host code asking whether it may
 * write the ring itself does not go the faithful way for want of one (the first model after each list recorded went
 * so). SOAL_GX_REOPEN=0: not. */
static __attribute__((noinline)) void typed_reopen(void)
{
    static int on = -1;
    /* (while a list is recorded the link is off: that first) */
    if (!(be16(CP_CONTROL) & 0x10) || typed_open || shown == 0xFFFFFFFFu || !started || !linked_once || direct <= 0 ||
        pipe_count != pipe_start) return;
    /* what came the quick way since the last write: into the list (the end of GXEndDisplayList's flush), counted as
     * port_wg_write does; into the pipe, nothing */
    if (!quick_list && port_wg_quick.at != pipe_bytes + pipe_count) return;
    if (on < 0) on = port_setting_number("SOAL_GX_REOPEN", 1) != 0;
    if (!on) return;
    if (quick_list) list_written += (uint32_t)(port_wg_quick.at - quick_list);
    list_ended();
    open_quick();
}

/* Widgets of the game's own screens anchored to the picture's edges (gfx.h, gfx_anchor): the flat draws between this
 * and the next call move toward the left (percent -100) or the right (100) edge of a picture wider than the console's
 * 4:3, by that share of the width it adds on a side, and may reach past the 4:3. The game's code calls it around a
 * widget's drawing (src/game/battle/b_hud.c), 0 at the end. A call that finds the typed way closed is not sent (the
 * widget stays where the console put it; an end not sent ends with the frame) and counted. */
int gfx_anchor;
static uint32_t anchors_sent, anchors_unsent;
static int hud_current; /* the game thread's: the last anchor asked for (port_hud_current: text queued under it) */

int port_hud_current(void)
{
    return hud_current;
}

void port_hud_anchor(int percent)
{
    uint8_t *to;
    if (percent < -100) percent = -100;
    if (percent > 100) percent = 100;
    hud_current = percent;
    to = port_gx_native_open(2);
    if (!to) {
        anchors_unsent++;
        return;
    }
    to[0] = HUD_ANCHOR, to[1] = (uint8_t)(int8_t)percent;
    port_gx_native_close(2);
    anchors_sent++;
    if ((anchors_sent & 0xFFFF) == 0) {
        port_log("HUD anchors: %lu sent, %lu not (the typed way closed)", (unsigned long)anchors_sent,
                 (unsigned long)anchors_unsent);
    }
}

/* What port_hud_anchor(percent) moves a widget by, in the console's pixels, for game code that draws something
 * between an anchored widget and a place where the console puts it (a line from a panel to an actor): 0 on the PC. */
int port_hud_shift(int percent)
{
    float shift = (float)percent * 0.01f * port_nm_cull_wide;
    return (int)(shift < 0.0f ? shift - 0.5f : shift + 0.5f);
}

/* A command of this program's own that host code writes whole (ninja_native.h): straight into the ring,
 * where port_gx_draw_open would put a draw. */
int port_gx_native_ready(void)
{
    if (!typed_open) typed_reopen();
    return typed_open && port_wg_quick.typed && port_wg_quick.at == typed_bytes;
}

uint8_t *port_gx_native_open(uint32_t bytes)
{
    return port_gx_native_ready() ? ring_reserve(bytes) : NULL;
}

void port_gx_native_close(uint32_t bytes)
{
    ring_commit(bytes);
    after_display_copy = 0; /* note_framed, for a draw */
    port_wg_quick.typed_commands++;
}

/* Register writes that host code computed instead of making GX calls (port_gx_state.h): what typed_fast does for
 * each, in one reservation of the ring. Only when the typed way is open with nothing in it and no mask write waits
 * (framer_mask), as for the GX library's own writes there. */
int port_gx_registers_ready(void)
{
    return port_gx_native_ready() && framer_mask == 0xFFFFFF;
}

/* (above, list_number) */
uint32_t port_gx_memo_epoch(void)
{
    if (framer_mask != 0xFFFFFF) return 0xFFFFFFFFu;
    if (typed_open && port_wg_quick.typed && port_wg_quick.at == typed_bytes) return list_epoch & 0x7FFFFFFFu;
    if (!(be16(CP_CONTROL) & 0x10)) {
        return started && linked_once && be32(PI_FIFO_WRITE) == shown ? 0x80000000u | (list_number & 0x7FFFFFFFu)
                                                                        : 0xFFFFFFFFu;
    }
    return port_gx_native_ready() ? list_epoch & 0x7FFFFFFFu : 0xFFFFFFFFu;
}

/* nm_state.c's NM_STATE: the stream the drawing thread's last one came in. The ring's changes when a display list is
 * framed into it (it may hold one); a list being recorded has its own number. */
uint32_t port_gx_native_context(void)
{
    if (port_gx_native_ready()) return list_epoch & 0x7FFFFFFFu;
    return 0x80000000u | (list_number & 0x7FFFFFFFu);
}

int port_gx_register_file(unsigned int *bp, unsigned int *xf)
{
    unsigned i;

    for (i = 0; i < 256; i++) bp[i] = threaded ? framer_bp[i] : gfx.bp[i];
    for (i = 0; i < 0x80; i++) xf[i] = threaded ? framer_xf[0x800 + i] : gfx.xf_register[i];
    return (be16(CP_CONTROL) & 0x10) != 0;
}

void port_gx_registers(const PortGxRegister *r, unsigned count)
{
    uint8_t *start, *to, word[4];
    uint32_t bytes = 0;
    unsigned i;

    for (i = 0; i < count; i++) bytes += r[i].unit == 0x61 ? 5 : r[i].unit == 0x10 ? 9 : 6;
    start = to = ring_reserve(bytes);
    if (!start) port_fatal("GX: register writes larger than the ring");
    for (i = 0; i < count; i++, r++) {
        if (r->unit == 0x61) {
            unsigned reg = r->value >> 24;
            if (bp_same(reg, r->value & 0xFFFFFF)) {
                port_wg_quick.dropped++;
                continue;
            }
            framer_bp[reg] = r->value & 0xFFFFFF;
            framer_bp_known[reg] = 1;
            if (reg == 0x59) framer_view_changes++;
            to[0] = 0x61;
            put_be32(to + 1, r->value);
            to += 5;
        } else if (r->unit == 0x10) {
            put_be32(word, r->value);
            if (xf_same(r->address, word, 1)) {
                port_wg_quick.dropped++;
                continue;
            }
            to[0] = 0x10;
            put_be32(to + 1, r->address);
            memcpy(to + 5, word, 4);
            to += 9;
        } else {
            unsigned reg = r->cp;
            if (cp_same(reg, r->value)) {
                port_wg_quick.dropped++;
                continue;
            }
            switch (reg & 0xF0) {
            case 0x50: framer.vcd_lo = r->value; break;
            case 0x60: framer.vcd_hi = r->value; break;
            case 0x70: framer.vat_a[reg & 7] = r->value; break;
            case 0x80: framer.vat_b[reg & 7] = r->value; break;
            case 0x90: framer.vat_c[reg & 7] = r->value; break;
            case 0xA0: framer.array_base[reg & 15] = r->value; break;
            case 0xB0: framer.array_stride[reg & 15] = r->value & 0xFF; break;
            default: break;
            }
            to[0] = 0x08;
            to[1] = (uint8_t)reg;
            put_be32(to + 2, r->value);
            to += 6;
        }
        port_wg_quick.typed_commands++;
    }
    if (to != start) {
        ring_commit((uint32_t)(to - start));
        after_display_copy = 0;
    }
}

int port_gx_recording(void)
{
    return started && linked_once && !(be16(CP_CONTROL) & 0x10) && framer_mask == 0xFFFFFF;
}

/* GXFlush's 32 bytes of zeros push the console's write-gather pipe out to the graphics processor. While the pipe
 * feeds the graphics processor here they are nothing but 32 commands to frame (some thousand a frame): left out
 * (SOAL_GX_FLUSH_PADDING=1 keeps them). Written while a display list is recorded (or the pipe is redirected into
 * memory), where they move the write pointer that gives the list's size. */
int port_gx_flush_padding(void)
{
    static int on = -1;
    if (!started || !linked_once || !(be16(CP_CONTROL) & 0x10)) return 1;
    if (on < 0) on = port_setting_number("SOAL_GX_FLUSH_PADDING", 0) != 0;
    return on;
}

/* A display list being recorded that only frame_command will read when it is called (the lists' own commands of
 * ninja_native.h: NM_LIST_DRAW): the commands framed on the game thread as they are written. */
int port_gx_list_natives(void)
{
    return threaded && direct > 0 && port_gx_recording();
}

/* Host code's question before writing commands of its own, in one call (the walk asks it some thousands of times a
 * frame): 1 when it may write the ring itself now (port_gx_native_ready), else 2 when a display list is recorded whose
 * commands of its own are framed when it is called (port_gx_list_natives), else 0. */
int port_gx_native_way(void)
{
    unsigned control = be16(CP_CONTROL);
    if (!typed_open && (control & 0x10)) typed_reopen(); /* (it does nothing while a list is recorded) */
    if (typed_open && port_wg_quick.typed && port_wg_quick.at == typed_bytes) return 1;
    if ((control & 0x10) || framer_mask != 0xFFFFFF) return 0;
    if (!list_way_ok) list_way_ok = threaded && direct > 0 && started && linked_once;
    return list_way_ok ? 2 : 0;
}

void port_gx_registers_list(const PortGxRegister *r, unsigned count)
{
    uint8_t bytes[9 * 200], *to = bytes, *start = bytes;
    unsigned i;

    if (count > 200) port_fatal("GX: too many register writes for a display list");
    /* straight into the list when the quick way leads there with room for all of them (open_quick) */
    if (quick_list && !typed_open && port_wg_quick.room >= 9 * count) start = to = port_wg_quick.at;
    for (i = 0; i < count; i++, r++) {
        if (r->unit == 0x61) {
            to[0] = 0x61;
            put_be32(to + 1, r->value);
            to += 5;
        } else if (r->unit == 0x10) {
            to[0] = 0x10;
            put_be32(to + 1, r->address);
            put_be32(to + 5, r->value);
            to += 9;
        } else {
            to[0] = 0x08;
            to[1] = r->cp;
            put_be32(to + 2, r->value);
            to += 6;
        }
    }
    if (start != bytes) {
        port_wg_quick.room -= (uint32_t)(to - start);
        port_wg_quick.at = to;
    } else if (to != bytes) {
        port_wg_write(bytes, (int)(to - bytes));
    }
}

/* Bytes of host code's own for the display list being recorded (ninja_native.h: NM_LIST_DRAW, NM_STATE): straight in
 * through the quick way when it leads there with room, as port_gx_registers_list writes, else as the pipe's bytes. */
void port_gx_list_write(const uint8_t *bytes, uint32_t count)
{
    if (quick_list && !typed_open && port_wg_quick.room >= count) {
        memcpy(port_wg_quick.at, bytes, count);
        port_wg_quick.at += count;
        port_wg_quick.room -= count;
        return;
    }
    port_wg_write(bytes, (int)count);
}

static void wait_until_read(uint32_t count)
{
    publish();
    if ((int32_t)(load_acquire(&ring_read) - count) >= 0) return;
    port_time_push(PORT_TIME_GX_WAIT);
    while ((int32_t)(load_acquire(&ring_read) - count) < 0) wait_pause();
    port_time_pop();
}

/* For memory the game writes again and again for its draws to read (the letters' textures, font_port.c): how far the
 * ring is written now, and the wait until the drawing thread has read that far. What the ring no longer holds has been
 * read, however long ago it was. */
uint32_t gfx_fifo_mark(void) { return ring_written; }

void gfx_fifo_wait(uint32_t mark)
{
    if (threaded && !on_drawing_thread && ring_written - mark <= RING_BYTES) wait_until_read(mark);
}

/* The drawing thread: executes what the ring holds, until gfx_fifo_stop. */
static void drawing_thread(void)
{
    uint32_t r = 0;

    on_drawing_thread = 1;
    start_drawing();
    for (;;) {
        uint32_t w = load_acquire(&ring_published);
        if (r == w) {
            if (load_acquire(&drawing_stop)) break;
            port_time_push(PORT_TIME_PACE); /* idle */
            port_sys_pause();
            port_time_pop();
            continue;
        }
        while (r != w) {
            uint32_t at = r & RING_MASK, need = 0, used;
            if (ring[at] == RING_WRAP) {
                r += RING_BYTES - at;
                store_release(&ring_read, r);
                continue;
            }
            used = command(ring + at, RING_BYTES - at, &need);
            if (!used) port_fatal("GX: a command cut short in the ring (opcode %02X)", ring[at]);
            port_count(PORT_COUNT_COMMANDS, 1);
            r += used;
            /* The data of KEPT_REFERENCES is read by the draw after it: not handed back before that. */
            if (ring[at] != KEPT_REFERENCES) store_release(&ring_read, r);
        }
    }
    store_release(&drawing_stopped, 1);
}

void gfx_fifo_stop(void)
{
    if (!threaded || on_drawing_thread) return;
    drain();
    store_release(&drawing_stop, 1);
    while (!load_acquire(&drawing_stopped)) port_sys_pause();
    threaded = 0;
    list_way_ok = 0;
}

/* -- the SDK functions that wait for the processor or read it back ---------------------------------- */

/* The SDK waits here for the "draw done" interrupt; the stream has been executed already. */
void GXWaitDrawDone(void) { drain(); }

/* Removed by the source filter (hand-written assembly in GXInit.c): the pipe is always drained. */
int IsWriteGatherBufferEmpty(void) { return 1; }

/* The game writes a token after a frame's commands and spins until it reads it back (gp_check.c,
 * gpCheckWaitDrawSyncOrAbortFrame). GXSetDrawSync is the SDK's; the token comes back from the stream.
 * With the drawing thread, as "a frame ahead" above says. */
uint16_t GXReadDrawSync(void)
{
    static uint32_t answered[2];
    if (!threaded) return draw_sync_token;
    if (ahead && token_ends_frame) wait_until_read(frame_end_before);
    else drain();
    if (++answered[ahead && token_ends_frame] % 600 == 0 && port_trace("gx")) {
        port_log("GX: tokens answered a frame ahead %u, after everything was drawn %u", answered[1], answered[0]);
    }
    return framed_token;
}

/* Five GXBool outputs: FIFO over the high mark, under the low mark, read idle, command idle,
 * breakpoint reached. An idle processor with an empty FIFO. */
void GXGetGPStatus(uint8_t *over_high, uint8_t *under_low, uint8_t *read_idle, uint8_t *command_idle,
                   uint8_t *breakpoint)
{
    *over_high = 0;
    *under_low = 1;
    *read_idle = 1;
    *command_idle = 1;
    *breakpoint = 0;
}

void GXPeekZ(uint16_t x, uint16_t y, void *depth)
{
    drain();
    if (gfx.gl) gfx_gl_read(x, y, 1, 1, 1);
    put_be32(depth, x < EFB_WIDTH && y < EFB_HEIGHT ? gfx.depth[y * EFB_WIDTH + x] : 0x00FFFFFF);
}

void GXPeekARGB(uint16_t x, uint16_t y, void *color)
{
    uint32_t pixel;
    uint8_t *out = color;

    drain();
    if (gfx.gl) gfx_gl_read(x, y, 1, 1, 0);
    pixel = x < EFB_WIDTH && y < EFB_HEIGHT ? gfx.color[y * EFB_WIDTH + x] : 0;

    out[0] = (uint8_t)(pixel >> 24);
    out[1] = (uint8_t)pixel;
    out[2] = (uint8_t)(pixel >> 8);
    out[3] = (uint8_t)(pixel >> 16);
}
