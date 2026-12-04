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
    if (port_setting_number("SOAL_RENDER", 0) || (port_live_open() && !port_fast)) return 1;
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
        }
        gfx.xf_memory[address] = value;
    } else if (address >= 0x1000 && address < 0x1080) {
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
        gfx_copy_to_texture(gfx.bp[0x4B] << 5, left, top, width, height, format, control >> 15 & 1,
                            control >> 9 & 1, (gfx.bp[0x43] & 7) == 3, (gfx.bp[0x4D] & 0x3FF) * 32);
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
    value = (gfx.bp[reg] & ~gfx.bp_mask) | (value & gfx.bp_mask);
    gfx.bp_mask = 0xFFFFFF;
    if (gfx.bp[reg] != value) gfx.state_changed = 1;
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

static int record(const uint8_t *bytes, int count)
{
    uint32_t top, i;

    if (be16(CP_CONTROL) & 0x10) {
        if (!linked_once || shown != 0xFFFFFFFFu) {
            if (shown != 0xFFFFFFFFu && !gfx.skip_drawing && port_trace("draw")) {
                port_log("GX: display list recorded: %u bytes at %08X", list_written, list_start);
            }
            shown = 0xFFFFFFFFu;
        }
        linked_once = 1;
        return 0;
    }
    if (!linked_once) return 0; /* before GXInit has set the FIFO up */
    if (be32(PI_FIFO_WRITE) != shown) { /* a new list: GXSetCPUFifo has set the write pointer */
        list_start = be32(PI_FIFO_WRITE) & 0x03FFFFE0u;
        list_written = 0;
    }
    top = (be32(PI_FIFO_TOP) & 0x03FFFFFFu) + 4;
    {
        /* the whole write at once when all of it lands below the top in RAM, as byte by byte */
        uint8_t *target = list_start + list_written + (uint32_t)count <= top
                              ? (uint8_t *)gfx_ram(0x80000000u + list_start + list_written, (uint32_t)count) : NULL;
        if (target) {
            for (i = 0; i < (uint32_t)count; i++) target[i] = bytes[i];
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

/* The typed way (SOAL_GX_DIRECT, with the drawing thread): between commands, while the pipe feeds the
 * graphics processor, the quick way leads into typed_bytes instead of the pipe, one byte at first (the
 * opcode), then as far as the byte before the command is complete. The write that completes it frames it
 * there and then (frame_command), without the pipe's bookkeeping, record() or open_quick: most commands
 * take one call here instead of two or three. A draw goes on in the pipe from its first bytes. becc_rt.c
 * closes the typed way (port_wg_quick.typed) with the quick way when the game writes the command
 * processor's or the processor interface's registers; what it held then goes to the pipe. */
#define TYPED_BYTES 512
static uint8_t typed_bytes[TYPED_BYTES];
static int direct = -1; /* SOAL_GX_DIRECT */
static int typed_open;  /* the quick way leads into typed_bytes */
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
            port_wg_quick.room = 1;
            return;
        }
        if (shown == 0xFFFFFFFFu && have + 1 < pipe_need) {
            room = pipe_need - have - 1;
            if (room > sizeof pipe_bytes - pipe_count) room = (uint32_t)(sizeof pipe_bytes - pipe_count);
        }
    } else if (shown == be32(PI_FIFO_WRITE)) { /* recording, and no new list since the last write */
        uint32_t at = list_start + list_written, top = (be32(PI_FIFO_TOP) & 0x03FFFFFFu) + 4;
        uint8_t *target;
        room = 31 - (list_written & 31);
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

/* A store of 1, 2 or 4 bytes to the pipe that did not fit the quick way, the value's bytes taken from
 * the most significant. */
void port_wg_store(uint32_t value, int count)
{
    uint8_t bytes[4];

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
                port_wg_quick.room = 1;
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
static uint32_t framer_bp[256], framer_mask = 0xFFFFFF;

static uint32_t load_acquire(const uint32_t *p) { return __atomic_load_n(p, __ATOMIC_ACQUIRE); }
static void store_release(uint32_t *p, uint32_t value) { __atomic_store_n(p, value, __ATOMIC_RELEASE); }

/* Everything framed, to the drawing thread. With SOAL_GX_DIRECT the ring is handed over a kilobyte at a
 * time, at the frame's end and before every wait for the drawing thread, not after every command: each
 * handing over is a barrier between the cores. */
static void publish(void)
{
    if (ring_handed != ring_written) store_release(&ring_published, ring_handed = ring_written);
}

/* The framing thread waits until the drawing thread has executed everything handed over. */
static void drain(void)
{
    if (!threaded || on_drawing_thread) return;
    publish();
    if (load_acquire(&ring_read) == ring_written) return;
    port_time_push(PORT_TIME_GX_WAIT);
    while (load_acquire(&ring_read) != ring_written) port_sys_pause();
    port_time_pop();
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
        while (RING_BYTES - (ring_written - (ring_seen = load_acquire(&ring_read))) < need) port_sys_pause();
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

static void frame_list(uint32_t address, uint32_t size)
{
    const uint8_t *list = gfx_ram(address, size);
    uint32_t at = 0, need = 0;

    if (!list) {
        port_log("GX: display list outside RAM (%08X, %u bytes)", address, size);
        return;
    }
    static const uint8_t begin[2] = {LIST_MARK, 1}, end[2] = {LIST_MARK, 0};

    emit(begin, 2);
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
        if (source) {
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
            framer_bp[reg] = (framer_bp[reg] & ~framer_mask) | (value & framer_mask);
            framer_mask = 0xFFFFFF;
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

static void wait_until_read(uint32_t count)
{
    publish();
    if ((int32_t)(load_acquire(&ring_read) - count) >= 0) return;
    port_time_push(PORT_TIME_GX_WAIT);
    while ((int32_t)(load_acquire(&ring_read) - count) < 0) port_sys_pause();
    port_time_pop();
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
