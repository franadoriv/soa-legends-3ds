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
 * SELECT and START together end the run (sys_3ds.c). The touch screen, which the game does not use,
 * turns the picture, the textures or the culled faces round, for trials (gfx_pica_toggle). L, R and START
 * together open the debug menu on the bottom screen (below); START does not reach the game while L and R
 * are both held. */
#include <3ds.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"

#define TICKS_PER_SECOND 268111856ull
#define TICKS_PER_RETRACE (TICKS_PER_SECOND * 1001 / 60000)
#define SOUND_BUFFERS 8
#define SOUND_FRAMES 800 /* 25 ms each at 32 kHz */

void gfx_pica_close(void);
void gfx_fifo_stop(void); /* port/host/gfx_fifo.c */
const char *gfx_pica_toggle(int which);
void gfx_pica_picture_width(int width);
int gfx_pica_picture_width_now(void);
void port_3ds_remote_pad(PortPad *pad);

static int live = -1, sound_on, filling = -1;
static unsigned filled, sound_written, sound_dropped;
static ndspWaveBuf waves[SOUND_BUFFERS];
static int16_t *sound;
static u64 due;

static void open_sound(void)
{
    float mix[12];
    int k;

    if (port_setting_number("SOAL_MUTE", 0)) return;
    if (ndspInit() != 0) {
        port_log("no sound: the DSP does not start (is sdmc:/3ds/dspfirm.cdc there?)");
        return;
    }
    sound = linearAlloc(SOUND_BUFFERS * SOUND_FRAMES * 4);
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
    for (k = 0; k < SOUND_BUFFERS; k++) {
        waves[k].data_vaddr = sound + k * SOUND_FRAMES * 2;
        waves[k].nsamples = SOUND_FRAMES;
    }
    sound_on = 1;
    port_log("sound through the DSP: %d buffers of %d ms", SOUND_BUFFERS, SOUND_FRAMES / 32);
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
    due = svcGetSystemTick();
    printf("\x1b[4;0Htouch the left, middle or right third:\nturn the picture, the textures, the faces"
           "\x1b[11;0HL+R+START: the debug menu");
    gfxFlushBuffers(); /* the console flushes on a newline */
    port_log("running live on the top screen");
    return 1;
}

/* Called once per retrace; the picture is the GPU's (gfx_pica.c). Waits until a 59.94th of a second has
 * passed since the last call, unless the game is late, as it is in heavy scenes. */
void port_live_frame(const uint8_t *rgb)
{
    u64 now;

    (void)rgb;
    if (!port_live_open()) return;
    now = svcGetSystemTick();
    if (port_fast) {
        due = now;
        return;
    }
    due += TICKS_PER_RETRACE;
    if (now > due + TICKS_PER_SECOND / 4) {
        /* Far behind: catch up a quarter of a second at most. Not `due = now`, which made the light
         * retrace after every heavy one sleep (3 ms a retrace in the 3D scenes). */
        due = now - TICKS_PER_SECOND / 4;
    } else if (now < due) {
        port_time_push(PORT_TIME_PACE);
        svcSleepThread((s64)((due - now) * 1000000000ull / TICKS_PER_SECOND));
        port_time_pop();
    }
    if (port_frame % 600 == 0 && port_trace("time")) {
        port_log("live: frame %u: sound %u buffers to the DSP, %u frames dropped", port_frame, sound_written,
                 sound_dropped);
    }
}

/* 32 kHz stereo frames, left then right, into buffers of 25 ms queued on the DSP as they fill; when all
 * are queued, what does not fit is dropped. */
void port_live_sound(const int16_t *frames, unsigned count)
{
    unsigned i;

    if (!port_live_open() || !sound_on || port_fast) return;
    for (i = 0; i < count; i++) {
        if (filling < 0) {
            int k;
            for (k = 0; k < SOUND_BUFFERS; k++) {
                if (waves[k].status == NDSP_WBUF_FREE || waves[k].status == NDSP_WBUF_DONE) break;
            }
            if (k == SOUND_BUFFERS) {
                sound_dropped += count - i;
                return;
            }
            filling = k, filled = 0;
        }
        sound[(filling * SOUND_FRAMES + filled) * 2] = frames[2 * i];
        sound[(filling * SOUND_FRAMES + filled) * 2 + 1] = frames[2 * i + 1];
        if (++filled == SOUND_FRAMES) {
            DSP_FlushDataCache(waves[filling].data_pcm16, SOUND_FRAMES * 4);
            ndspChnWaveBufAdd(0, &waves[filling]);
            sound_written++;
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

/* On the bottom screen, opened and closed by L, R and START together (or B to close). While it is open the game
 * gets no buttons, and after it closes none until every button is let go. Up and down pick an item, left and
 * right (or A) change it. The buttons the PC holds (remote.py press) work it too. */
#define MENU_ROW 13
#define MENU_KEYS (KEY_L | KEY_R | KEY_START)
#define BUTTON_KEYS (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_ZL | KEY_ZR | KEY_START | KEY_SELECT | KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT)
enum { MENU_WIDTH, MENU_ITEMS };
static int menu_open, menu_item, menu_quiet;

static void menu_draw(void)
{
    int width = gfx_pica_picture_width_now(), row;

    for (row = MENU_ROW; row < MENU_ROW + 6; row++) printf("\x1b[%d;0H\x1b[2K", row);
    if (menu_open) {
        printf("\x1b[%d;0H\x1b[36mdebug menu\x1b[0m", MENU_ROW);
        printf("\x1b[%d;0H%c picture width: %d of 400%s", MENU_ROW + 2, menu_item == MENU_WIDTH ? '>' : ' ', width,
               width == 320 ? " (4:3)" : width == 400 ? " (all)" : "");
        printf("\x1b[%d;0Hup, down: item; left, right, A: change", MENU_ROW + 4);
        printf("\x1b[%d;0HB or L+R+START: close", MENU_ROW + 5);
    }
    gfxFlushBuffers();
}

static void menu_change(int step)
{
    if (menu_item == MENU_WIDTH) {
        int width = gfx_pica_picture_width_now() + 10 * step;
        if (width > 400) width = 320; /* A goes round */
        gfx_pica_picture_width(width);
        port_log("debug menu: the picture %d pixels wide", gfx_pica_picture_width_now());
    }
    menu_draw();
}

/* Whether the menu takes the buttons this retrace (`held` now, `down` since the last). */
static int menu_keys(u32 held, u32 down)
{
    if ((held & MENU_KEYS) == MENU_KEYS && (down & MENU_KEYS)) {
        menu_open = !menu_open;
        menu_quiet = 1;
        menu_draw();
        return 1;
    }
    if (!menu_open) {
        if (menu_quiet && (held & BUTTON_KEYS)) return 1;
        menu_quiet = 0;
        return 0;
    }
    if (down & KEY_B) {
        menu_open = 0;
        menu_draw();
        return 1;
    }
    if (down & KEY_DUP) menu_item = (menu_item + MENU_ITEMS - 1) % MENU_ITEMS, menu_draw();
    if (down & KEY_DDOWN) menu_item = (menu_item + 1) % MENU_ITEMS, menu_draw();
    if (down & KEY_DLEFT) menu_change(-1);
    if (down & (KEY_DRIGHT | KEY_A)) menu_change(1);
    return 1;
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
    if (hidKeysDown() & KEY_TOUCH) { /* trials of the picture's orientation (gfx_pica.c) */
        touchPosition touch;
        const char *line;
        hidTouchRead(&touch);
        line = gfx_pica_toggle(touch.px < 107 ? 0 : touch.px < 214 ? 1 : 2);
        printf("\x1b[6;0H%-40.40s\n%-40.40s", line, line + (strlen(line) > 40 ? 40 : strlen(line)));
        gfxFlushBuffers();
        port_log("touch: %s", line);
    }
    if (menu_keys(keys, down)) return;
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
