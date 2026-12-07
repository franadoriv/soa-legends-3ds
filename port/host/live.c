/* The port run live: a window with the picture, the sound on the speakers and a controller, in real
 * time. Host code (docs/port.md, "Running live").
 *
 * This file is the Windows form, on the system's own interfaces (a window with GDI, waveOut, the
 * keyboard and XInput), so that the program needs nothing beside itself. Other systems get the
 * headless port only, until a form of this file for them exists (the interface in port_host.h is
 * what an SDL version would implement).
 *
 * SOAL_WINDOW=1 or 0 asks for the window or forbids it; unset, a run that is not scripted (no
 * SOAL_FRAMES, SOAL_DUMP, SOAL_VIDEO or SOAL_WAV) gets one. SOAL_SCALE is the window's size in
 * multiples of 640x480 (default 2); SOAL_MUTE=1 keeps the speakers silent.
 *
 * Keys: Enter is START; Z, X, A, S are A, B, X, Y; C is Z; Q and W are L and R; the arrows are the
 * control pad; T, F, G, H the main stick; I, J, K, L the C stick; Escape leaves. An XInput controller
 * maps as it is laid out: its sticks, pad and face buttons, Start, the triggers as L and R, the right
 * shoulder as Z. The controller is the first of the system's four that answers, whichever slot it
 * has, and one plugged in later is found within a second. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <xinput.h>

#define WIDTH 640
#define HEIGHT 480
#define TITLE "Skies of Arcadia Legends (PC port)"
#define SOUND_BUFFERS 16
#define SOUND_FRAMES 800 /* 25 ms each at 32 kHz */

static int live = -1, with_gl;
static HWND window;
static HDC window_dc;
static int scale = 2;
static LARGE_INTEGER frequency, due, last_end;
static HWAVEOUT wave;
static WAVEHDR headers[SOUND_BUFFERS];
static int16_t sound[SOUND_BUFFERS][SOUND_FRAMES * 2];
static int filling = -1, filled;
static unsigned sound_written, sound_failed, sound_dropped;

static LRESULT CALLBACK on_message(HWND handle, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_CLOSE || (message == WM_KEYDOWN && wparam == VK_ESCAPE)) {
        port_log("the window was closed at frame %u", port_frame);
        exit(0);
    }
    return DefWindowProcA(handle, message, wparam, lparam);
}

static void open_sound(void)
{
    WAVEFORMATEX format;
    int i;

    memset(&format, 0, sizeof format);
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = 32000;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 4;
    format.nAvgBytesPerSec = 32000 * 4;
    if (waveOutOpen(&wave, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
        port_log("no sound output: the run goes on without sound");
        wave = NULL;
        return;
    }
    /* Muted, the sound still goes all the way to the device, at no volume: the same path, silent. */
    if (port_setting_number("SOAL_MUTE", 0)) waveOutSetVolume(wave, 0);
    else waveOutSetVolume(wave, 0xFFFFFFFF);
    for (i = 0; i < SOUND_BUFFERS; i++) {
        headers[i].lpData = (char *)sound[i];
        headers[i].dwBufferLength = sizeof sound[i];
        headers[i].dwFlags = 0;
    }
}

int port_live_open(void)
{
    WNDCLASSA class;
    RECT box;
    long wanted;

    if (live >= 0) return live;
    live = 0;
    wanted = port_setting_number("SOAL_WINDOW", -1);
    if (wanted < 0) {
        wanted = !getenv("SOAL_FRAMES") && !getenv("SOAL_DUMP") && !getenv("SOAL_VIDEO") && !getenv("SOAL_WAV");
    }
    if (!wanted) return 0;
    scale = (int)port_setting_number("SOAL_SCALE", 2);
    if (scale < 1) scale = 1;
    memset(&class, 0, sizeof class);
    class.lpfnWndProc = on_message;
    class.hInstance = GetModuleHandleA(NULL);
    class.hCursor = LoadCursorA(NULL, IDC_ARROW);
    class.lpszClassName = "soal-port";
    RegisterClassA(&class);
    box.left = box.top = 0, box.right = WIDTH * scale, box.bottom = HEIGHT * scale;
    AdjustWindowRect(&box, WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME | WS_MAXIMIZEBOX), FALSE);
    window = CreateWindowExA(0, class.lpszClassName, TITLE,
                             WS_OVERLAPPEDWINDOW & ~(WS_THICKFRAME | WS_MAXIMIZEBOX), CW_USEDEFAULT, CW_USEDEFAULT,
                             box.right - box.left, box.bottom - box.top, NULL, NULL, class.hInstance, NULL);
    if (!window) {
        port_log("cannot open a window (error %lu): the run goes on without one", GetLastError());
        return 0;
    }
    ShowWindow(window, SW_SHOWNORMAL);
    window_dc = GetDC(window);
    timeBeginPeriod(1); /* so that Sleep waits a millisecond when asked to */
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&due);
    open_sound();
    live = 1;
    port_log("running live in a %dx%d window", WIDTH * scale, HEIGHT * scale);
    return 1;
}

/* Called once per retrace with the last finished frame (640x480, R G B bytes, top row first): shows
 * it, lets the window answer the system, and waits until a 59.94th of a second has passed since the
 * last call, so that the game runs at the console's speed. */
void port_live_frame(const uint8_t *rgb)
{
    static uint8_t pixels[WIDTH * HEIGHT * 4];
    static BITMAPINFO info;
    LARGE_INTEGER now;
    MSG message;
    int i;

    if (!port_live_open()) return;
    if (port_fast) { /* the boot before SOAL_SCENE's scene: no picture, no waiting */
        while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        QueryPerformanceCounter(&due);
        return;
    }
    if (!with_gl) { /* the software rasterizer's frame; the graphics card shows its own (gfx_gl.c) */
        for (i = 0; i < WIDTH * HEIGHT; i++) { /* the system's bitmaps are blue, green, red */
            pixels[4 * i] = rgb[3 * i + 2], pixels[4 * i + 1] = rgb[3 * i + 1], pixels[4 * i + 2] = rgb[3 * i];
        }
        info.bmiHeader.biSize = sizeof info.bmiHeader;
        info.bmiHeader.biWidth = WIDTH;
        info.bmiHeader.biHeight = -HEIGHT; /* top row first */
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        StretchDIBits(window_dc, 0, 0, WIDTH * scale, HEIGHT * scale, 0, 0, WIDTH, HEIGHT, pixels, &info,
                      DIB_RGB_COLORS, SRCCOPY);
    }
    while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    due.QuadPart += frequency.QuadPart * 1001 / 60000;
    QueryPerformanceCounter(&now);
    if (port_trace("time")) { /* how long the game and the drawing took, without the waiting */
        static double total, longest;
        static unsigned count, late;
        double busy = last_end.QuadPart ? (double)(now.QuadPart - last_end.QuadPart) / (double)frequency.QuadPart : 0.0;
        total += busy, count++;
        if (busy > longest) longest = busy;
        if (now.QuadPart > due.QuadPart) late++;
        if (count == 600) {
            port_log("live: frame %u, last 600 retraces: %.2f ms of work each on average, %.1f ms the longest, %u late; "
                     "sound so far: %u buffers to the device, %u refused, %u frames dropped", port_frame,
                     total / 600.0 * 1000.0, longest * 1000.0, late, sound_written, sound_failed, sound_dropped);
            total = longest = 0.0, count = late = 0;
        }
    }
    if (now.QuadPart > due.QuadPart + frequency.QuadPart / 4) {
        due = now; /* far behind (a slow frame, a dragged window): do not try to catch up */
    } else {
        while (now.QuadPart < due.QuadPart) {
            LONGLONG left = (due.QuadPart - now.QuadPart) * 1000 / frequency.QuadPart;
            Sleep(left > 1 ? (DWORD)(left - 1) : 0);
            QueryPerformanceCounter(&now);
        }
    }
    if (port_trace("time")) QueryPerformanceCounter(&last_end);
}

/* The retraces keep the sound's time here (sound.c). */
int port_live_sound_blocks(unsigned pending)
{
    (void)pending;
    return -1;
}

/* Sound as it leaves the mixer: 32 kHz stereo frames, left then right. Buffers of 25 ms are handed
 * to the system as they fill; when all are still playing, the sound that does not fit is dropped. */
void port_live_sound(const int16_t *frames, unsigned count)
{
    unsigned i;

    if (!port_live_open() || !wave || port_fast) return;
    for (i = 0; i < count; i++) {
        if (filling < 0) {
            int k;
            for (k = 0; k < SOUND_BUFFERS; k++) {
                if (!(headers[k].dwFlags & WHDR_PREPARED) || (headers[k].dwFlags & WHDR_DONE)) break;
            }
            if (k == SOUND_BUFFERS) {
                sound_dropped += count - i;
                return;
            }
            if (headers[k].dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(wave, &headers[k], sizeof headers[k]);
            filling = k, filled = 0;
        }
        sound[filling][2 * filled] = frames[2 * i];
        sound[filling][2 * filled + 1] = frames[2 * i + 1];
        if (++filled == SOUND_FRAMES) {
            headers[filling].dwFlags = 0;
            if (waveOutPrepareHeader(wave, &headers[filling], sizeof headers[filling]) != MMSYSERR_NOERROR ||
                waveOutWrite(wave, &headers[filling], sizeof headers[filling]) != MMSYSERR_NOERROR) {
                sound_failed++;
            }
            sound_written++;
            filling = -1;
        }
    }
}

/* An OpenGL context on the window, for gfx_gl.c: the only part of that renderer that is system code. */
int port_live_gl_start(void)
{
    PIXELFORMATDESCRIPTOR format;
    HGLRC context;
    BOOL (WINAPI *swap_interval)(int);

    if (!port_live_open()) return 0;
    memset(&format, 0, sizeof format);
    format.nSize = sizeof format;
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 32;
    if (!SetPixelFormat(window_dc, ChoosePixelFormat(window_dc, &format), &format)) return 0;
    context = wglCreateContext(window_dc);
    if (!context || !wglMakeCurrent(window_dc, context)) return 0;
    swap_interval = (BOOL (WINAPI *)(int))wglGetProcAddress("wglSwapIntervalEXT");
    if (swap_interval) swap_interval(0); /* port_live_frame keeps the time, not the display */
    with_gl = 1;
    return 1;
}

void *port_live_gl_function(const char *name)
{
    void *function = (void *)wglGetProcAddress(name);
    return function ? function : (void *)GetProcAddress(GetModuleHandleA("opengl32.dll"), name);
}

void port_live_gl_swap(void)
{
    SwapBuffers(window_dc);
}

void port_live_size(int *width, int *height)
{
    *width = WIDTH * scale, *height = HEIGHT * scale;
}

static int held(int key)
{
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}

static int8_t axis(int value)
{
    /* The console's sticks reach about 100 of 127; a dead zone keeps a resting stick at zero. */
    int scaled = value * 100 / 32767;
    return (int8_t)(scaled > -15 && scaled < 15 ? 0 : scaled);
}

/* A note after the window's title (the scene selector's number, debug.c), or none; nothing without
 * a window. */
void port_live_title(const char *note)
{
    char text[160];

    if (!window) return;
    if (note && *note) {
        snprintf(text, sizeof text, "%s - %s", TITLE, note);
        SetWindowTextA(window, text);
    } else {
        SetWindowTextA(window, TITLE);
    }
}

/* The XInput controller: the first of the four slots that answers. Asking an empty slot is slow, so
 * while there is none the slots are asked again only once in sixty calls (a second of frames). */
static int controller_slot = -1;

static int controller(XINPUT_STATE *state)
{
    static unsigned wait;
    DWORD slot;

    if (controller_slot >= 0) {
        if (XInputGetState((DWORD)controller_slot, state) == ERROR_SUCCESS) return 1;
        port_log("the controller in XInput slot %d left", controller_slot);
        controller_slot = -1;
        wait = 0;
    }
    if (wait) {
        wait--;
        return 0;
    }
    wait = 60;
    for (slot = 0; slot < XUSER_MAX_COUNT; slot++) {
        if (XInputGetState(slot, state) == ERROR_SUCCESS) {
            controller_slot = (int)slot;
            port_log("a controller answers in XInput slot %d", controller_slot);
            return 1;
        }
    }
    return 0;
}

/* The controller in port 1, in the console's terms: the button bits of PADStatus, the two sticks and
 * the two triggers. The keyboard counts only while the window is in front. */
void port_live_pad(PortPad *pad)
{
    XINPUT_STATE state;

    memset(pad, 0, sizeof *pad);
    if (!port_live_open()) return;
    if (GetForegroundWindow() == window) {
        if (held(VK_RETURN)) pad->buttons |= 0x1000;
        if (held('Z')) pad->buttons |= 0x0100;
        if (held('X')) pad->buttons |= 0x0200;
        if (held('A')) pad->buttons |= 0x0400;
        if (held('S')) pad->buttons |= 0x0800;
        if (held('C')) pad->buttons |= 0x0010;
        if (held('Q')) pad->buttons |= 0x0040, pad->trigger_left = 255;
        if (held('W')) pad->buttons |= 0x0020, pad->trigger_right = 255;
        if (held(VK_LEFT)) pad->buttons |= 0x0001;
        if (held(VK_RIGHT)) pad->buttons |= 0x0002;
        if (held(VK_DOWN)) pad->buttons |= 0x0004;
        if (held(VK_UP)) pad->buttons |= 0x0008;
        pad->stick_x = (int8_t)(held('H') ? 100 : held('F') ? -100 : 0);
        pad->stick_y = (int8_t)(held('T') ? 100 : held('G') ? -100 : 0);
        pad->c_x = (int8_t)(held('L') ? 100 : held('J') ? -100 : 0);
        pad->c_y = (int8_t)(held('I') ? 100 : held('K') ? -100 : 0);
    }
    if (controller(&state)) {
        const XINPUT_GAMEPAD *g = &state.Gamepad;
        if (g->wButtons & XINPUT_GAMEPAD_START) pad->buttons |= 0x1000;
        if (g->wButtons & XINPUT_GAMEPAD_A) pad->buttons |= 0x0100;
        if (g->wButtons & XINPUT_GAMEPAD_B) pad->buttons |= 0x0200;
        if (g->wButtons & XINPUT_GAMEPAD_X) pad->buttons |= 0x0400;
        if (g->wButtons & XINPUT_GAMEPAD_Y) pad->buttons |= 0x0800;
        if (g->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) pad->buttons |= 0x0010;
        if (g->wButtons & XINPUT_GAMEPAD_DPAD_LEFT) pad->buttons |= 0x0001;
        if (g->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) pad->buttons |= 0x0002;
        if (g->wButtons & XINPUT_GAMEPAD_DPAD_DOWN) pad->buttons |= 0x0004;
        if (g->wButtons & XINPUT_GAMEPAD_DPAD_UP) pad->buttons |= 0x0008;
        if (g->bLeftTrigger > 200) pad->buttons |= 0x0040;
        if (g->bRightTrigger > 200) pad->buttons |= 0x0020;
        if (g->bLeftTrigger > pad->trigger_left) pad->trigger_left = g->bLeftTrigger;
        if (g->bRightTrigger > pad->trigger_right) pad->trigger_right = g->bRightTrigger;
        if (axis(g->sThumbLX)) pad->stick_x = axis(g->sThumbLX);
        if (axis(g->sThumbLY)) pad->stick_y = axis(g->sThumbLY);
        if (axis(g->sThumbRX)) pad->c_x = axis(g->sThumbRX);
        if (axis(g->sThumbRY)) pad->c_y = axis(g->sThumbRY);
    }
}

/* The motor of the XInput controller, if there is one; nothing in a headless run. */
void port_live_rumble(int on)
{
    static int state;
    XINPUT_VIBRATION vibration;

    if (on == state || !port_live_open()) return;
    state = on;
    if (controller_slot < 0) return;
    vibration.wLeftMotorSpeed = vibration.wRightMotorSpeed = (WORD)(on ? 0xFFFF : 0);
    XInputSetState((DWORD)controller_slot, &vibration);
}

#else /* no window on this system yet: the port runs headless */

int port_live_open(void) { return 0; }
void port_live_frame(const uint8_t *rgb) { (void)rgb; }
void port_live_sound(const int16_t *frames, unsigned count) { (void)frames; (void)count; }
int port_live_sound_blocks(unsigned pending) { (void)pending; return -1; }
void port_live_pad(PortPad *pad) { memset(pad, 0, sizeof *pad); }
void port_live_rumble(int on) { (void)on; }
void port_live_title(const char *note) { (void)note; }

#endif
