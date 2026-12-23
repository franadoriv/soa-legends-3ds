/* The port in a window on Linux (and so on Windows through WSL), with both of the 3DS's screens and the mouse as the
 * stylus. Host code; live.c is the Windows form, port/3ds/live_3ds.c the console's.
 *
 * SOAL_WINDOW=1 asks for the window; without it a run on Linux is the headless one, whatever its other settings. SDL2
 * does the work and is loaded when the window is asked for (libSDL2-2.0.so.0, 32-bit as this program is), so that the
 * program neither needs it to run headless nor to be linked; it is compiled in where SDL2's and OpenGL's headers are
 * (live_gl.h).
 *
 * To play: the settings of any run (SOAL_DOL the game's main.dol, SOAL_CARD the memory card) and SOAL_NINJA_FAST=1, and
 *
 *   SOAL_WINDOW=1          the window
 *   SOAL_SCALE=1.5         its size in multiples of 800x960 (default 1); its border can be dragged too
 *   SOAL_WINDOW_AT=X,Y     its place on the desktop, and
 *   SOAL_WINDOW_TITLE=...  its title: for two copies side by side. Each needs a memory card of its own.
 *   SOAL_WIDE_VIEW=1       the top screen's 3D as wide as the 3DS's instead of the console's 4:3 between black sides
 *   SOAL_MUTE=1            no sound
 *   SOAL_GFX=soft          the software renderer instead of OpenGL: exact, but far from the game's speed
 *   SOAL_WINDOW_SKIP=0     every frame drawn, however late; by default a program that falls behind leaves out pictures
 *                          instead of slowing the game down
 *   SOAL_WINDOW_SHOT=FOLDER,EVERY  a testing aid: the window's own pixels to FOLDER/window-RETRACE.png every so many
 *                          retraces
 *
 * The top screen is above, the bottom one below, twice its size. The bottom screen shows the port's two maps unless
 * SOAL_BOTTOM_MAP=0 (the chart in flight) or SOAL_BOTTOM_MINIMAP=0 (the field's) says otherwise, and is dark until a
 * game begins, as on the 3DS (SOAL_BOTTOM_EARLY=1 lights it from the start).
 *
 * Keys: Enter is START; Z, X, A, S are A, B, X, Y; C is Z; Q and W are L and R; the arrows are the control pad; T, F,
 * G, H the main stick; I, J, K, L the C stick; Escape or the window's button leaves. The mouse's left button held over
 * the bottom screen is the stylus. A game controller maps as it is laid out: its sticks, pad and face buttons, Start,
 * the triggers as L and R, the right shoulder as Z. The window in front has the keyboard and the controller; one behind
 * goes on running and playing.
 *
 * The speakers keep the sound's time, as on the 3DS (SOAL_SOUND_CLOCK, SOAL_SOUND_AHEAD: tools/3ds/README.md), so two
 * runs are not the same retrace for retrace: SOAL_SOUND_CLOCK=0 and SOAL_WINDOW_SKIP=0 for one that repeats exactly. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bottom_map.h"
#include "gfx.h"
#include "live_gl.h"
#include "port_host.h"

#ifdef PORT_LIVE_SDL
#include <dlfcn.h>
#include <pthread.h>
#include <time.h>

#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>

/* The game brings C library functions of its own under the library's names, and the linker offers them to every
 * library loaded later: SDL2, the graphics driver and its compiler would sort and take sines with the game's code, and
 * draw from its random numbers. Hidden, they stay the game's alone. */
__asm__(".hidden acos\n.hidden atan\n.hidden atan2\n.hidden cos\n.hidden pow\n.hidden qsort\n.hidden rand\n"
        ".hidden sin\n.hidden srand\n.hidden tan\n");

#define TITLE "Skies of Arcadia Legends"
#define TOP_WIDTH 640 /* the console's picture */
#define TOP_HEIGHT 480
#define BOTTOM_WIDTH 320
#define BOTTOM_HEIGHT 240
#define WINDOW_WIDTH 800 /* two screens of the 3DS, 400x240 and 320x240, twice their size */
#define WINDOW_HEIGHT 960
#define RETRACE (1001.0 / 60000.0) /* seconds */

#define SDL_FUNCTIONS \
    X(CloseAudioDevice) X(CreateRenderer) X(CreateTexture) X(CreateWindow) X(Delay) X(GL_CreateContext) \
    X(GL_DeleteContext) \
    X(GL_GetProcAddress) X(GL_MakeCurrent) X(GL_SetAttribute) X(GL_SetSwapInterval) X(GL_SwapWindow) \
    X(GameControllerClose) X(GameControllerFromInstanceID) X(GameControllerGetAxis) X(GameControllerGetButton) \
    X(GameControllerName) X(GameControllerOpen) X(GameControllerRumble) X(GetError) X(GetKeyboardState) \
    X(GetQueuedAudioSize) X(GetScancodeFromKey) X(GetWindowSize) X(Init) X(InitSubSystem) X(IsGameController) \
    X(OpenAudioDevice) X(PauseAudioDevice) X(PollEvent) X(QueueAudio) X(RenderClear) X(RenderCopy) \
    X(RenderPresent) X(RenderReadPixels) X(SetHint) X(SetRenderDrawColor) X(SetWindowTitle) X(UpdateTexture)

static struct {
#define X(name) __typeof__(&SDL_##name) name;
    SDL_FUNCTIONS
#undef X
} sdl;

static int live = -1, with_gl;
static SDL_Window *window;
static SDL_GLContext context;
static const char *title;
static double due, last_end; /* seconds */
static int redraw;           /* the system lost what the window showed */

static int load_sdl(void)
{
    void *library = dlopen("libSDL2-2.0.so.0", RTLD_NOW | RTLD_LOCAL);

    if (!library) {
        port_log("no window: %s", dlerror());
        return 0;
    }
#define X(name) \
    sdl.name = (__typeof__(sdl.name))dlsym(library, "SDL_" #name); \
    if (!sdl.name) { \
        port_log("no window: this SDL2 has no SDL_%s", #name); \
        return 0; \
    }
    SDL_FUNCTIONS
#undef X
    return 1;
}

/* Real time in seconds. Not port_sys_seconds: the system may correct that clock's speed, and under WSL it has been seen
 * 4% fast, the game and its music with it. */
static double seconds(void)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC_RAW, &now);
    return (double)now.tv_sec + (double)now.tv_nsec / 1.0e9;
}

/* -- the window ------------------------------------------------------------------------------------- */

int port_live_open(void)
{
    static const struct { SDL_GLattr name; int value; } wanted[] = {
        {SDL_GL_DOUBLEBUFFER, 1}, {SDL_GL_DEPTH_SIZE, 0}, {SDL_GL_CONTEXT_MAJOR_VERSION, 4}, /* gfx_gl.c's shaders */
        {SDL_GL_CONTEXT_MINOR_VERSION, 2}, {SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY}};
    int x = SDL_WINDOWPOS_UNDEFINED, y = SDL_WINDOWPOS_UNDEFINED, width, height, had, k;
    double scale;

    if (live >= 0) return live;
    live = 0;
    if (!port_setting_number("SOAL_WINDOW", 0) || !load_sdl()) return 0;
    sdl.SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1"); /* Ctrl-C ends the program at once, stuck or not */
    sdl.SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1"); /* a click on the copy behind is the stylus's already */
    if (sdl.Init(SDL_INIT_VIDEO) != 0) {
        port_log("no window: %s", sdl.GetError());
        return 0;
    }
    /* SDL is never asked to clean up: the program's end closes the window and the sound anyway, and both ways of doing
     * it have hung. The speakers' waits until the sound server has taken what they hold, which one that has stopped
     * (sound_queued) never does; the window's stops Mesa's drawing threads, which can then wait for each other. */
    scale = atof(port_setting("SOAL_SCALE", "1"));
    if (!(scale >= 0.25 && scale <= 8.0)) scale = 1.0;
    width = (int)(WINDOW_WIDTH * scale + 0.5), height = (int)(WINDOW_HEIGHT * scale + 0.5);
    title = port_setting("SOAL_WINDOW_TITLE", TITLE);
    (void)sscanf(port_setting("SOAL_WINDOW_AT", ""), "%d,%d", &x, &y);
    for (k = 0; k < (int)(sizeof wanted / sizeof wanted[0]); k++) sdl.GL_SetAttribute(wanted[k].name, wanted[k].value);
    window = sdl.CreateWindow(title, x, y, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    /* a system without OpenGL still shows the software picture */
    if (!window) window = sdl.CreateWindow(title, x, y, width, height, SDL_WINDOW_RESIZABLE);
    if (!window) {
        port_log("no window: %s", sdl.GetError());
        return 0;
    }
    live = 1;
    due = seconds();
    if (sdl.InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) port_log("no game controllers: %s", sdl.GetError());
    /* The window has a bottom screen, so the port's maps go there as on the 3DS, unless a setting says otherwise. */
    had = port_bottom_enabled(); /* reads the map's other settings too */
    if (!had && !port_setting("SOAL_BOTTOM_MAP", NULL)) port_bottom_enable(1);
    if (!port_setting("SOAL_BOTTOM_MINIMAP", NULL)) port_minimap_enable(1);
    port_log("running live in a %dx%d window", width, height);
    return 1;
}

/* A note after the window's title (the scene selector's number, debug.c), or none. */
void port_live_title(const char *note)
{
    char text[200];

    if (!window) return;
    snprintf(text, sizeof text, note && *note ? "%s - %s" : "%s", title, note);
    sdl.SetWindowTitle(window, text);
}

/* The two screens as large as fit in the window, one above the other in the middle. The top one is the 3DS's, 5:3: the
 * console's 4:3 in its middle, or all of it when the picture holds the wider view squeezed into the console's columns
 * (gfx_draw.c, SOAL_WIDE_VIEW). */
void port_live_layout(LiveLayout *layout)
{
    static int wide = -1;
    int left, top;
    double unit;

    if (wide < 0) wide = port_setting_number("SOAL_WIDE_VIEW", 0) != 0;
    sdl.GetWindowSize(window, &layout->width, &layout->height);
    unit = (double)layout->width / WINDOW_WIDTH;
    if (layout->height < unit * WINDOW_HEIGHT) unit = (double)layout->height / WINDOW_HEIGHT;
    left = (int)(layout->width - unit * WINDOW_WIDTH) / 2, top = (int)(layout->height - unit * WINDOW_HEIGHT) / 2;
    layout->top.width = (int)(unit * (wide ? WINDOW_WIDTH : TOP_WIDTH));
    layout->top.height = (int)(unit * TOP_HEIGHT);
    layout->top.x = left + (int)(unit * WINDOW_WIDTH - layout->top.width) / 2;
    layout->top.y = top;
    layout->bottom.width = (int)(unit * 2 * BOTTOM_WIDTH);
    layout->bottom.height = (int)(unit * 2 * BOTTOM_HEIGHT);
    layout->bottom.x = left + (int)(unit * WINDOW_WIDTH - layout->bottom.width) / 2;
    layout->bottom.y = top + layout->top.height;
}

/* -- the bottom screen ------------------------------------------------------------------------------ */

static uint8_t bottom[BOTTOM_WIDTH * BOTTOM_HEIGHT * 4];
static unsigned bottom_version = 1, bottom_on_window; /* the number of the picture above, and of the one shown last */

const uint8_t *port_live_bottom(unsigned *version)
{
    *version = bottom_version;
    return bottom;
}

/* The picture is made in place (bottom_map.c), so what it was is kept to see whether it changed. */
static void take_bottom(void)
{
    static uint8_t last[BOTTOM_WIDTH * BOTTOM_HEIGHT * 3];
    static int lit = -1;
    const uint8_t *picture = port_bottom_shown();
    int x, y;

    if ((picture != NULL) == lit && (!picture || memcmp(picture, last, sizeof last) == 0)) return;
    lit = picture != NULL;
    if (picture) memcpy(last, picture, sizeof last);
    for (x = 0; x < BOTTOM_WIDTH; x++) {
        for (y = 0; y < BOTTOM_HEIGHT; y++) {
            const uint8_t *in = last + (x * BOTTOM_HEIGHT + BOTTOM_HEIGHT - 1 - y) * 3;
            uint8_t *out = bottom + (y * BOTTOM_WIDTH + x) * 4;
            out[0] = lit ? in[2] : 0, out[1] = lit ? in[1] : 0, out[2] = lit ? in[0] : 0, out[3] = 255;
        }
    }
    bottom_version++;
}

static int touch_held, touch_new, touch_down, touch_x, touch_y;

static void stylus_at(int x, int y, int pressed)
{
    LiveLayout layout;
    int inside;

    port_live_layout(&layout);
    x -= layout.bottom.x, y -= layout.bottom.y;
    inside = x >= 0 && y >= 0 && x < layout.bottom.width && y < layout.bottom.height;
    if (pressed && !inside) return;
    if (pressed) touch_held = touch_new = 1;
    /* dragged past the edge, it stays on the screen's last pixels until the button is let go */
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= layout.bottom.width) x = layout.bottom.width - 1;
    if (y >= layout.bottom.height) y = layout.bottom.height - 1;
    touch_x = x * BOTTOM_WIDTH / layout.bottom.width, touch_y = y * BOTTOM_HEIGHT / layout.bottom.height;
}

void port_live_touch(int *down, int *x, int *y) { *down = touch_down, *x = touch_x, *y = touch_y; }

/* -- the controller --------------------------------------------------------------------------------- */

static SDL_GameController *controller; /* the first that is plugged in */

static void answer_system(void)
{
    SDL_Event event;

    while (sdl.PollEvent(&event)) {
        switch (event.type) {
        case SDL_KEYDOWN:
            if (event.key.keysym.sym != SDLK_ESCAPE) break;
            /* fall through */
        case SDL_QUIT:
            port_log("the window was closed at frame %u", port_frame);
            exit(0);
        case SDL_WINDOWEVENT:
            if (event.window.event == SDL_WINDOWEVENT_EXPOSED) redraw = 1;
            if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) redraw = 1;
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) touch_held = 0;
            break;
        case SDL_MOUSEBUTTONDOWN:
            if (event.button.button == SDL_BUTTON_LEFT) stylus_at(event.button.x, event.button.y, 1);
            break;
        case SDL_MOUSEMOTION:
            if (touch_held) stylus_at(event.motion.x, event.motion.y, 0);
            break;
        case SDL_MOUSEBUTTONUP:
            if (event.button.button == SDL_BUTTON_LEFT) touch_held = 0;
            break;
        case SDL_CONTROLLERDEVICEADDED:
            if (controller) break;
            controller = sdl.GameControllerOpen(event.cdevice.which); /* here an index, not yet the instance's number */
            if (!controller) break;
            port_log("a controller: %s", sdl.GameControllerName(controller));
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            if (!controller || sdl.GameControllerFromInstanceID(event.cdevice.which) != controller) break;
            port_log("the controller left");
            sdl.GameControllerClose(controller);
            controller = NULL;
            break;
        }
    }
    touch_down = touch_held || touch_new; /* a click shorter than a retrace still touches for one */
    touch_new = 0;
    if (touch_down) port_bottom_touch(touch_x, touch_y);
}

static int held(SDL_Keycode key) { return sdl.GetKeyboardState(NULL)[sdl.GetScancodeFromKey(key)]; }

static int8_t axis(SDL_GameControllerAxis which, int sign)
{
    /* The console's sticks reach about 100 of 127; a dead zone keeps a resting stick at zero. */
    int scaled = sign * sdl.GameControllerGetAxis(controller, which) * 100 / 32767;
    return (int8_t)(scaled > -15 && scaled < 15 ? 0 : scaled);
}

/* The controller in port 1, in the console's terms: PADStatus' button bits, the two sticks and the two triggers. */
void port_live_pad(PortPad *pad)
{
    static const struct { SDL_Keycode key; uint16_t bit; } keys[] = {
        {SDLK_RETURN, 0x1000}, {SDLK_z, 0x0100}, {SDLK_x, 0x0200}, {SDLK_a, 0x0400}, {SDLK_s, 0x0800}, {SDLK_c, 0x0010},
        {SDLK_q, 0x0040}, {SDLK_w, 0x0020}, {SDLK_LEFT, 0x0001}, {SDLK_RIGHT, 0x0002}, {SDLK_DOWN, 0x0004},
        {SDLK_UP, 0x0008}};
    static const struct { SDL_GameControllerButton button; uint16_t bit; } buttons[] = {
        {SDL_CONTROLLER_BUTTON_START, 0x1000}, {SDL_CONTROLLER_BUTTON_A, 0x0100}, {SDL_CONTROLLER_BUTTON_B, 0x0200},
        {SDL_CONTROLLER_BUTTON_X, 0x0400}, {SDL_CONTROLLER_BUTTON_Y, 0x0800},
        {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 0x0010}, {SDL_CONTROLLER_BUTTON_DPAD_LEFT, 0x0001},
        {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 0x0002}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, 0x0004},
        {SDL_CONTROLLER_BUTTON_DPAD_UP, 0x0008}};
    int left, right, value;
    size_t k;

    memset(pad, 0, sizeof *pad);
    if (!port_live_open()) return;
    /* SDL lets every key go when the window loses the keyboard. */
    for (k = 0; k < sizeof keys / sizeof keys[0]; k++) if (held(keys[k].key)) pad->buttons |= keys[k].bit;
    if (pad->buttons & 0x0040) pad->trigger_left = 255;
    if (pad->buttons & 0x0020) pad->trigger_right = 255;
    pad->stick_x = (int8_t)(held(SDLK_h) ? 100 : held(SDLK_f) ? -100 : 0);
    pad->stick_y = (int8_t)(held(SDLK_t) ? 100 : held(SDLK_g) ? -100 : 0);
    pad->c_x = (int8_t)(held(SDLK_l) ? 100 : held(SDLK_j) ? -100 : 0);
    pad->c_y = (int8_t)(held(SDLK_i) ? 100 : held(SDLK_k) ? -100 : 0);
    if (!controller) return;
    for (k = 0; k < sizeof buttons / sizeof buttons[0]; k++) {
        if (sdl.GameControllerGetButton(controller, buttons[k].button)) pad->buttons |= buttons[k].bit;
    }
    left = sdl.GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT) >> 7; /* 0..255 */
    right = sdl.GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) >> 7;
    if (left > 200) pad->buttons |= 0x0040;
    if (right > 200) pad->buttons |= 0x0020;
    if (left > pad->trigger_left) pad->trigger_left = (uint8_t)left;
    if (right > pad->trigger_right) pad->trigger_right = (uint8_t)right;
    if ((value = axis(SDL_CONTROLLER_AXIS_LEFTX, 1))) pad->stick_x = (int8_t)value;
    if ((value = axis(SDL_CONTROLLER_AXIS_LEFTY, -1))) pad->stick_y = (int8_t)value; /* SDL's grow downwards */
    if ((value = axis(SDL_CONTROLLER_AXIS_RIGHTX, 1))) pad->c_x = (int8_t)value;
    if ((value = axis(SDL_CONTROLLER_AXIS_RIGHTY, -1))) pad->c_y = (int8_t)value;
}

void port_live_rumble(int on)
{
    static int state;

    if (on == state) return;
    state = on;
    if (controller) sdl.GameControllerRumble(controller, on ? 0xFFFF : 0, on ? 0xFFFF : 0, on ? 5000 : 0);
}

/* -- sound ------------------------------------------------------------------------------------------ */

static SDL_AudioDeviceID speakers; /* 0 while there is none */
static int opening; /* a thread is at it */
static unsigned sound_ahead; /* frames to keep on their way to the speakers */
static unsigned sound_given, sound_dropped, sound_dry, sound_opened; /* frames, frames, times, times */

/* On a thread of its own: a sound server that has stopped answering holds whoever talks to it. */
static void *open_speakers(void *old)
{
    SDL_AudioSpec wanted;
    SDL_AudioDeviceID opened; /* what it still holds of the old one's is lost: a tenth of a second at most */

    memset(&wanted, 0, sizeof wanted);
    wanted.freq = 32000;
    wanted.format = AUDIO_S16SYS;
    wanted.channels = 2;
    wanted.samples = 512; /* the device's own buffer: 16 ms */
    if (old) {
        sdl.CloseAudioDevice((SDL_AudioDeviceID)(uintptr_t)old); /* may never come back: then no more sound */
        sdl.Delay(1000); /* what has piled up behind the server plays out only while nobody sends more */
    }
    opened = sdl.OpenAudioDevice(NULL, 0, &wanted, NULL, 0);
    if (opened) sdl.PauseAudioDevice(opened, 0);
    else port_log("no sound output (%s): the run goes on without sound", sdl.GetError());
    __atomic_store_n(&speakers, opened, __ATOMIC_RELEASE);
    __atomic_store_n(&opening, 0, __ATOMIC_RELEASE);
    return NULL;
}

/* How many frames the speakers still have to take; -1 while there are none.
 *
 * WSL's sound server goes by the system's clock, which has been seen to run up to 8% fast there while WSL and Linux's
 * own time service correct it against each other: the sound sent to Windows then piles up, and past about a second of
 * it the server takes less and less, in the end nothing for good. So speakers that took less than three quarters of
 * half a second's sound, though there was more to take, are closed for a second and opened again; the retraces keep the
 * sound's time meanwhile. */
static int sound_queued(void)
{
    static double since; /* a stretch of half a second with the queue never empty */
    static unsigned taken_then;
    double now = seconds();
    pthread_t thread;
    SDL_AudioDeviceID old;

    if (__atomic_load_n(&opening, __ATOMIC_ACQUIRE)) return -1;
    old = speakers;
    if (!sound_ahead) {
        long ms = port_setting_number("SOAL_SOUND_AHEAD", 80);
        sound_ahead = (unsigned)(ms < 10 ? 10 : ms > 200 ? 200 : ms) * 32;
        if (sdl.InitSubSystem(SDL_INIT_AUDIO) != 0) port_log("no sound: %s", sdl.GetError());
    } else if (!old) {
        return -1; /* there is no device */
    } else {
        unsigned queued = sdl.GetQueuedAudioSize(old) / 4, taken = sound_given - queued;
        if (queued == 0 || since == 0.0) {
            since = now, taken_then = taken;
            return (int)queued;
        }
        if (now - since < 0.5) return (int)queued;
        if (taken - taken_then > 0.75 * 32000.0 * (now - since)) {
            since = now, taken_then = taken;
            return (int)queued;
        }
        sound_opened++;
        if (port_trace("time")) port_log("live: the speakers took %u frames in %.2f s at retrace %u: opened again",
                                         taken - taken_then, now - since, port_frame);
    }
    speakers = 0, since = 0.0;
    opening = 1;
    if (pthread_create(&thread, NULL, open_speakers, (void *)(uintptr_t)old) != 0) opening = 0;
    else pthread_detach(thread);
    return -1;
}

/* The speakers keep the sound's time (port_3ds's live_3ds.c does the same): it goes on at its own pace when the game is
 * slower than the console. */
int port_live_sound_blocks(unsigned pending)
{
    static int clock = -1;
    unsigned level;
    int queued;

    if (!port_live_open() || port_fast) return -1;
    if (clock < 0) clock = port_setting_number("SOAL_SOUND_CLOCK", 1) != 0;
    if (!clock || (queued = sound_queued()) < 0) return -1;
    level = (unsigned)queued + pending * 160;
    return level >= sound_ahead ? 0 : (int)((sound_ahead - level + 159) / 160);
}

/* Sound as it leaves the mixer: 32 kHz stereo frames, left then right. What comes with the queue already long is
 * dropped: the retraces' clock can run ahead of the speakers', and waiting for them would hold the game. */
void port_live_sound(const int16_t *frames, unsigned count)
{
    static const int16_t silence[2 * 640];
    static int mute = -1;
    int queued;

    if (!port_live_open() || port_fast) return;
    if (mute < 0) mute = port_setting_number("SOAL_MUTE", 0) != 0;
    queued = sound_queued();
    if (queued == 0) sound_dry++;
    if (queued < 0 || (unsigned)queued > sound_ahead + 1280 || count > 640) {
        sound_dropped += count;
        return;
    }
    sdl.QueueAudio(speakers, mute ? silence : frames, count * 4); /* muted, the same way at no volume */
    sound_given += count;
}

/* -- the picture ------------------------------------------------------------------------------------ */

int port_live_gl_start(void)
{
    if (!port_live_open()) return 0;
    context = sdl.GL_CreateContext(window);
    if (!context || sdl.GL_MakeCurrent(window, context) != 0) {
        port_log("GL: no OpenGL 4.2 (%s): drawing in software", sdl.GetError());
        if (context) port_live_gl_stop();
        return 0;
    }
    sdl.GL_SetSwapInterval(0); /* port_live_frame keeps the time, not the display */
    with_gl = 1;
    return 1;
}

void port_live_gl_stop(void)
{
    with_gl = 0;
    sdl.GL_DeleteContext(context);
    context = NULL;
}

void *port_live_gl_function(const char *name) { return sdl.GL_GetProcAddress(name); }

static unsigned swapped_at; /* the retrace */

void port_live_gl_swap(void)
{
    sdl.GL_SwapWindow(window);
    swapped_at = port_frame;
    bottom_on_window = bottom_version;
    redraw = 0;
}

/* The software renderer's frame, 640x480 R G B, and the bottom screen, as textures of SDL's own renderer. */
static void show_software(const uint8_t *rgb, uint8_t *pixels)
{
    static SDL_Renderer *renderer;
    static SDL_Texture *top_texture, *bottom_texture;
    static int tried;
    LiveLayout layout;
    SDL_Rect box;

    if (!renderer) {
        if (tried) return;
        tried = 1;
        renderer = sdl.CreateRenderer(window, -1, 0);
        if (renderer) {
            top_texture = sdl.CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, TOP_WIDTH,
                                            TOP_HEIGHT);
            bottom_texture = sdl.CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,
                                               BOTTOM_WIDTH, BOTTOM_HEIGHT);
        }
        if (!top_texture || !bottom_texture) {
            port_log("the window shows nothing: %s", sdl.GetError());
            renderer = NULL;
            return;
        }
        sdl.SetRenderDrawColor(renderer, 0, 0, 0, 255);
    }
    port_live_layout(&layout);
    sdl.UpdateTexture(top_texture, NULL, rgb, TOP_WIDTH * 3);
    if (bottom_on_window != bottom_version) sdl.UpdateTexture(bottom_texture, NULL, bottom, BOTTOM_WIDTH * 4);
    bottom_on_window = bottom_version;
    sdl.RenderClear(renderer);
    box.x = layout.top.x, box.y = layout.top.y, box.w = layout.top.width, box.h = layout.top.height;
    sdl.RenderCopy(renderer, top_texture, NULL, &box);
    box.x = layout.bottom.x, box.y = layout.bottom.y, box.w = layout.bottom.width, box.h = layout.bottom.height;
    sdl.RenderCopy(renderer, bottom_texture, NULL, &box);
    if (pixels) sdl.RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_RGBA32, pixels, layout.width * 4);
    sdl.RenderPresent(renderer);
}

/* SOAL_WINDOW_SHOT: the window shown once more, and what it then shows written. */
static char shot_folder[400];
static unsigned shot_every;

static void shoot(const uint8_t *rgb)
{
    LiveLayout layout;
    uint8_t *pixels;
    char path[500];
    int k;

    port_live_layout(&layout);
    pixels = calloc((size_t)layout.width * (size_t)layout.height, 4);
    if (!pixels) return;
    if (with_gl) gfx_gl_show(pixels);
    else show_software(rgb, pixels);
    for (k = 0; k < layout.width * layout.height; k++) memmove(pixels + 3 * k, pixels + 4 * k, 3);
    snprintf(path, sizeof path, "%s/window-%06u.png", shot_folder, port_frame);
    if (!port_write_png(path, pixels, layout.width, layout.height)) port_log("cannot write %s", path);
    free(pixels);
}

static unsigned left_out; /* frames */

int port_live_behind(void) /* port_host.h */
{
    static int allowed = -1, running;

    if (allowed < 0) allowed = port_setting_number("SOAL_WINDOW_SKIP", 1) != 0;
    /* `due` is when the retrace before this moment should have been: less than two retraces after it is in time, since
     * the game makes a frame every second one. One frame in five is drawn however late the run is. */
    if (!allowed || running == 4 || seconds() - due < 2.0 * RETRACE) {
        running = 0;
        return 0;
    }
    running++, left_out++;
    return 1;
}

/* SOAL_TRACE=time: how long the game and the drawing took, without the waiting, and what became of the sound. */
static void log_pace(double now)
{
    static double since, total, longest;
    static unsigned count, late, given;
    double busy = last_end > 0.0 ? now - last_end : 0.0;

    if (since <= 0.0) since = now;
    total += busy;
    if (busy > longest) longest = busy;
    if (now > due) late++;
    if (++count < 600) return;
    port_log("live: frame %u, last 600 retraces: %.1f a second, %.2f ms of work each on average, %.1f ms the longest, "
             "%u late, %u frames not drawn; sound: %.0f frames a second, none waiting %u times, %u dropped, opened "
             "again %u times", port_frame, 600.0 / (now - since), total / 600.0 * 1000.0, longest * 1000.0, late,
             left_out, (sound_given - given) / (now - since), sound_dry, sound_dropped, sound_opened);
    since = now, total = longest = 0.0, count = late = 0, given = sound_given;
    left_out = sound_dry = sound_dropped = sound_opened = 0;
}

/* Called once per retrace with the last frame of the software renderer (640x480, R G B, top row first): shows it, or
 * what changed below OpenGL's (gfx_gl.c shows those as they are finished), answers the system, and waits until a
 * 59.94th of a second has passed since the last call, so that the game runs at the console's speed. */
void port_live_frame(const uint8_t *rgb)
{
    static int first = 1;
    double now;

    if (!port_live_open()) return;
    if (first) (void)sscanf(port_setting("SOAL_WINDOW_SHOT", ""), "%399[^,],%u", shot_folder, &shot_every);
    first = 0;
    answer_system();
    if (port_fast) { /* the boot before SOAL_SCENE's scene: no picture, no waiting */
        due = seconds();
        return;
    }
    take_bottom();
    if (shot_every && port_frame % shot_every == 0) shoot(rgb);
    else if (!with_gl) show_software(rgb, NULL);
    else if (redraw || (bottom_on_window != bottom_version && port_frame - swapped_at > 1)) gfx_gl_show(NULL);
    due += RETRACE;
    now = seconds();
    if (port_trace("time")) log_pace(now);
    if (now > due + 0.25) due = now; /* far behind (a long load, a stopped program): do not try to catch up */
    while (now < due) {
        struct timespec wait = {0, (long)((due - now) * 1.0e9)};
        nanosleep(&wait, NULL);
        now = seconds();
    }
    last_end = now;
}

#elif !defined(_WIN32) && !defined(__3DS__) /* no window on this system: the port runs headless */

int port_live_open(void) { return 0; }
void port_live_frame(const uint8_t *rgb) { (void)rgb; }
void port_live_sound(const int16_t *frames, unsigned count) { (void)frames; (void)count; }
int port_live_sound_blocks(unsigned pending) { (void)pending; return -1; }
int port_live_behind(void) { return 0; }
void port_live_pad(PortPad *pad) { memset(pad, 0, sizeof *pad); }
void port_live_touch(int *down, int *x, int *y) { *down = *x = *y = 0; }
void port_live_rumble(int on) { (void)on; }
void port_live_title(const char *note) { (void)note; }

#endif
