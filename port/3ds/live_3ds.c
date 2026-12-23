/* The port run live on a New 3DS: the picture on the top screen (gfx_pica.c), the sound through the DSP
 * (ndsp), the console's buttons, and the retraces at the console's pace. Built by build_arm.py --3ds in
 * place of port/host/live.c, whose functions (port_host.h) it implements.
 *
 * As on the PC, SOAL_WINDOW=1 or 0 asks for the live run or forbids it; unset, a run that is not scripted
 * (no SOAL_FRAMES, SOAL_DUMP, SOAL_VIDEO or SOAL_WAV) is live. Sound needs the DSP's firmware, which
 * homebrew finds in sdmc:/3ds/dspfirm.cdc (dumped from the console by DSP1); without it the run is
 * silent. SOAL_MUTE=1 keeps it silent anyway.
 *
 * Buttons by their names: A, B, X, Y, START; L and R are L and R; ZL and ZR are Z; the control pad is the
 * control pad; the circle pad is the main stick; the C stick of a New 3DS is the C stick, at full tilt.
 * SELECT and START together end the run (sys_3ds.c). The touch screen, which the game does not use, shows a
 * picture (screens_3ds.c). L, R and START together open the debug menu over the picture on the top screen
 * (below); START does not reach the game while L and R are both held. */
#include <3ds.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"
#include "bottom_map.h"

#define TICKS_PER_SECOND 268111856ull
#define TICKS_PER_RETRACE (TICKS_PER_SECOND * 1001 / 60000)
#define SOUND_BUFFERS_MOST 24
#define SOUND_SPACE 6400 /* frames, 200 ms: the buffers all queued */

void gfx_pica_close(void);
void gfx_fifo_stop(void); /* port/host/gfx_fifo.c */
void gfx_pica_picture_width(int width);
int gfx_pica_picture_width_now(void);
int gfx_pica_wide(int on);
int gfx_pica_wide_now(void);
int port_font_on(void);       /* port/host/font_port.c: the port's letters (1) or the game's */
void port_font_set(int on);
void port_3ds_remote_pad(PortPad *pad);
extern int port_3ds_fps; /* screens_3ds.c: the frames a second shown */

static int live = -1, sound_on, filling = -1;
static unsigned filled;
static ndspWaveBuf waves[SOUND_BUFFERS_MOST];
static int sound_buffers = 20;
static unsigned sound_frames = 320; /* SOAL_SOUND_FRAMES */
static int16_t *sound;
static u64 due;

/* The game's retraces kept on the top screen's own (SOAL_PACE_VBLANK, default 0). Counted by the system tick, a retrace
 * is a 59.94th of a second and the game's frames begin at any moment of the screen's refresh (59.83 a second, drifting
 * against it). With this setting each retrace waits for the screen's next VBlank, counted by a thread of its own that
 * waits for GSP's event (a callback set by gspSetEventCallback was never called), so a frame begins just after one.
 * Tried for the frames 35 to 50 ms apart while the camera turned in the ship's first room (2026-12-18): no change, the
 * game thread was late there. Not shown to help; kept as a setting. A VBlank that does not come within three refreshes
 * of its time is not waited for. */
#define TICKS_PER_VBLANK (TICKS_PER_SECOND * 10000 / 598261) /* the top screen's refresh, 59.8261 a second */
static int pace_vblank;
static volatile u32 vblanks;
static volatile u64 vblank_at; /* the system tick at the last */
static u32 due_vblank;

static void vblank_main(void *unused)
{
    (void)unused;
    for (;;) {
        gspWaitForVBlank0();
        vblank_at = svcGetSystemTick();
        __atomic_store_n(&vblanks, vblanks + 1, __ATOMIC_RELEASE);
    }
}

/* No retraces to catch up on (the start, after a pause). */
static void pace_reset(void)
{
    due = svcGetSystemTick();
    due_vblank = __atomic_load_n(&vblanks, __ATOMIC_ACQUIRE);
}

/* Until the VBlank of this retrace; far behind (a quarter of a second), its count moves on. The sound's interrupts are
 * delivered meanwhile as in port_live_frame's other way. */
static void pace_wait_vblank(void)
{
    u32 seen = __atomic_load_n(&vblanks, __ATOMIC_ACQUIRE);

    due_vblank++;
    if ((s32)(seen - due_vblank) > 15) due_vblank = seen - 15;
    while ((s32)(seen - due_vblank) < 0) {
        u64 now, expect = vblank_at + (u64)(due_vblank - seen) * TICKS_PER_VBLANK, ns = 250000;
        if (port_sound_ready) port_sound_deliver();
        now = svcGetSystemTick();
        seen = __atomic_load_n(&vblanks, __ATOMIC_ACQUIRE);
        if ((s32)(seen - due_vblank) >= 0) break;
        if (now > expect + 3 * TICKS_PER_VBLANK) { /* none comes (the screens off?): the tick's way for this one */
            due_vblank = seen;
            break;
        }
        if (expect > now + TICKS_PER_SECOND / 2000) ns = (expect - now) * 1000000000ull / TICKS_PER_SECOND;
        if (ns > 20000000) ns = 20000000;
        port_time_push(PORT_TIME_PACE);
        port_sys_sound_mixed_wait(ns);
        port_time_pop();
        seen = __atomic_load_n(&vblanks, __ATOMIC_ACQUIRE);
    }
}

/* The sound's way out, counted for the status (remote_3ds.c) and the log (every 600 retraces), by the game's thread:
 * the buffers given to the DSP; of them, those given when it had nothing left to play (it had run dry: the speakers
 * silent from the moment the last one ended) and that silence in all, in microseconds; the frames dropped because
 * every buffer was queued; and how much the DSP still had to play as each buffer was given, by ranges: nothing, to
 * 25 ms, to 50, to 100, more. */
enum { SO_BUFFERS, SO_DRY, SO_SILENT_US, SO_DROPPED, SO_AHEAD, SO_COUNTS = SO_AHEAD + 5 };
uint32_t port_3ds_sound_out[SO_COUNTS] __attribute__((aligned(32)));
static u64 sound_end; /* when the DSP will have played all it was given, by the system's tick */

/* What the DSP still has to play, in frames: the buffers queued and the rest of the one playing. */
static unsigned sound_queued(void)
{
    unsigned total = 0;
    int k;

    for (k = 0; k < sound_buffers; k++) {
        if (waves[k].status == NDSP_WBUF_QUEUED) total += sound_frames;
        else if (waves[k].status == NDSP_WBUF_PLAYING) {
            u32 at = ndspChnGetSamplePos(0);
            total += at < sound_frames ? sound_frames - at : 0;
        }
    }
    return total;
}

/* A buffer is given to the DSP: counted. */
static void sound_given(void)
{
    u64 now = svcGetSystemTick();
    unsigned queued = sound_queued(), ms = queued / 32, range;

    port_3ds_sound_out[SO_BUFFERS]++;
    if (!queued && sound_end) {
        static unsigned logged;
        uint32_t us = now > sound_end ? (uint32_t)((now - sound_end) * 1000000 / TICKS_PER_SECOND) : 0;
        port_3ds_sound_out[SO_DRY]++;
        port_3ds_sound_out[SO_SILENT_US] += us;
        if (logged < 100 && (us >= 20000 || logged < 30) && port_setting_number("SOAL_SOUND_LOG", 1)) {
            logged++;
            port_log("sound: the DSP ran dry, silent %.1f ms before retrace %u (%u blocks due and not played)", us / 1000.0,
                     port_frame, (unsigned)(port_sound_blocks[PORT_SOUND_DUE] - port_sound_blocks[PORT_SOUND_PLAYED]));
        }
    }
    range = !queued ? 0 : ms < 25 ? 1 : ms < 50 ? 2 : ms < 100 ? 3 : 4;
    port_3ds_sound_out[SO_AHEAD + range]++;
    sound_end = now + (u64)(queued + sound_frames) * TICKS_PER_SECOND / 32000;
}

/* The sound's clock (sound.c): SOAL_SOUND_CLOCK=1, the default, gives the mixer as many blocks at each retrace as
 * keep SOAL_SOUND_AHEAD ms (default 80) on their way to the speakers (queued on the DSP, in the buffer being
 * filled, due and not yet mixed or played), so that the sound goes on at the DSP's pace whatever the game's; 0 lets
 * the retraces keep the time as on the PC (a video frame's sound each), which repeats exactly but runs dry whenever
 * the game is slower than 59.94 retraces a second. */
static int sound_clock = -1;
static unsigned sound_ahead; /* frames */

int port_live_sound_blocks(unsigned pending)
{
    unsigned level;

    if (!port_live_open() || !sound_on || port_fast) return -1;
    if (sound_clock < 0) {
        long ms = port_setting_number("SOAL_SOUND_AHEAD", 80);
        sound_clock = port_setting_number("SOAL_SOUND_CLOCK", 1) != 0;
        sound_ahead = (unsigned)(ms < 10 ? 10 : ms > 200 ? 200 : ms) * 32;
        port_log("the sound's time kept by %s", sound_clock ? "the speakers (SOAL_SOUND_CLOCK)" : "the retraces");
    }
    if (!sound_clock) return -1;
    level = sound_queued() + (filling >= 0 ? filled : 0) + pending * 160;
    return level >= sound_ahead ? 0 : (int)((sound_ahead - level + 159) / 160);
}

/* Every 600 retraces, the log's line of the sound's way out since the last. */
static void sound_log(void)
{
    static uint32_t last[SO_COUNTS], last_blocks[PORT_SOUND_COUNTS], last_frame;
    uint32_t now[SO_COUNTS], blocks[PORT_SOUND_COUNTS], d[SO_COUNTS];
    unsigned retraces = port_frame - last_frame;
    int k;

    memcpy(now, port_3ds_sound_out, sizeof now);
    memcpy(blocks, port_sound_blocks, sizeof blocks);
    for (k = 0; k < SO_COUNTS; k++) d[k] = now[k] - last[k];
    if (retraces) {
        port_log("sound, retraces %u-%u: blocks due %lu, played %lu, behind %.1f a retrace (at most %lu); out: %lu buffers, "
                 "dry %lu times, silent %lu ms, %lu frames dropped; ahead at a buffer: nothing %lu, to 25 ms %lu, to 50 "
                 "%lu, to 100 %lu, more %lu", last_frame, port_frame,
                 (unsigned long)(blocks[PORT_SOUND_DUE] - last_blocks[PORT_SOUND_DUE]),
                 (unsigned long)(blocks[PORT_SOUND_PLAYED] - last_blocks[PORT_SOUND_PLAYED]),
                 (double)(blocks[PORT_SOUND_BEHIND] - last_blocks[PORT_SOUND_BEHIND]) / retraces,
                 (unsigned long)blocks[PORT_SOUND_BEHIND_MOST], (unsigned long)d[SO_BUFFERS], (unsigned long)d[SO_DRY],
                 (unsigned long)d[SO_SILENT_US] / 1000, (unsigned long)d[SO_DROPPED], (unsigned long)d[SO_AHEAD],
                 (unsigned long)d[SO_AHEAD + 1], (unsigned long)d[SO_AHEAD + 2], (unsigned long)d[SO_AHEAD + 3],
                 (unsigned long)d[SO_AHEAD + 4]);
    }
    port_sound_blocks[PORT_SOUND_BEHIND_MOST] = 0;
    memcpy(last, now, sizeof last);
    memcpy(last_blocks, blocks, sizeof last_blocks);
    last_frame = port_frame;
}

/* Every 600 retraces, the pace since the last: retraces a second, the frames shown by the time since the one before
 * (gfx_pica.c), and the game's thread's time a retrace: its work and what it waited for (the drawing thread, the
 * mix, the disc), and the drawing thread's idle time, to find where the frame rate drops and why. */
extern uint32_t gfx_pica_gaps[4];
void port_3ds_time_spent(int thread, uint64_t out[PORT_TIME_KINDS]); /* sys_3ds.c */

static void pace_log(void)
{
    static uint32_t last_gaps[4], last_frame;
    static uint64_t last_game[PORT_TIME_KINDS], last_draw[PORT_TIME_KINDS];
    static u64 last_tick;
    uint64_t game[PORT_TIME_KINDS], draw[PORT_TIME_KINDS], work = 0;
    uint32_t gaps[4];
    u64 now = svcGetSystemTick();
    double ms = 1000.0 / TICKS_PER_SECOND / (port_frame > last_frame ? port_frame - last_frame : 1);
    int k;

    for (k = 0; k < 4; k++) gaps[k] = __atomic_load_n(&gfx_pica_gaps[k], __ATOMIC_RELAXED);
    port_3ds_time_spent(0, game);
    port_3ds_time_spent(1, draw);
    for (k = 0; k < PORT_TIME_KINDS; k++) {
        if (k != PORT_TIME_PACE && k != PORT_TIME_GX_WAIT && k != PORT_TIME_SOUND && k != PORT_TIME_IO_WAIT) {
            work += game[k] - last_game[k];
        }
    }
    if (last_tick && now > last_tick) {
        port_log("pace, retraces %u-%u: %.1f retraces a second; frames apart: to 35 ms %lu, to 51 %lu, to 68 %lu, more %lu; "
                 "game thread a retrace: work %.1f ms, waiting for the drawing thread %.1f, the mix %.1f, the disc %.1f; "
                 "drawing thread idle %.1f", last_frame, port_frame,
                 (port_frame - last_frame) * (double)TICKS_PER_SECOND / (now - last_tick),
                 (unsigned long)(gaps[0] - last_gaps[0]), (unsigned long)(gaps[1] - last_gaps[1]),
                 (unsigned long)(gaps[2] - last_gaps[2]), (unsigned long)(gaps[3] - last_gaps[3]), work * ms,
                 (game[PORT_TIME_GX_WAIT] - last_game[PORT_TIME_GX_WAIT]) * ms,
                 (game[PORT_TIME_SOUND] - last_game[PORT_TIME_SOUND]) * ms,
                 (game[PORT_TIME_IO_WAIT] - last_game[PORT_TIME_IO_WAIT]) * ms,
                 (draw[PORT_TIME_PACE] - last_draw[PORT_TIME_PACE]) * ms);
    }
    memcpy(last_gaps, gaps, sizeof gaps);
    memcpy(last_game, game, sizeof game);
    memcpy(last_draw, draw, sizeof draw);
    last_frame = port_frame, last_tick = now;
}

static void open_sound(void)
{
    float mix[12];
    int k;

    if (port_setting_number("SOAL_MUTE", 0)) return;
    if (ndspInit() != 0) {
        port_log("no sound: the DSP does not start (is sdmc:/3ds/dspfirm.cdc there?)");
        return;
    }
    /* Buffers of SOAL_SOUND_FRAMES (320 by default, 10 ms; 800 the earlier 25 ms), 200 ms of them in all. */
    sound_frames = (unsigned)port_setting_number("SOAL_SOUND_FRAMES", 320);
    if (sound_frames < SOUND_SPACE / SOUND_BUFFERS_MOST) sound_frames = SOUND_SPACE / SOUND_BUFFERS_MOST;
    if (sound_frames > SOUND_SPACE / 4) sound_frames = SOUND_SPACE / 4;
    sound_buffers = (int)(SOUND_SPACE / sound_frames);
    sound = linearAlloc(sound_buffers * sound_frames * 4);
    if (!sound) {
        port_log("no sound: no linear memory for its buffers");
        ndspExit();
        return;
    }
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(0);
    ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
    ndspChnSetRate(0, 32000.0f);
    ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
    memset(mix, 0, sizeof mix);
    mix[0] = mix[1] = 1.0f; /* left to the left, right to the right */
    ndspChnSetMix(0, mix);
    memset(waves, 0, sizeof waves);
    for (k = 0; k < sound_buffers; k++) {
        waves[k].data_vaddr = sound + k * sound_frames * 2;
        waves[k].nsamples = sound_frames;
    }
    sound_on = 1;
    port_log("sound through the DSP: %d buffers of %u frames", sound_buffers, sound_frames);
}

int port_live_open(void)
{
    long wanted;

    if (live >= 0) return live;
    wanted = port_setting_number("SOAL_WINDOW", -1);
    if (wanted < 0) {
        wanted = !getenv("SOAL_FRAMES") && !getenv("SOAL_DUMP") && !getenv("SOAL_VIDEO") && !getenv("SOAL_WAV");
    }
    live = wanted != 0;
    if (!live) return 0;
    open_sound();
    pace_vblank = port_setting_number("SOAL_PACE_VBLANK", 0) != 0;
    if (pace_vblank) {
        vblank_at = svcGetSystemTick();
        /* on the game's core, above every thread of the program: it only takes the tick */
        if (threadCreate(vblank_main, NULL, 0x1000, 0x19, 0, true)) {
            port_log("the game's retraces on the top screen's (SOAL_PACE_VBLANK)");
        } else {
            pace_vblank = 0;
            port_log("no thread for the top screen's VBlank: the retraces by the system tick");
        }
    }
    pace_reset();
    port_3ds_fps = port_setting_number("SOAL_FPS", 0) != 0;
    port_log("running live on the top screen");
    return 1;
}

/* The largest of a thread's kinds of time between two looks, at most four of a millisecond or more, onto `text`. */
static int largest_kinds(char *text, int n, int size, const char *const *kinds, const uint64_t *spent,
                         const uint64_t *last, int skip)
{
    uint32_t shown = skip >= 0 ? 1u << skip : 0;
    int round, k;

    for (round = 0; round < 4; round++) {
        int best = -1;
        for (k = 0; k < PORT_TIME_KINDS; k++) {
            if (!(shown >> k & 1) && (best < 0 || spent[k] - last[k] > spent[best] - last[best])) best = k;
        }
        if (spent[best] - last[best] < TICKS_PER_SECOND / 1000) break;
        shown |= 1u << best;
        n += snprintf(text + n, size - n, " %s %.0f", kinds[best], (spent[best] - last[best]) * 1000.0 / TICKS_PER_SECOND);
        if (n >= size) return size - 1;
    }
    return n;
}

/* A retrace that took long (more than 100 ms of wall time since the last, a scene's loading most often: the sound ran
 * dry in such retraces) is logged with what the game's thread did meanwhile, its four largest kinds of work and waits
 * (port_time.h; "game" is what no other kind took), and the drawing thread's, its idle time left out. At most 300
 * lines a run. */
static void long_retrace(u64 now)
{
    static const char *const kinds[PORT_TIME_KINDS] = {
        "game", "draw", "sound", "state", "texture", "gpu-wait", "present", "pace", "gx-wait", "draw-list", "state-list",
        "model", "vertices", "strips", "material", "texture-state", "motion", "lists", "io-wait", "tree", "tree-vertices",
        "decode", "files", "bottom-hook", "bottom-wait", "bottom-work"};
    static const char *const drawing[PORT_TIME_KINDS] = { /* remote_3ds.c */
        "parse", "draw", "sound", "state", "texture", "gpu-wait", "present", "idle", "gx-wait", "draw-list", "state-list",
        "native", "submit", "fast", "kind14", "kind15", "kind16", "kind17", "kind18", "kind19", "kind20", "kind21",
        "kind22"};
    static uint64_t last[PORT_TIME_KINDS], last_drawing[PORT_TIME_KINDS];
    static u64 last_now;
    static unsigned logged;
    uint64_t spent[PORT_TIME_KINDS], spent_drawing[PORT_TIME_KINDS];

    port_3ds_time_spent(0, spent);
    port_3ds_time_spent(1, spent_drawing);
    if (last_now && now - last_now > TICKS_PER_SECOND / 10 && logged < 300) {
        char text[320];
        int n = snprintf(text, sizeof text, "a long retrace: %.0f ms before retrace %u; the game's thread:",
                         (now - last_now) * 1000.0 / TICKS_PER_SECOND, port_frame);
        n = largest_kinds(text, n, sizeof text, kinds, spent, last, -1);
        n += snprintf(text + n, sizeof text - n, "; the drawing thread:");
        if (n < (int)sizeof text) largest_kinds(text, n, sizeof text, drawing, spent_drawing, last_drawing, PORT_TIME_PACE);
        logged++;
        port_log("%s", text);
    }
    memcpy(last, spent, sizeof last);
    memcpy(last_drawing, spent_drawing, sizeof last_drawing);
    last_now = now;
}

/* Called once per retrace; the picture is the GPU's (gfx_pica.c). Waits until a 59.94th of a second has
 * passed since the last call, unless the game is late, as it is in heavy scenes. */
void port_live_frame(const uint8_t *rgb)
{
    u64 now;

    (void)rgb;
    if (!port_live_open()) return;
    now = svcGetSystemTick();
    long_retrace(now);
    if (port_fast) {
        due = now;
        return;
    }
    if (pace_vblank) {
        pace_wait_vblank();
        if (port_frame % 600 == 0) {
            if (sound_on) sound_log();
            pace_log();
        }
        return;
    }
    due += TICKS_PER_RETRACE;
    if (now > due + TICKS_PER_SECOND / 4) {
        /* Far behind: catch up a quarter of a second at most. Not `due = now`, which made the light
         * retrace after every heavy one sleep (3 ms a retrace in the 3D scenes). */
        due = now - TICKS_PER_SECOND / 4;
    } else if (now < due) {
        /* While it waits, the sound's interrupts are delivered as the sound thread mixes (port_host.h,
         * port_sound_poll): in light scenes the game's thread spends most of a retrace here, and the audio blocks
         * waited for the next retrace, one a retrace, far fewer than the speakers play. */
        while (now < due) {
            if (port_sound_ready) port_sound_deliver();
            now = svcGetSystemTick();
            if (now >= due) break;
            port_time_push(PORT_TIME_PACE);
            port_sys_sound_mixed_wait((due - now) * 1000000000ull / TICKS_PER_SECOND);
            port_time_pop();
            now = svcGetSystemTick();
        }
    }
    if (port_frame % 600 == 0) {
        if (sound_on) sound_log();
        pace_log();
    }
}

extern volatile int port_intro_sound_on;                  /* intro_3ds.c: the opening title's "3D" sounds */
void port_intro_sound_add(int16_t *left, int16_t *right);

/* 32 kHz stereo frames, left then right, into buffers of SOAL_SOUND_FRAMES (10 ms) queued on the DSP as they fill;
 * when all are queued (200 ms), what does not fit is dropped. */
void port_live_sound(const int16_t *frames, unsigned count)
{
    unsigned i;

    if (!port_live_open() || !sound_on || port_fast) return;
    for (i = 0; i < count; i++) {
        if (filling < 0) {
            int k;
            for (k = 0; k < sound_buffers; k++) {
                if (waves[k].status == NDSP_WBUF_FREE || waves[k].status == NDSP_WBUF_DONE) break;
            }
            if (k == sound_buffers) {
                port_3ds_sound_out[SO_DROPPED] += count - i;
                return;
            }
            filling = k, filled = 0;
        }
        sound[(filling * sound_frames + filled) * 2] = frames[2 * i];
        sound[(filling * sound_frames + filled) * 2 + 1] = frames[2 * i + 1];
        if (port_intro_sound_on) {
            port_intro_sound_add(&sound[(filling * sound_frames + filled) * 2],
                                 &sound[(filling * sound_frames + filled) * 2 + 1]);
        }
        if (++filled == sound_frames) {
            DSP_FlushDataCache(waves[filling].data_pcm16, sound_frames * 4);
            sound_given();
            ndspChnWaveBufAdd(0, &waves[filling]);
            filling = -1;
        }
    }
}

static int8_t axis(int value)
{
    /* The circle pad reaches about 156; the console's stick about 100 of 127. */
    int scaled = value * 100 / 156;
    if (scaled > 100) scaled = 100;
    if (scaled < -100) scaled = -100;
    return (int8_t)(scaled > -15 && scaled < 15 ? 0 : scaled);
}

/* -- the debug menu --------------------------------------------------------------------------------- */

/* A panel on the top screen over the last picture (screens_3ds.c), opened by L, R and START together and closed by
 * them or by B. While it is open the game waits: the drawing thread and the GPU finish what they have, the sound
 * stops where it is, and nothing runs on the game's thread but the menu. After it closes the game gets no buttons
 * until every button is let go. Up and down pick an item, left and right (or A) change it. The buttons the PC holds
 * (remote.py press) work it too: their clock goes on while the game waits.
 *
 * The language (port/host/lang.c), the two bottom maps (the field's minimap and the chart in flight, each on or off)
 * and the random encounters' multipliers are kept for later starts (sdmc:/3ds/soal/choices.txt). The language: the console's, the American text, or one of the language pack's. The
 * game takes it from the start (its scripts, font and text), so a new one asks for a restart: X starts the program
 * again in it, else the next start has it. The multipliers (port/host/debug.c), one for the field and one for the sky
 * map, 0.0x to 3.0x by quarters, act at once. */
#define MENU_KEYS (KEY_L | KEY_R | KEY_START)
#define BUTTON_KEYS (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_ZL | KEY_ZR | KEY_START | KEY_SELECT | KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT)
enum { MENU_LANGUAGE, MENU_RESOLUTION, MENU_FONT, MENU_WIDTH, MENU_FPS, MENU_MAP_FIELD, MENU_MAP_SKY, MENU_FIELD, MENU_SKY,
       MENU_ITEMS };
static int menu_item, menu_quiet, menu_language = -3; /* the language chosen (lang.c's choices), once read */

int port_3ds_modal_begin(int eyes); /* screens_3ds.c */
void port_3ds_modal_draw(const char *title, const char *const *labels, const char *const *values, int count,
                         int selected, const char *help, const char *note);
void port_3ds_modal_end(void);
int gfx_pica_quiet(void);
void gfx_fifo_drain(void); /* port/host/gfx_fifo.c */
void port_3ds_remote_pause(void);
const char *port_3ds_remote_where(void);
int port_3ds_remote_wants_restart(void);
int port_3ds_restart_self(void);
void port_3ds_poll_apt(void); /* sys_3ds.c */
int port_3ds_keep_choice(const char *name, const char *value); /* sys_3ds.c */

static u32 keys_of(unsigned buttons);

/* Whether the pack holds any language: without one, the language item cannot change. */
static int languages_any(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (port_language_available(i)) return 1;
    }
    return 0;
}

/* The language chosen differs from the one the game runs in: it needs a restart. */
static int language_pending(void)
{
    return menu_language != -3 && port_language_resolve(menu_language) != port_language();
}

static void menu_draw(void)
{
    static const char *const labels[MENU_ITEMS] = {"Language",    "Resolution", "Font",
                                                   "Picture width", "FPS counter", "Bottom map (field)",
                                                   "Bottom map (sky)", "Encounters (field)", "Encounters (sky)"};
    char width[24], note[48], language[40], field[16], sky[16];
    const char *values[MENU_ITEMS];
    int w = gfx_pica_picture_width_now();

    if (menu_language == -3) menu_language = port_language_choice();
    if (!languages_any()) {
        snprintf(language, sizeof language, port_language_pack() < 0 ? "American (old pack)" : "American (no pack)");
    } else if (menu_language == PORT_LANGUAGE_SYSTEM) {
        snprintf(language, sizeof language, "System: %s", port_language_shown(port_language_resolve(menu_language)));
    } else {
        snprintf(language, sizeof language, "%s", port_language_shown(menu_language));
    }
    values[MENU_LANGUAGE] = language;
    snprintf(width, sizeof width, "%d%s", w, w == 320 ? " (4:3)" : w == 400 ? " (all)" : "");
    values[MENU_RESOLUTION] = gfx_pica_wide_now() ? "800x240" : "400x240";
    values[MENU_FONT] = port_font_on() ? "3DS" : "original";
    values[MENU_WIDTH] = width;
    values[MENU_MAP_FIELD] = port_minimap_enabled() ? "on" : "off";
    values[MENU_MAP_SKY] = port_bottom_enabled() ? "on" : "off";
    values[MENU_FPS] = port_3ds_fps > 0 ? "on" : "off";
    snprintf(field, sizeof field, "%s", port_encounter_shown(port_encounter_quarters(0)));
    snprintf(sky, sizeof sky, "%s", port_encounter_shown(port_encounter_quarters(1)));
    values[MENU_FIELD] = field;
    values[MENU_SKY] = sky;
    if (language_pending()) {
        snprintf(note, sizeof note, "X: restart in %s now", port_language_shown(port_language_resolve(menu_language)));
    } else if (port_3ds_remote_where()) {
        snprintf(note, sizeof note, "remote %s", port_3ds_remote_where());
    }
    port_3ds_modal_draw("Debug menu", labels, values, MENU_ITEMS, menu_item, "D-pad: choose  A: change  B: close",
                        language_pending() || port_3ds_remote_where() ? note : NULL);
}

static void menu_change(int step)
{
    if (menu_item == MENU_LANGUAGE) {
        int choice = menu_language, i;
        if (!languages_any()) return;
        for (i = 0; i < 6; i++) { /* the console's, American, then the pack's languages, round */
            choice = (choice + 2 + 6 + step) % 6 - 2;
            if (choice < 0 || port_language_available(choice)) break;
        }
        menu_language = choice;
        port_3ds_keep_choice("SOAL_LANG", port_language_code(choice));
        port_log("debug menu: the language %s (%s), kept for later starts", port_language_code(choice),
                 port_language_shown(port_language_resolve(choice)));
    } else if (menu_item == MENU_RESOLUTION) {
        int on = gfx_pica_wide(!gfx_pica_wide_now());
        port_log("debug menu: the top screen %s", on ? "800 pixels wide" : "400 pixels wide");
    } else if (menu_item == MENU_FONT) {
        port_font_set(!port_font_on());
        port_log("debug menu: the %s letters", port_font_on() ? "port's own" : "game's own");
    } else if (menu_item == MENU_WIDTH) {
        int width = gfx_pica_picture_width_now() + 10 * step;
        if (width > 400) width = 320; /* A goes round */
        gfx_pica_picture_width(width);
        port_log("debug menu: the picture %d pixels wide", gfx_pica_picture_width_now());
    } else if (menu_item == MENU_MAP_FIELD) {
        port_minimap_enable(!port_minimap_enabled());
        port_3ds_keep_choice("SOAL_BOTTOM_MINIMAP", port_minimap_enabled() ? "1" : "0");
        port_log("debug menu: the field's minimap %s, kept for later starts",
                 port_minimap_enabled() ? "on the bottom screen" : "on the top screen");
    } else if (menu_item == MENU_MAP_SKY) {
        port_bottom_enable(!port_bottom_enabled());
        port_3ds_keep_choice("SOAL_BOTTOM_MAP", port_bottom_enabled() ? "1" : "0");
        port_log("debug menu: the chart in flight %s, kept for later starts",
                 port_bottom_enabled() ? "on the bottom screen" : "off (the game's map)");
    } else if (menu_item == MENU_FPS) {
        port_3ds_fps = port_3ds_fps <= 0;
        port_log("debug menu: the frames a second %s", port_3ds_fps ? "shown" : "hidden");
    } else if (menu_item == MENU_FIELD || menu_item == MENU_SKY) {
        int sky = menu_item == MENU_SKY, quarters = port_encounter_quarters(sky) + step;
        char value[16];
        if (quarters > PORT_ENCOUNTER_MOST) quarters = 0; /* round both ways */
        if (quarters < 0) quarters = PORT_ENCOUNTER_MOST;
        port_encounter_set_quarters(sky, quarters);
        snprintf(value, sizeof value, "%s", port_encounter_shown(quarters));
        value[strcspn(value, "x")] = '\0';
        port_3ds_keep_choice(sky ? "SOAL_ENCOUNTERS_SKY" : "SOAL_ENCOUNTERS_FIELD", value);
        port_log("debug menu: random encounters %s %sx, kept for later starts", sky ? "on the sky map" : "in the field",
                 value);
    }
}

/* The menu, the game waiting, until it is closed. `last`: the keys held when it was opened. */
static void menu_run(u32 last)
{
    int eyes;

    gfx_fifo_drain();
    eyes = gfx_pica_quiet();
    if (!port_3ds_modal_begin(eyes)) {
        port_log("debug menu: no memory for it, or the top screen is not BGR8");
        return;
    }
    port_bottom_suspend();
    if (sound_on) ndspChnSetPaused(0, true);
    port_log("debug menu: open at retrace %u, the game waiting", port_frame);
    menu_draw();
    for (;;) {
        PortPad remote;
        u32 keys, down;
        int changed = 0;

        gspWaitForVBlank();
        port_3ds_remote_pause();
        port_3ds_poll_apt();
        if (port_3ds_remote_wants_restart()) {
            port_log("restarting, as the PC asked (remote.py), from the debug menu");
            port_3ds_bottom_stop();
            exit(5);
        }
        hidScanInput();
        memset(&remote, 0, sizeof remote);
        port_3ds_remote_pad(&remote);
        keys = hidKeysHeld() | keys_of(remote.buttons);
        down = keys & ~last;
        last = keys;
        if ((keys & (KEY_START | KEY_SELECT)) == (KEY_START | KEY_SELECT)) {
            port_log("stopped by SELECT and START in the debug menu");
            port_3ds_bottom_stop();
            exit(4);
        }
        if (((keys & MENU_KEYS) == MENU_KEYS && (down & MENU_KEYS)) || (down & KEY_B)) break;
        if ((down & KEY_X) && language_pending()) {
            port_log("debug menu: restarting in %s", port_language_shown(port_language_resolve(menu_language)));
            if (port_3ds_restart_self()) {
                port_3ds_bottom_stop();
                exit(5);
            }
        }
        if (down & KEY_DUP) menu_item = (menu_item + MENU_ITEMS - 1) % MENU_ITEMS, changed = 1;
        if (down & KEY_DDOWN) menu_item = (menu_item + 1) % MENU_ITEMS, changed = 1;
        if (down & KEY_DLEFT) menu_change(-1), changed = 1;
        if (down & (KEY_DRIGHT | KEY_A)) menu_change(1), changed = 1;
        if (changed) menu_draw();
    }
    port_3ds_modal_end();
    if (sound_on) ndspChnSetPaused(0, false);
    pace_reset(); /* no retraces to catch up on */
    menu_quiet = 1;
    port_log("debug menu: closed, the game goes on");
}

/* Whether the game gets no buttons this retrace (`held` now, `down` since the last): the menu opened and closed, or
 * buttons still held from it. */
static int menu_keys(u32 held, u32 down)
{
    if ((held & MENU_KEYS) == MENU_KEYS && (down & MENU_KEYS)) {
        menu_run(held);
        return 1;
    }
    if (menu_quiet && (held & BUTTON_KEYS)) return 1;
    menu_quiet = 0;
    return 0;
}

/* The console's button bits (PADStatus) as the 3DS's keys. */
static u32 keys_of(unsigned buttons)
{
    static const struct { unsigned bit; u32 key; } map[] = {
        {0x1000, KEY_START}, {0x0100, KEY_A}, {0x0200, KEY_B}, {0x0400, KEY_X}, {0x0800, KEY_Y}, {0x0010, KEY_ZR},
        {0x0040, KEY_L}, {0x0020, KEY_R}, {0x0001, KEY_DLEFT}, {0x0002, KEY_DRIGHT}, {0x0004, KEY_DDOWN}, {0x0008, KEY_DUP}};
    u32 keys = 0;
    size_t i;

    for (i = 0; i < sizeof map / sizeof map[0]; i++) {
        if (buttons & map[i].bit) keys |= map[i].key;
    }
    return keys;
}

static int touch_down, touch_x, touch_y; /* the stylus at this retrace, the debug menu's touches left out */

void port_live_touch(int *down, int *x, int *y) { *down = touch_down, *x = touch_x, *y = touch_y; } /* port_host.h */

/* The controller in port 1, in the console's terms: the button bits of PADStatus, the sticks, the
 * triggers. */
void port_live_pad(PortPad *pad)
{
    static u32 last;
    circlePosition circle;
    PortPad remote;
    u32 keys, down;

    memset(pad, 0, sizeof *pad);
    if (!port_live_open()) return;
    hidScanInput();
    memset(&remote, 0, sizeof remote);
    port_3ds_remote_pad(&remote); /* what the PC holds (remote_3ds.c) */
    keys = hidKeysHeld() | keys_of(remote.buttons);
    down = keys & ~last;
    last = keys;
    touch_down = 0;
    if (menu_keys(keys, down)) return;
    if (keys & KEY_TOUCH) {
        touchPosition point;
        hidTouchRead(&point);
        touch_down = 1, touch_x = point.px, touch_y = point.py;
        port_bottom_touch(point.px, point.py);
        keys &= ~(u32)KEY_TOUCH;
    }
    if ((keys & (KEY_L | KEY_R)) == (KEY_L | KEY_R)) keys &= ~(u32)KEY_START; /* the menu's, not the game's */
    if (keys & KEY_START) pad->buttons |= 0x1000;
    if (keys & KEY_A) pad->buttons |= 0x0100;
    if (keys & KEY_B) pad->buttons |= 0x0200;
    if (keys & KEY_X) pad->buttons |= 0x0400;
    if (keys & KEY_Y) pad->buttons |= 0x0800;
    if (keys & (KEY_ZL | KEY_ZR)) pad->buttons |= 0x0010;
    if (keys & KEY_L) pad->buttons |= 0x0040, pad->trigger_left = 255;
    if (keys & KEY_R) pad->buttons |= 0x0020, pad->trigger_right = 255;
    if (keys & KEY_DLEFT) pad->buttons |= 0x0001;
    if (keys & KEY_DRIGHT) pad->buttons |= 0x0002;
    if (keys & KEY_DDOWN) pad->buttons |= 0x0004;
    if (keys & KEY_DUP) pad->buttons |= 0x0008;
    hidCircleRead(&circle);
    pad->stick_x = axis(circle.dx);
    pad->stick_y = axis(circle.dy);
    pad->c_x = (int8_t)(keys & KEY_CSTICK_RIGHT ? 100 : keys & KEY_CSTICK_LEFT ? -100 : 0);
    pad->c_y = (int8_t)(keys & KEY_CSTICK_UP ? 100 : keys & KEY_CSTICK_DOWN ? -100 : 0);
    if (remote.stick_x) pad->stick_x = remote.stick_x;
    if (remote.stick_y) pad->stick_y = remote.stick_y;
    if (remote.c_x) pad->c_x = remote.c_x;
    if (remote.c_y) pad->c_y = remote.c_y;
}

void port_live_rumble(int on)
{
    (void)on; /* the console has no motor */
}

void port_live_title(const char *note)
{
    (void)note;
}

/* Before the program's end (sys_3ds.c): the GPU and the DSP let go, so that the console can return to
 * the Homebrew Launcher. */
void port_3ds_live_close(void)
{
    gfx_fifo_stop(); /* the drawing thread, before the GPU is let go */
    gfx_pica_close();
    if (sound_on) {
        ndspChnWaveBufClear(0);
        ndspExit();
        sound_on = 0;
    }
}
