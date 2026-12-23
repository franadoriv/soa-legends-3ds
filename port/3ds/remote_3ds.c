/* A debugging server in the port on a New 3DS, so that the PC can look and press without anyone at the
 * console (tools/3ds/remote.py). A thread of its own, of a priority above the game's and
 * blocked in the network calls the rest of the time, listens on TCP port 5001; each connection sends one
 * command line and reads the answer:
 *
 *   shot [top|bottom]       the screen's buffer as libctru keeps it: "shot SCREEN WIDTH HEIGHT FORMAT
 *                           BYTES\n" and the bytes (the top screen: 240x400, BGR8, columns from the left,
 *                           each from the bottom up; remote.py turns it into a picture)
 *   shot top RETRACE        the first frame shown that the game made at that retrace or later (remote.py
 *                           measure): the header ends with the retrace it was made at
 *   press NAMES FRAMES      the buttons (A, B, X, Y, START, L, R, Z, UP, DOWN, LEFT, RIGHT, STICK_UP,
 *                           STICK_DOWN, STICK_LEFT, STICK_RIGHT, C_UP, C_DOWN, C_LEFT, C_RIGHT; joined by
 *                           +) held for FRAMES retraces from now, added to the console's own (live_3ds.c)
 *   status [RETRACE]        the retrace, the time a retrace took over the last 60, retraces a second;
 *                           since the last status (from which this one counts again), the time by kind of
 *                           work and port_host.h's counts for each frame drawn. With RETRACE, taken when
 *                           the game reaches that retrace (remote.py measure), waiting a minute at most
 *   retrace                 "retrace N\n" only, the counts left alone
 *   log [FROM]              the log from byte FROM (default: its last 4096 bytes), at most 64 KB:
 *                           "log NEXT BYTES\n" and the bytes; remote.py follows it by asking from NEXT
 *   get PATH [FROM]         a file of the SD card (the log of the run before, sdmc:/3ds/soal/log-before.txt,
 *                           which sys_3ds.c keeps at each start; Luma3DS's exception dumps in
 *                           sdmc:/luma/dumps/arm11) from byte FROM, at most 64 KB: "file NEXT BYTES\n"
 *                           and the bytes
 *   list FOLDER             the folder's entries, a line each ("NAME BYTES", "NAME/" for a folder):
 *                           "list BYTES\n" and the text
 *   put BYTES               a new program, BYTES of a 3dsx, saved as sdmc:/3ds/soal/soal-NNNNNNNN.3dsx, a
 *                           name of its own (below)
 *   put BYTES sdmc:/PATH    any file of the SD card (an installable title for FBI...), its folders made; written
 *                           as PATH.part first
 *   restart [NAME=VALUE...] the program ends and the Homebrew Launcher's loader starts the program put last
 *                           (or this one again) with those settings, after the RomFS's
 *
 * The restart asks Luma3DS's loader port hb:ldr for the next program, as the Homebrew Launcher does when
 * it starts one (new-hbmenu's loaders/rosalina.c). On the user's New 3DS (2026-12-04) a restart into a
 * file of the same name as the program loaded before started that program again, the old one, and the
 * arguments given to hb:ldr did not reach it: so every program put gets a new name, the older ones are
 * deleted when the next starts, and the settings go in sdmc:/3ds/soal/restart.txt, which sys_3ds.c reads
 * and deletes. When the port cannot be reached the answer says so. After the
 * game's end or a fatal error the server keeps answering while the report is served (sys_3ds.c), so a new
 * build can be sent; a program whose game thread hangs is ended by this thread when a restart is asked
 * (restart_if_stuck), and one that takes the whole console down needs it reset by hand. SOAL_REMOTE=0 leaves
 * the server out. */
#include <3ds.h>

#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "port_host.h"
#include "bottom_map.h"

#define REMOTE_PORT 5001
#define FOLDER "sdmc:/3ds/soal"
#define PUT_PREFIX "soal-" /* the programs put: soal-NNNNNNNN.3dsx */
#define RESTART_SETTINGS FOLDER "/restart.txt"
#define LOG_PATH FOLDER "/log.txt"
#define ARGUMENT_BYTES 0x400 /* new-hbmenu's ENTRY_ARGBUFSIZE: argc, then the arguments, each ending in 0 */

int port_3ds_sockets(void);                         /* sys_3ds.c */
void port_3ds_timing(uint32_t *retraces, double *ms); /* sys_3ds.c */
void port_3ds_end_forced(void);                       /* sys_3ds.c */
void port_3ds_time_spent(int thread, uint64_t out[PORT_TIME_KINDS]);
extern uint32_t gfx_pica_frames_shown;              /* gfx_pica.c */
extern uint32_t gfx_pica_gaps[4];                  /* gfx_pica.c */
extern uint32_t port_3ds_sound_out[9];             /* live_3ds.c: buffers, dry, silent us, dropped, ahead by range */

static Thread thread;
static volatile int stopping, restart_wanted;
static int wifi_known;
static LightLock lock;
static uint32_t held_buttons, held_until;
static char where[32]; /* the address and port listened on */
static int8_t held_stick[4]; /* x, y, c x, c y */
static char restart_arguments[ARGUMENT_BYTES] __attribute__((aligned(4)));
static int server = -1;
static char self_path[256], next_path[256]; /* this program's file; the one put last ("" for none) */

/* -- the buttons --------------------------------------------------------------------------------------- */

static const struct {
    const char *name;
    uint32_t bits; /* PADStatus's button bits */
    int axis, value;
} buttons[] = {
    {"A", 0x0100, -1, 0},       {"B", 0x0200, -1, 0},       {"X", 0x0400, -1, 0},     {"Y", 0x0800, -1, 0},
    {"START", 0x1000, -1, 0},   {"Z", 0x0010, -1, 0},       {"L", 0x0040, -1, 0},     {"R", 0x0020, -1, 0},
    {"LEFT", 0x0001, -1, 0},    {"RIGHT", 0x0002, -1, 0},   {"DOWN", 0x0004, -1, 0},  {"UP", 0x0008, -1, 0},
    {"STICK_LEFT", 0, 0, -100}, {"STICK_RIGHT", 0, 0, 100}, {"STICK_DOWN", 0, 1, -100}, {"STICK_UP", 0, 1, 100},
    {"C_LEFT", 0, 2, -100},     {"C_RIGHT", 0, 2, 100},     {"C_DOWN", 0, 3, -100},   {"C_UP", 0, 3, 100},
};

/* The clock of what the PC holds: the retraces, and the retraces the game waited for the debug menu (live_3ds.c,
 * port_3ds_remote_pause), so that presses end while the game waits too. */
static uint32_t paused;

void port_3ds_remote_pause(void)
{
    __atomic_add_fetch(&paused, 1, __ATOMIC_RELAXED);
}

static uint32_t clock_now(void)
{
    uint32_t now;
    port_3ds_timing(&now, NULL);
    return now + __atomic_load_n(&paused, __ATOMIC_RELAXED);
}

/* What the PC holds, added to the console's buttons (live_3ds.c's port_live_pad). */
void port_3ds_remote_pad(PortPad *pad)
{
    uint32_t now;

    if (!thread) return;
    now = clock_now();
    LightLock_Lock(&lock);
    if (now < held_until) {
        pad->buttons |= (uint16_t)held_buttons;
        if (held_buttons & 0x0040) pad->trigger_left = 255;
        if (held_buttons & 0x0020) pad->trigger_right = 255;
        if (held_stick[0]) pad->stick_x = held_stick[0];
        if (held_stick[1]) pad->stick_y = held_stick[1];
        if (held_stick[2]) pad->c_x = held_stick[2];
        if (held_stick[3]) pad->c_y = held_stick[3];
    }
    LightLock_Unlock(&lock);
}

static int press(char *names, uint32_t frames, char *answer, size_t size)
{
    uint32_t bits = 0, now;
    int8_t stick[4] = {0, 0, 0, 0};
    char *name, *save = NULL;
    size_t i;

    for (name = strtok_r(names, "+", &save); name; name = strtok_r(NULL, "+", &save)) {
        for (i = 0; i < sizeof buttons / sizeof buttons[0]; i++) {
            if (strcasecmp(name, buttons[i].name) == 0) break;
        }
        if (i == sizeof buttons / sizeof buttons[0]) {
            snprintf(answer, size, "error: no button %s\n", name);
            return 0;
        }
        bits |= buttons[i].bits;
        if (buttons[i].axis >= 0) stick[buttons[i].axis] = (int8_t)buttons[i].value;
    }
    now = clock_now();
    LightLock_Lock(&lock);
    held_buttons = bits;
    memcpy(held_stick, stick, sizeof stick);
    held_until = now + frames;
    LightLock_Unlock(&lock);
    snprintf(answer, size, "ok: held from retrace %lu to %lu\n", (unsigned long)now, (unsigned long)(now + frames));
    return 1;
}

/* -- the connection ------------------------------------------------------------------------------------ */

/* The client's socket blocks, and one client is served at a time: a connection that died on the way (the PC gave up,
 * the network lost its end) left the thread waiting in recv or send for minutes, and every later command timed out
 * (2026-12-08: an upload stopped at 727 MB; a log read after a send). So each wait is CLIENT_WAIT ms at most. */
#define CLIENT_WAIT 30000

static int client_ready(int client, int events)
{
    struct pollfd watch = {client, events, 0};
    int n = poll(&watch, 1, CLIENT_WAIT);
    if (n == 0) {
        uint32_t retrace = 0;
        port_3ds_timing(&retrace, NULL);
        port_log("remote: the client was silent for %d s at retrace %lu: dropped", CLIENT_WAIT / 1000,
                 (unsigned long)retrace);
    }
    return n > 0;
}

static int send_all(int client, const void *data, size_t size)
{
    const char *at = data;
    while (size) {
        ssize_t n = client_ready(client, POLLOUT) ? send(client, at, size > 0x10000 ? 0x10000 : size, 0) : -1;
        if (n <= 0) return 0;
        at += n, size -= (size_t)n;
    }
    return 1;
}

static int send_text(int client, const char *text)
{
    return send_all(client, text, strlen(text));
}

static int read_line(int client, char *line, size_t size)
{
    size_t used = 0;
    while (used + 1 < size) {
        char c;
        ssize_t n = client_ready(client, POLLIN) ? recv(client, &c, 1, 0) : -1;
        if (n <= 0) return 0;
        if (c == '\n') break;
        if (c != '\r') line[used++] = c;
    }
    line[used] = '\0';
    return 1;
}

int gfx_pica_shot_ask(uint32_t retrace);                                                               /* gfx_pica.c */
const uint8_t *gfx_pica_shot_get(uint32_t *bytes, uint16_t *columns, uint16_t *rows, uint32_t *made_at); /* gfx_pica.c */

/* With `at` (the top screen only), the first frame shown that the game made at that retrace or later, copied by the
 * drawing thread (gfx_pica.c), waiting a minute at most; the header then ends with the retrace it was made at. */
/* "burst FROM TO STEP [left]": exact shots of the top screen (as "shot top RETRACE" takes them) of the frames made at FROM,
 * FROM + STEP... up to TO, kept in linear memory while they come (at most 40, as many as it gives) and written after
 * the last to sdmc:/3ds/soal/burst/RETRACE.bin (the shot's header line, then its bytes): the network takes about a
 * second and a half a shot, and the user's SD card several seconds. A frame missed while one is copied is taken at the
 * next frame made (its file says when). remote.py burst asks for one and fetches the files. */
#define BURST_MOST 40

static void burst(int client, const char *from_text, const char *to_text, const char *step_text, const char *eyes)
{
    static const char *const names[] = {"RGBA8", "BGR8", "RGB565", "RGB5A1", "RGBA4"};
    uint32_t from = from_text ? (uint32_t)strtoul(from_text, NULL, 10) : 0;
    uint32_t to = to_text ? (uint32_t)strtoul(to_text, NULL, 10) : 0;
    uint32_t step = step_text ? (uint32_t)strtoul(step_text, NULL, 10) : 1, wanted, count = 0, written = 0, room, i;
    uint32_t sizes[BURST_MOST], made[BURST_MOST];
    uint16_t columns[BURST_MOST], rows[BURST_MOST];
    GSPGPU_FramebufferFormat format = gfxGetScreenFormat(GFX_TOP);
    /* a BGR8 frame of the 400 mode, both eyes, or with "left" its first (the left eye's): the 800 mode ends it */
    const int left = eyes && strcmp(eyes, "left") == 0;
    const uint32_t one = 400 * 240 * 3 * (left ? 1 : 2);
    uint8_t *memory = NULL;
    char answer[96];

    if (!from || to < from || !step) {
        send_text(client, "error: burst FROM TO STEP\n");
        return;
    }
    room = (to - from) / step + 1;
    if (room > BURST_MOST) room = BURST_MOST;
    while (room && !(memory = linearAlloc((size_t)room * one))) room--;
    if (!memory) {
        send_text(client, "error: no memory for a burst\n");
        return;
    }
    for (wanted = from; wanted <= to && count < room && !stopping;) {
        uint32_t bytes = 0, made_at = 0;
        uint16_t c = 0, r = 0;
        const uint8_t *taken = NULL;
        int waited;
        if (!gfx_pica_shot_ask(wanted)) break;
        for (waited = 0; waited < 60000 && !stopping; waited++) {
            if ((taken = gfx_pica_shot_get(&bytes, &c, &r, &made_at))) break;
            svcSleepThread(1000000);
        }
        if (!taken) break;
        if (left && bytes == 2 * one) bytes = one;
        if (bytes > one) break;
        memcpy(memory + (size_t)count * one, taken, bytes);
        sizes[count] = bytes, made[count] = made_at, columns[count] = c, rows[count] = r;
        count++;
        wanted = (made_at > wanted ? made_at : wanted) + step; /* a frame taken late moves the rest on */
    }
    mkdir("sdmc:/3ds/soal/burst", 0777);
    { /* an earlier burst's shots taken away, so that the folder holds only this one's */
        DIR *old = opendir("sdmc:/3ds/soal/burst");
        struct dirent *entry;
        char path[300];
        while (old && (entry = readdir(old))) {
            size_t length = strlen(entry->d_name);
            if (length < 4 || strcmp(entry->d_name + length - 4, ".bin")) continue;
            snprintf(path, sizeof path, "sdmc:/3ds/soal/burst/%s", entry->d_name);
            unlink(path);
        }
        if (old) closedir(old);
    }
    for (i = 0; i < count; i++) {
        char path[64], header[96];
        int file;
        snprintf(path, sizeof path, "sdmc:/3ds/soal/burst/%05lu.bin", (unsigned long)made[i]);
        snprintf(header, sizeof header, "shot top %u %u %s %lu %lu\n", columns[i], rows[i],
                 names[format < 5 ? format : 1], (unsigned long)sizes[i], (unsigned long)made[i]);
        /* two writes, each one call of the file service (newlib's stream wrote 1 KB a call) */
        if ((file = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666)) >= 0) {
            if (write(file, header, strlen(header)) > 0 &&
                write(file, memory + (size_t)i * one, sizes[i]) == (ssize_t)sizes[i])
                written++;
            close(file);
        }
    }
    linearFree(memory);
    snprintf(answer, sizeof answer, "burst %lu taken, %lu written\n", (unsigned long)count, (unsigned long)written);
    send_text(client, answer);
}

static void shot(int client, const char *which, const char *at)
{
    gfxScreen_t screen = which && strcmp(which, "bottom") == 0 ? GFX_BOTTOM : GFX_TOP;
    GSPGPU_FramebufferFormat format = gfxGetScreenFormat(screen);
    static const char *const names[] = {"RGBA8", "BGR8", "RGB565", "RGB5A1", "RGBA4"};
    static const int bytes[] = {4, 3, 2, 2, 2};
    u16 width = 0, height = 0;
    u8 *buffer = gfxGetFramebuffer(screen, GFX_LEFT, &width, &height);
    /* the bottom screen's buffer shown, not the one its worker writes next */
    if (screen == GFX_BOTTOM && port_3ds_bottom_front())
        buffer = (u8 *)port_3ds_bottom_front();
    size_t size = (size_t)width * height * bytes[format < 5 ? format : 1];
    char header[96];
    u8 *copy;

    if (at && screen == GFX_TOP) {
        uint32_t taken_bytes = 0, made_at = 0;
        const uint8_t *taken = NULL;
        int waited;
        if (!gfx_pica_shot_ask((uint32_t)strtoul(at, NULL, 10))) {
            send_text(client, "error: no memory for the shot\n");
            return;
        }
        for (waited = 0; waited < 60000 && !stopping; waited++) {
            if ((taken = gfx_pica_shot_get(&taken_bytes, &width, &height, &made_at))) break;
            svcSleepThread(1000000);
        }
        if (!taken) {
            send_text(client, "error: the frame did not come\n");
            return;
        }
        snprintf(header, sizeof header, "shot top %u %u %s %lu %lu\n", width, height, names[format < 5 ? format : 1],
                 (unsigned long)taken_bytes, (unsigned long)made_at);
        if (send_text(client, header)) send_all(client, taken, taken_bytes);
        return;
    }
    copy = malloc(size);
    if (!buffer || !copy) {
        send_text(client, "error: no frame buffer\n");
        free(copy);
        return;
    }
    GSPGPU_InvalidateDataCache(buffer, size); /* the GPU wrote it, behind the CPU's cache */
    memcpy(copy, buffer, size); /* the buffer libctru will draw next: a frame behind the one shown */
    snprintf(header, sizeof header, "shot %s %u %u %s %lu\n", screen == GFX_TOP ? "top" : "bottom", width, height,
             names[format < 5 ? format : 1], (unsigned long)size);
    if (send_text(client, header)) send_all(client, copy, size);
    free(copy);
}

/* A measuring aid (SOAL_PMU=E0,E1: two of the ARM11's event numbers, PerfCounterEvent; none or "off": off): the core's
 * performance counters through the kernel (svcControlPerformanceCounter), read by this thread, which runs on the
 * game's core (core 0: the game's thread, the disc's reads, this one, the kernel's work for them); in the status, per
 * retrace since the last status: cycles and the two events, in thousands. */
static int pmu_on = -1;
static unsigned pmu_events[2];

static int pmu_read(u64 out[3])
{
    static const PerfCounterRegister regs[3] = {PERFCOUNTERREG_CORE_CYCLE_COUNTER, PERFCOUNTERREG_CORE_COUNT_REG_0,
                                                PERFCOUNTERREG_CORE_COUNT_REG_1};
    int i;
    for (i = 0; i < 3; i++) {
        if (R_FAILED(svcControlPerformanceCounter(&out[i], PERFCOUNTEROP_GET_VALUE, regs[i], 0))) return 0;
    }
    return 1;
}

static Result pmu_configure(void)
{
    u64 out;
    Result r;
    if (R_FAILED(r = svcControlPerformanceCounter(&out, PERFCOUNTEROP_ENABLE, 0, 0)) ||
        R_FAILED(r = svcControlPerformanceCounter(&out, PERFCOUNTEROP_SET_VIRTUAL_COUNTER_ENABLED, 1, 0)) ||
        R_FAILED(r = svcControlPerformanceCounter(&out, PERFCOUNTEROP_SET_EVENT, PERFCOUNTERREG_CORE_COUNT_REG_0,
                                                  pmu_events[0])) ||
        R_FAILED(r = svcControlPerformanceCounter(&out, PERFCOUNTEROP_SET_EVENT, PERFCOUNTERREG_CORE_COUNT_REG_1,
                                                  pmu_events[1])) ||
        R_FAILED(r = svcControlPerformanceCounter(&out, PERFCOUNTEROP_SET_EVENT, PERFCOUNTERREG_CORE_CYCLE_COUNTER,
                                                  PERFCOUNTEREVT_CORE_CYCLE_COUNT))) {
        return r;
    }
    return 0;
}

static void pmu_start(void)
{
    const char *wanted = port_setting("SOAL_PMU", "");
    Result r;
    char *end;

    pmu_on = 0;
    pmu_events[0] = (unsigned)strtoul(wanted, &end, 0);
    pmu_events[1] = *end == ',' ? (unsigned)strtoul(end + 1, NULL, 0) : PERFCOUNTEREVT_CORE_DATA_CACHE_READ_MISS;
    if (end == wanted || !strcmp(wanted, "off")) return;
    if (R_FAILED(r = pmu_configure())) {
        port_log("remote: no performance counters (svcControlPerformanceCounter: %08lX)", (unsigned long)r);
        return;
    }
    port_log("remote: performance counters of core %d: cycles, events %u and %u", (int)svcGetProcessorID(),
             pmu_events[0], pmu_events[1]);
    pmu_on = 1;
}

static void status(int client)
{
    static u64 last_pmu[3];
    u64 pmu[3] = {0, 0, 0};
    static uint32_t last_retrace;
    static u64 last_tick;
    uint32_t retrace;
    double ms, rate = 0.0;
    u64 now = svcGetSystemTick();
    char text[3072];

    struct mallinfo heap = mallinfo(); /* newlib's: not under the heap's lock, so a close reading */

    static const char *const kinds[4][PORT_TIME_KINDS] = {
        {"game", "draw", "sound", "state", "texture", "gpu-wait", "present", "pace", "gx-wait", "draw-list", "state-list",
         "model", "vertices", "strips", "material", "texture-state", "motion", "lists", "io-wait", "tree",
         "tree-vertices", "decode", "files", "bottom-hook", "bottom-wait"},
        {"parse", "draw", "sound", "state", "texture", "gpu-wait", "present", "idle", "gx-wait", "draw-list", "state-list",
         "native", "submit", "fast", "kind14", "kind15", "kind16", "kind17", "kind18", "kind19", "kind20", "kind21",
         "kind22"},
        /* the last: gfx_pica.c, SOAL_PICA_TIMES */
        {"idle", "draw", "work", "state", "texture", "gpu-wait", "present", "pace", "gx-wait", "draw-list", "state-list",
         "kind11", "kind12", "kind13", "kind14", "kind15", "kind16", "kind17", "kind18", "kind19", "kind20", "kind21",
         "kind22"},
        {[PORT_TIME_BOTTOM_WORK] = "bottom-work"}};
    static const char *const names[4] = {"", "; drawing thread:", "; sound thread:", "; bottom thread:"};
    enum { PIPE_BYTES = PORT_COUNT_KINDS, TYPED, DROPPED, COUNTS }; /* the game thread's, in port_wg_quick */
    static uint64_t last_spent[4][PORT_TIME_KINDS];
    static uint32_t last_counts[COUNTS], last_frames;
    static uint32_t last_gaps[4], last_out[9], last_blocks[PORT_SOUND_COUNTS];
    uint32_t gaps[4], out[9], blocks[PORT_SOUND_COUNTS];
    uint64_t spent[4][PORT_TIME_KINDS];
    uint32_t counts[COUNTS], frames = __atomic_load_n(&gfx_pica_frames_shown, __ATOMIC_RELAXED);
    size_t used;
    int k, thread;

    if (pmu_on < 0) pmu_start();
    if (pmu_on > 0 && !pmu_read(pmu)) pmu_on = 0;
    port_3ds_timing(&retrace, &ms);
    port_3ds_time_spent(0, spent[0]);
    port_3ds_time_spent(1, spent[1]);
    port_3ds_time_spent(2, spent[2]);
    port_3ds_time_spent(3, spent[3]);
    for (k = 0; k < PORT_COUNT_KINDS; k++) counts[k] = __atomic_load_n(&port_counts[k], __ATOMIC_RELAXED);
    for (k = 0; k < 4; k++) gaps[k] = __atomic_load_n(&gfx_pica_gaps[k], __ATOMIC_RELAXED);
    for (k = 0; k < 9; k++) out[k] = __atomic_load_n(&port_3ds_sound_out[k], __ATOMIC_RELAXED);
    for (k = 0; k < PORT_SOUND_COUNTS; k++) blocks[k] = __atomic_load_n(&port_sound_blocks[k], __ATOMIC_RELAXED);
    counts[PIPE_BYTES] = __atomic_load_n(&port_wg_quick.pipe_bytes, __ATOMIC_RELAXED);
    counts[TYPED] = __atomic_load_n(&port_wg_quick.typed_commands, __ATOMIC_RELAXED);
    counts[DROPPED] = __atomic_load_n(&port_wg_quick.dropped, __ATOMIC_RELAXED);
    if (last_tick && now > last_tick) rate = (retrace - last_retrace) / ((now - last_tick) / 268111856.0);
    used = (size_t)snprintf(text, sizeof text, "retrace %lu; %.1f ms a retrace over the last 60; %.1f retraces a second since the "
             "last status; heap %lu KB in use, %lu KB free in %lu pieces, %lu KB taken; linear %lu KB free; built %s %s\n",
             (unsigned long)retrace, ms, rate, (unsigned long)heap.uordblks / 1024, (unsigned long)heap.fordblks / 1024,
             (unsigned long)heap.ordblks, (unsigned long)heap.arena / 1024, (unsigned long)linearSpaceFree() / 1024, __DATE__, __TIME__);
    if (last_tick && retrace > last_retrace && used < sizeof text) { /* ms a retrace since the last status, by kind */
        used += (size_t)snprintf(text + used - 1, sizeof text - used + 1, "; ms a retrace by kind:") - 1;
        for (thread = 0; thread < 4; thread++) {
            uint64_t sum = 0;
            for (k = 0; k < PORT_TIME_KINDS; k++) sum += spent[thread][k] - last_spent[thread][k];
            if (thread && thread != 3 && !sum) continue; /* no such thread */
            if (thread && used < sizeof text) used += (size_t)snprintf(text + used, sizeof text - used, "%s", names[thread]);
            for (k = 0; k < PORT_TIME_KINDS && used < sizeof text; k++) {
                if (!kinds[thread][k]) continue;
                int bottom = k >= PORT_TIME_BOTTOM_HOOK;
                if (!bottom && spent[thread][k] == last_spent[thread][k] &&
                    (k == PORT_TIME_GX_WAIT || k > PORT_TIME_STATE_LIST || thread)) continue;
                used += (size_t)snprintf(text + used, sizeof text - used, bottom ? " %s %.4f" : " %s %.1f", kinds[thread][k],
                                         (spent[thread][k] - last_spent[thread][k]) / 268111.856 / (retrace - last_retrace));
            }
        }
        if (frames > last_frames && used < sizeof text) { /* port_host.h's counts, for each frame drawn */
            double n = frames - last_frames, c[COUNTS];
            for (k = 0; k < COUNTS; k++) c[k] = (counts[k] - last_counts[k]) / n;
            used += (size_t)snprintf(text + used, sizeof text - used, "; a PICA frame (%lu): states %.0f, draws %.0f, "
                                     "vertices %.0f, GPU %.2f ms, command buffer %.1f%%, splits %.0f, pipe bytes %.0f, "
                                     "commands %.0f, typed %.0f, dropped %.0f", (unsigned long)(frames - last_frames), c[PORT_COUNT_STATES],
                                     c[PORT_COUNT_DRAWS], c[PORT_COUNT_VERTICES], c[PORT_COUNT_GPU_US] / 1000.0,
                                     c[PORT_COUNT_CMDBUF] / 10.0, c[PORT_COUNT_SPLITS], c[PIPE_BYTES],
                                     c[PORT_COUNT_COMMANDS], c[TYPED], c[DROPPED]);
            used += (size_t)snprintf(text + used, sizeof text - used, "; frames apart: to 35 ms %lu, to 51 %lu, to 68 %lu, "
                                     "more %lu", (unsigned long)(gaps[0] - last_gaps[0]), (unsigned long)(gaps[1] - last_gaps[1]),
                                     (unsigned long)(gaps[2] - last_gaps[2]), (unsigned long)(gaps[3] - last_gaps[3]));
        }
        if (used < sizeof text) { /* the sound's blocks (sound.c) and its way out (live_3ds.c) */
            used += (size_t)snprintf(text + used, sizeof text - used, "; sound: blocks due %lu, played %lu, behind %.1f; "
                                     "out: buffers %lu, dry %lu, silent %.0f ms, dropped %lu, ahead at a buffer: nothing %lu, "
                                     "to 25 ms %lu, to 50 %lu, to 100 %lu, more %lu",
                                     (unsigned long)(blocks[PORT_SOUND_DUE] - last_blocks[PORT_SOUND_DUE]),
                                     (unsigned long)(blocks[PORT_SOUND_PLAYED] - last_blocks[PORT_SOUND_PLAYED]),
                                     (double)(blocks[PORT_SOUND_BEHIND] - last_blocks[PORT_SOUND_BEHIND]) / (retrace - last_retrace),
                                     (unsigned long)(out[0] - last_out[0]), (unsigned long)(out[1] - last_out[1]),
                                     (out[2] - last_out[2]) / 1000.0, (unsigned long)(out[3] - last_out[3]),
                                     (unsigned long)(out[4] - last_out[4]), (unsigned long)(out[5] - last_out[5]),
                                     (unsigned long)(out[6] - last_out[6]), (unsigned long)(out[7] - last_out[7]),
                                     (unsigned long)(out[8] - last_out[8]));
        }
        if (pmu_on > 0 && last_pmu[0] && used < sizeof text) {
            double n = (double)(retrace - last_retrace) * 1000.0;
            used += (size_t)snprintf(text + used, sizeof text - used, "; core %d a retrace: cycles %.0f k, event %u %.0f k, "
                                     "event %u %.0f k", (int)svcGetProcessorID(), (pmu[0] - last_pmu[0]) / n, pmu_events[0],
                                     (pmu[1] - last_pmu[1]) / n, pmu_events[1], (pmu[2] - last_pmu[2]) / n);
        }
        if (used < sizeof text - 1) text[used++] = '\n', text[used] = '\0';
    }
    memcpy(last_spent, spent, sizeof spent);
    memcpy(last_gaps, gaps, sizeof gaps);
    memcpy(last_out, out, sizeof out);
    memcpy(last_blocks, blocks, sizeof blocks);
    memcpy(last_pmu, pmu, sizeof pmu);
    memcpy(last_counts, counts, sizeof counts);
    last_frames = frames;
    last_retrace = retrace, last_tick = now;
    send_text(client, text);
}

/* The log from byte FROM (or its last 4096 bytes), at most 64 KB: "log NEXT BYTES\n" and the bytes; the
 * PC asks again from NEXT to follow it. */
static char file_buffer[0x10000];

/* A piece of a file: the log (word "log", from its last 4096 bytes when no place is given) or any file of the
 * SD card (word "file", from its start). */
static void read_file(int client, const char *path, const char *word, const char *from)
{
    FILE *file = path ? fopen(path, "rb") : NULL;
    long at, end;
    size_t n;
    char header[64];

    if (!file) {
        snprintf(header, sizeof header, "error: no %s\n", word);
        send_text(client, header);
        return;
    }
    fseek(file, 0, SEEK_END);
    end = ftell(file);
    at = from ? strtol(from, NULL, 10) : strcmp(word, "log") == 0 ? end - 4096 : 0;
    if (at < 0) at = 0;
    if (at > end) at = end;
    fseek(file, at, SEEK_SET);
    n = fread(file_buffer, 1, sizeof file_buffer, file);
    fclose(file);
    snprintf(header, sizeof header, "%s %ld %lu\n", word, at + (long)n, (unsigned long)n);
    if (send_text(client, header)) send_all(client, file_buffer, n);
}

static void list_folder(int client, const char *path)
{
    DIR *folder = path ? opendir(path) : NULL;
    struct dirent *entry;
    size_t used = 0;
    char header[64];

    if (!folder) {
        send_text(client, "error: no such folder\n");
        return;
    }
    while ((entry = readdir(folder)) != NULL && used + sizeof entry->d_name + 32 < sizeof file_buffer) {
        char full[512];
        struct stat info;
        snprintf(full, sizeof full, "%s/%s", path, entry->d_name);
        if (entry->d_type == DT_DIR) {
            used += (size_t)snprintf(file_buffer + used, sizeof file_buffer - used, "%s/\n", entry->d_name);
        } else {
            used += (size_t)snprintf(file_buffer + used, sizeof file_buffer - used, "%s %lu\n", entry->d_name,
                                     stat(full, &info) == 0 ? (unsigned long)info.st_size : 0ul);
        }
    }
    closedir(folder);
    snprintf(header, sizeof header, "list %lu\n", (unsigned long)used);
    if (send_text(client, header)) send_all(client, file_buffer, used);
}

/* The folders of an SD card path, made where missing. */
static void make_folders(const char *path)
{
    char folder[256];
    const char *slash;

    for (slash = strchr(path + 6, '/'); slash; slash = strchr(slash + 1, '/')) {
        snprintf(folder, sizeof folder, "%.*s", (int)(slash - path), path);
        mkdir(folder, 0777);
    }
}

static void put(int client, unsigned long size, const char *target)
{
    static char buffer[0x10000];
    char temporary[256];
    FILE *out;
    unsigned long got = 0;
    char answer[320], path[256];
    u64 start = svcGetSystemTick();

    if (target && (strncmp(target, "sdmc:/", 6) != 0 || strlen(target) > sizeof temporary - 6)) {
        send_text(client, "error: put BYTES [sdmc:/PATH]\n");
        return;
    }
    if (target) make_folders(target);
    snprintf(temporary, sizeof temporary, "%s.part", target ? target : FOLDER "/put");
    out = fopen(temporary, "wb");
    if (out) setvbuf(out, NULL, _IONBF, 0);
    {
        int window = 0x10000;
        setsockopt(client, SOL_SOCKET, SO_RCVBUF, &window, sizeof window);
    }
    /* The SD card is slow with small writes: the buffer is filled before it is written (a recv gives a few KB). */
    while (got < size) {
        size_t filled = 0, want = size - got < sizeof buffer ? size - got : sizeof buffer;
        while (filled < want) {
            ssize_t n = client_ready(client, POLLIN) ? recv(client, buffer + filled, want - filled, 0) : -1;
            if (n <= 0) break;
            filled += (size_t)n;
        }
        if (out && filled) fwrite(buffer, 1, filled, out);
        got += (unsigned long)filled;
        if (filled < want) break;
    }
    if (out) fclose(out);
    if (!out || got != size) {
        remove(temporary);
        snprintf(answer, sizeof answer, "error: %lu of %lu bytes, %s\n", got, size, out ? "connection lost" : "cannot write");
    } else if (target) {
        remove(target);
        rename(temporary, target);
        snprintf(answer, sizeof answer, "ok: %lu bytes in %s, %.1f s\n", size, target,
                 (double)(svcGetSystemTick() - start) / SYSCLOCK_ARM11);
    } else {
        snprintf(path, sizeof path, FOLDER "/" PUT_PREFIX "%08lX.3dsx", (unsigned long)(svcGetSystemTick() >> 24));
        if (next_path[0] && strcmp(next_path, self_path) != 0) remove(next_path); /* put twice: the first is not wanted */
        remove(path);
        rename(temporary, path);
        snprintf(next_path, sizeof next_path, "%s", path);
        snprintf(answer, sizeof answer, "ok: %lu bytes in %s\n", size, path);
    }
    send_text(client, answer);
}

/* -- the restart --------------------------------------------------------------------------------------- */

static Result loader_request(Handle loader, u32 header, const void *data, u32 size, int buffer)
{
    u32 *command = getThreadCommandBuffer();
    Result result;

    command[0] = header;
    command[1] = IPC_Desc_StaticBuffer(size, buffer);
    command[2] = (u32)data;
    result = svcSendSyncRequest(loader);
    return R_SUCCEEDED(result) ? (Result)command[1] : result;
}

/* The settings given after a restart's program, one a line in RESTART_SETTINGS (sys_3ds.c reads them once, after
 * the RomFS's). Gives how many. */
static int write_restart_settings(const char *arguments)
{
    char copy[512], *word, *save = NULL;
    FILE *settings;
    int count = 0;

    remove(RESTART_SETTINGS);
    snprintf(copy, sizeof copy, "%s", arguments ? arguments : "");
    settings = fopen(RESTART_SETTINGS, "w");
    for (word = strtok_r(copy, " ", &save); word; word = strtok_r(NULL, " ", &save)) {
        if (settings) fprintf(settings, "%s\n", word);
        count++;
    }
    if (settings) fclose(settings);
    return count;
}

/* The loader's next program: the one put last, or this one's file again, with the settings given after
 * its name (write_restart_settings). */
static int set_next_program(const char *arguments, char *answer, size_t size)
{
    const char *path = next_path[0] ? next_path : self_path, *loader_path;
    Handle loader;
    u32 *argc = (u32 *)restart_arguments;
    struct stat info;
    int count;
    Result result;

    if (!path[0] || stat(path, &info) != 0) {
        snprintf(answer, size, "error: no program to start (%s)\n", path[0] ? path : "put one first");
        return 0;
    }
    loader_path = strncmp(path, "sdmc:", 5) == 0 ? path + 5 : path; /* as hb:ldr wants it */
    memset(restart_arguments, 0, sizeof restart_arguments);
    *argc = 1;
    snprintf(restart_arguments + 4, sizeof restart_arguments - 4, "%s", path); /* argv[0]: libctru opens the RomFS from it */
    count = write_restart_settings(arguments);
    result = svcConnectToPort(&loader, "hb:ldr");
    if (R_FAILED(result)) {
        snprintf(answer, size, "error: the loader's port hb:ldr cannot be reached (%08lX)\n", (unsigned long)result);
        return 0;
    }
    result = loader_request(loader, IPC_MakeHeader(2, 0, 2), loader_path, strlen(loader_path) + 1, 0);
    if (R_SUCCEEDED(result)) {
        result = loader_request(loader, IPC_MakeHeader(3, 0, 2), restart_arguments, sizeof restart_arguments, 1);
    }
    svcCloseHandle(loader);
    if (R_FAILED(result)) {
        snprintf(answer, size, "error: the loader refused (%08lX)\n", (unsigned long)result);
        return 0;
    }
    snprintf(answer, size, "ok: restarting %s with %d setting(s)\n", path, count);
    return 1;
}

/* The program starts again as it is (the debug menu, after a change of language: live_3ds.c): a 3dsx through the
 * loader, as the PC's restart, an installed title by the system's jump to this same title. Ended by the caller. */
int port_3ds_restart_self(void)
{
    char answer[200];
    if (envIsHomebrew()) {
        if (!set_next_program(NULL, answer, sizeof answer)) {
            answer[strcspn(answer, "\n")] = '\0';
            port_log("restart: %s", answer);
            return 0;
        }
    } else {
        aptSetChainloaderToSelf();
    }
    restart_wanted = 1;
    return 1;
}

/* A restart is made by the game thread at its next retrace (sys_3ds.c). When that thread is stuck (a hang of the
 * drawing thread or of the GPU), none comes: after 4 seconds without a retrace this thread ends the program itself
 * (sys_3ds.c port_3ds_end_forced), so that the loader can start the program asked for. */
static void restart_if_stuck(void)
{
    static uint32_t last = ~0u;
    static u64 since;
    uint32_t now;

    if (!restart_wanted || stopping) return;
    port_3ds_timing(&now, NULL);
    if (now != last) {
        last = now;
        since = svcGetSystemTick();
        return;
    }
    if (svcGetSystemTick() - since < 4ULL * SYSCLOCK_ARM11) return;
    /* The stopped thread could be in stdio or already closing the log. */
    port_3ds_end_forced();
}

/* Asked of sys_3ds.c once a retrace: the program ends where it is safe to (the main thread). */
int port_3ds_remote_wants_restart(void)
{
    return restart_wanted;
}

/* -- the thread ---------------------------------------------------------------------------------------- */

static void serve_one(int client)
{
    char line[600], answer[200], *command, *rest, *save = NULL;

    if (!read_line(client, line, sizeof line)) return;
    command = strtok_r(line, " ", &save);
    rest = save;
    if (!command) return;
    if (strcmp(command, "shot") == 0) {
        char *which = strtok_r(NULL, " ", &save);
        shot(client, which, strtok_r(NULL, " ", &save));
    } else if (strcmp(command, "burst") == 0) {
        char *from = strtok_r(NULL, " ", &save), *to = strtok_r(NULL, " ", &save);
        char *step = strtok_r(NULL, " ", &save);
        burst(client, from, to, step, strtok_r(NULL, " ", &save));
    } else if (strcmp(command, "press") == 0) {
        char *names = strtok_r(NULL, " ", &save), *frames = strtok_r(NULL, " ", &save);
        if (!names) snprintf(answer, sizeof answer, "error: press NAMES [FRAMES]\n");
        else press(names, frames ? (uint32_t)strtoul(frames, NULL, 10) : 6, answer, sizeof answer);
        send_text(client, answer);
    } else if (strcmp(command, "status") == 0) {
        char *at = strtok_r(NULL, " ", &save);
        if (at) { /* the game's retrace count, looked at every millisecond */
            uint32_t wanted = (uint32_t)strtoul(at, NULL, 10), now;
            int waited;
            for (waited = 0; waited < 60000 && !stopping; waited++) {
                port_3ds_timing(&now, NULL);
                if ((int32_t)(now - wanted) >= 0) break;
                svcSleepThread(1000000);
            }
        }
        status(client);
    } else if (strcmp(command, "retrace") == 0) {
        uint32_t now;
        port_3ds_timing(&now, NULL);
        snprintf(answer, sizeof answer, "retrace %lu\n", (unsigned long)now);
        send_text(client, answer);
    } else if (strcmp(command, "log") == 0) {
        read_file(client, LOG_PATH, "log", strtok_r(NULL, " ", &save));
    } else if (strcmp(command, "get") == 0) {
        char *path = strtok_r(NULL, " ", &save);
        read_file(client, path, "file", strtok_r(NULL, " ", &save));
    } else if (strcmp(command, "list") == 0) {
        list_folder(client, strtok_r(NULL, " ", &save));
    } else if (strcmp(command, "put") == 0) {
        char *bytes = strtok_r(NULL, " ", &save);
        if (!bytes) send_text(client, "error: put BYTES [sdmc:/PATH]\n");
        else put(client, strtoul(bytes, NULL, 10), strtok_r(NULL, " ", &save));
    } else if (strcmp(command, "restart") == 0) {
        if (!envIsHomebrew()) {
            /* an installed title (a CIA built with SOAL_REMOTE=1): the system's jump to this same title, as
             * port_3ds_restart_self, with the settings given */
            int count = write_restart_settings(rest);
            aptSetChainloaderToSelf();
            restart_wanted = 1;
            snprintf(answer, sizeof answer, "ok: restarting the installed title with %d setting(s)\n", count);
        } else if (set_next_program(rest, answer, sizeof answer)) {
            restart_wanted = 1;
        }
        send_text(client, answer);
    } else {
        send_text(client, "error: shot, press, status, retrace, log, get, list, put, restart\n");
    }
}

static int listen_on_port(void)
{
    struct sockaddr_in address;

    server = socket(AF_INET, SOCK_STREAM, 0);
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_port = htons(REMOTE_PORT);
    address.sin_addr.s_addr = gethostid();
    if (server < 0 || bind(server, (struct sockaddr *)&address, sizeof address) != 0 || listen(server, 2) != 0) {
        if (server >= 0) close(server);
        server = -1;
        return 0;
    }
    fcntl(server, F_SETFL, fcntl(server, F_GETFL, 0) | O_NONBLOCK);
    snprintf(where, sizeof where, "%s:%d", inet_ntoa(address.sin_addr), REMOTE_PORT);
    return 1;
}

/* The console once lost its network for good while the program ran on (2026-12-07: no ping, the game at 60
 * retraces a second for an hour after). What the program sees of it goes into the log: the Wi-Fi status when it
 * changes (looked at every 5 seconds) and errors of the listening socket other than "no client yet"; after such an
 * error the socket is made again, at most every 5 seconds. */
static void watch_network(int error)
{
    static u64 wifi_at, listen_at;
    static u32 wifi = ~0u;
    static int last_error;
    u64 now = svcGetSystemTick();
    uint32_t retrace = 0;
    u32 status;

    if (wifi_known && now - wifi_at > 5ULL * SYSCLOCK_ARM11) {
        wifi_at = now;
        if (R_SUCCEEDED(ACU_GetWifiStatus(&status)) && status != wifi) {
            port_3ds_timing(&retrace, NULL);
            if (wifi != ~0u) port_log("remote: Wi-Fi status %lu (was %lu) at retrace %lu", (unsigned long)status,
                                      (unsigned long)wifi, (unsigned long)retrace);
            wifi = status;
        }
    }
    if (!error || error == EAGAIN || error == EWOULDBLOCK) return;
    if (error != last_error) {
        port_3ds_timing(&retrace, NULL);
        port_log("remote: the listening socket failed (errno %d) at retrace %lu", error, (unsigned long)retrace);
        last_error = error;
    }
    if (now - listen_at < 5ULL * SYSCLOCK_ARM11) return;
    listen_at = now;
    if (server >= 0) close(server);
    if (listen_on_port()) port_log("remote: listening again");
}

/* The listening socket does not block: the thread looks ten times a second, so that it can be told to
 * stop. */
static void run(void *argument)
{
    (void)argument;
    while (!stopping) {
        int client = server >= 0 ? accept(server, NULL, NULL) : -1;
        if (client < 0) {
            watch_network(server >= 0 ? errno : -1);
            svcSleepThread(100000000LL);
            restart_if_stuck();
            continue;
        }
        watch_network(0);
        fcntl(client, F_SETFL, fcntl(client, F_GETFL, 0) & ~O_NONBLOCK);
        serve_one(client);
        close(client);
        restart_if_stuck();
    }
}

/* The programs put before this one started (all but this one) are not needed any more. */
static void remove_old_programs(void)
{
    DIR *folder = opendir(FOLDER);
    struct dirent *entry;
    char path[300];

    if (!folder) return;
    while ((entry = readdir(folder))) {
        if (strncmp(entry->d_name, PUT_PREFIX, strlen(PUT_PREFIX)) != 0) continue;
        snprintf(path, sizeof path, FOLDER "/%s", entry->d_name);
        if (strcmp(path, self_path) != 0) remove(path);
    }
    closedir(folder);
}

/* `self`: this program's file (argv[0]). */
void port_3ds_remote_start(const char *self)
{
    s32 priority = 0x30;

    snprintf(self_path, sizeof self_path, "%s", self ? self : "");
    if (!port_setting_number("SOAL_REMOTE", 1) || !port_3ds_sockets()) return;
    remove_old_programs();
    /* a program just started can find the console without its Wi-Fi yet: the thread goes on asking (watch_network) */
    if (!listen_on_port()) port_log("remote: cannot listen on port %d yet", REMOTE_PORT);
    wifi_known = R_SUCCEEDED(acInit());
    LightLock_Init(&lock);
    svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    thread = threadCreate(run, NULL, 0x8000, priority > 0x18 ? priority - 1 : priority, -2, false);
    if (!thread) {
        port_log("remote: no thread");
        if (server >= 0) close(server);
        server = -1;
        return;
    }
    if (where[0]) port_log("remote: listening on %s (remote.py)", where);
}

/* Where the server listens (the debug menu shows it), or NULL. */
const char *port_3ds_remote_where(void)
{
    return where[0] ? where : NULL;
}

void port_3ds_remote_close(void)
{
    if (!thread) return;
    Handle handle = threadGetHandle(thread);
    stopping = 1;
    if (svcWaitSynchronization(handle, 3000000000LL) != 0) port_3ds_end_without_cleanup();
    threadFree(thread);
    close(server);
    thread = NULL;
    server = -1;
}
