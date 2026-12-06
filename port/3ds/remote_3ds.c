/* A debugging server in the port on a New 3DS, so that the PC can look and press without anyone at the
 * console (tools/3ds/remote.py). A thread of its own, of a priority above the game's and
 * blocked in the network calls the rest of the time, listens on TCP port 5001; each connection sends one
 * command line and reads the answer:
 *
 *   shot [top|bottom]       the screen's buffer as libctru keeps it: "shot SCREEN WIDTH HEIGHT FORMAT
 *                           BYTES\n" and the bytes (the top screen: 240x400, BGR8, columns from the left,
 *                           each from the bottom up; remote.py turns it into a picture)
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
 *   put BYTES               a new program, BYTES of a 3dsx, saved as sdmc:/3ds/soal/soal-NNNNNNNN.3dsx, a
 *                           name of its own (below)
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
 * build can be sent; a program that hangs still needs the console reset by hand. SOAL_REMOTE=0 leaves the
 * server out. */
#include <3ds.h>

#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "port_host.h"

#define REMOTE_PORT 5001
#define FOLDER "sdmc:/3ds/soal"
#define PUT_PREFIX "soal-" /* the programs put: soal-NNNNNNNN.3dsx */
#define RESTART_SETTINGS FOLDER "/restart.txt"
#define LOG_PATH FOLDER "/log.txt"
#define ARGUMENT_BYTES 0x400 /* new-hbmenu's ENTRY_ARGBUFSIZE: argc, then the arguments, each ending in 0 */

int port_3ds_sockets(void);                         /* sys_3ds.c */
void port_3ds_timing(uint32_t *retraces, double *ms); /* sys_3ds.c */
void port_3ds_time_spent(int thread, uint64_t out[PORT_TIME_KINDS]);
extern uint32_t gfx_pica_frames_shown;              /* gfx_pica.c */
extern uint32_t gfx_pica_gaps[4];                  /* gfx_pica.c */

static Thread thread;
static volatile int stopping, restart_wanted;
static LightLock lock;
static uint32_t held_buttons, held_until;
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

/* What the PC holds, added to the console's buttons (live_3ds.c's port_live_pad). */
void port_3ds_remote_pad(PortPad *pad)
{
    uint32_t now;

    if (!thread) return;
    port_3ds_timing(&now, NULL);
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
    port_3ds_timing(&now, NULL);
    LightLock_Lock(&lock);
    held_buttons = bits;
    memcpy(held_stick, stick, sizeof stick);
    held_until = now + frames;
    LightLock_Unlock(&lock);
    snprintf(answer, size, "ok: held from retrace %lu to %lu\n", (unsigned long)now, (unsigned long)(now + frames));
    return 1;
}

/* -- the connection ------------------------------------------------------------------------------------ */

static int send_all(int client, const void *data, size_t size)
{
    const char *at = data;
    while (size) {
        ssize_t n = send(client, at, size > 0x10000 ? 0x10000 : size, 0);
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
        ssize_t n = recv(client, &c, 1, 0);
        if (n <= 0) return 0;
        if (c == '\n') break;
        if (c != '\r') line[used++] = c;
    }
    line[used] = '\0';
    return 1;
}

static void shot(int client, const char *which)
{
    gfxScreen_t screen = which && strcmp(which, "bottom") == 0 ? GFX_BOTTOM : GFX_TOP;
    GSPGPU_FramebufferFormat format = gfxGetScreenFormat(screen);
    static const char *const names[] = {"RGBA8", "BGR8", "RGB565", "RGB5A1", "RGBA4"};
    static const int bytes[] = {4, 3, 2, 2, 2};
    u16 width = 0, height = 0;
    u8 *buffer = gfxGetFramebuffer(screen, GFX_LEFT, &width, &height);
    size_t size = (size_t)width * height * bytes[format < 5 ? format : 1];
    char header[96];
    u8 *copy = malloc(size);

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
    char text[1536];

    struct mallinfo heap = mallinfo(); /* newlib's: not under the heap's lock, so a close reading */

    static const char *const kinds[3][PORT_TIME_KINDS] = {
        {"game", "draw", "sound", "state", "texture", "gpu-wait", "present", "pace", "gx-wait", "draw-list", "state-list",
         "model", "vertices", "strips", "material", "texture-state", "motion", "lists", "io-wait"},
        {"parse", "draw", "sound", "state", "texture", "gpu-wait", "present", "idle", "gx-wait", "draw-list", "state-list",
         "native", "submit", "fast", "kind14", "kind15", "kind16", "kind17", "kind18"}, /* the last: gfx_pica.c, SOAL_PICA_TIMES */
        {"idle", "draw", "work", "state", "texture", "gpu-wait", "present", "pace", "gx-wait", "draw-list", "state-list",
         "kind11", "kind12", "kind13", "kind14", "kind15", "kind16", "kind17", "kind18"}};
    static const char *const names[3] = {"", "; drawing thread:", "; sound thread:"};
    enum { PIPE_BYTES = PORT_COUNT_KINDS, TYPED, DROPPED, COUNTS }; /* the game thread's, in port_wg_quick */
    static uint64_t last_spent[3][PORT_TIME_KINDS];
    static uint32_t last_counts[COUNTS], last_frames;
    static uint32_t last_gaps[4];
    uint32_t gaps[4];
    uint64_t spent[3][PORT_TIME_KINDS];
    uint32_t counts[COUNTS], frames = __atomic_load_n(&gfx_pica_frames_shown, __ATOMIC_RELAXED);
    size_t used;
    int k, thread;

    if (pmu_on < 0) pmu_start();
    if (pmu_on > 0 && !pmu_read(pmu)) pmu_on = 0;
    port_3ds_timing(&retrace, &ms);
    port_3ds_time_spent(0, spent[0]);
    port_3ds_time_spent(1, spent[1]);
    port_3ds_time_spent(2, spent[2]);
    for (k = 0; k < PORT_COUNT_KINDS; k++) counts[k] = __atomic_load_n(&port_counts[k], __ATOMIC_RELAXED);
    for (k = 0; k < 4; k++) gaps[k] = __atomic_load_n(&gfx_pica_gaps[k], __ATOMIC_RELAXED);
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
        for (thread = 0; thread < 3; thread++) {
            uint64_t sum = 0;
            for (k = 0; k < PORT_TIME_KINDS; k++) sum += spent[thread][k] - last_spent[thread][k];
            if (thread && !sum) continue; /* no such thread */
            if (thread && used < sizeof text) used += (size_t)snprintf(text + used, sizeof text - used, "%s", names[thread]);
            for (k = 0; k < PORT_TIME_KINDS && used < sizeof text; k++) {
                if (spent[thread][k] == last_spent[thread][k] && (k == PORT_TIME_GX_WAIT || k > PORT_TIME_STATE_LIST || thread)) continue;
                used += (size_t)snprintf(text + used, sizeof text - used, " %s %.1f", kinds[thread][k],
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
    memcpy(last_pmu, pmu, sizeof pmu);
    memcpy(last_counts, counts, sizeof counts);
    last_frames = frames;
    last_retrace = retrace, last_tick = now;
    send_text(client, text);
}

/* The log from byte FROM (or its last 4096 bytes), at most 64 KB: "log NEXT BYTES\n" and the bytes; the
 * PC asks again from NEXT to follow it. */
static void read_log(int client, const char *from)
{
    static char buffer[0x10000];
    FILE *log = fopen(LOG_PATH, "rb");
    long at, end;
    size_t n;
    char header[64];

    if (!log) {
        send_text(client, "error: no log\n");
        return;
    }
    fseek(log, 0, SEEK_END);
    end = ftell(log);
    at = from ? strtol(from, NULL, 10) : end - 4096;
    if (at < 0) at = 0;
    if (at > end) at = end;
    fseek(log, at, SEEK_SET);
    n = fread(buffer, 1, sizeof buffer, log);
    fclose(log);
    snprintf(header, sizeof header, "log %ld %lu\n", at + (long)n, (unsigned long)n);
    if (send_text(client, header)) send_all(client, buffer, n);
}

static void put(int client, unsigned long size)
{
    static char buffer[0x10000];
    const char *temporary = FOLDER "/put.part";
    FILE *out = fopen(temporary, "wb");
    unsigned long got = 0;
    char answer[320], path[256];

    while (got < size) {
        ssize_t n = recv(client, buffer, size - got < sizeof buffer ? size - got : sizeof buffer, 0);
        if (n <= 0) break;
        if (out) fwrite(buffer, 1, (size_t)n, out);
        got += (unsigned long)n;
    }
    if (out) fclose(out);
    if (!out || got != size) {
        remove(temporary);
        snprintf(answer, sizeof answer, "error: %lu of %lu bytes, %s\n", got, size, out ? "connection lost" : "cannot write");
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

/* The loader's next program: the one put last, or this one's file again, with the settings given after
 * its name, written to RESTART_SETTINGS (sys_3ds.c reads them after the RomFS's). */
static int set_next_program(const char *arguments, char *answer, size_t size)
{
    const char *path = next_path[0] ? next_path : self_path, *loader_path;
    Handle loader;
    u32 *argc = (u32 *)restart_arguments;
    char copy[512], *word, *save = NULL;
    struct stat info;
    FILE *settings;
    int count = 0;
    Result result;

    if (!path[0] || stat(path, &info) != 0) {
        snprintf(answer, size, "error: no program to start (%s)\n", path[0] ? path : "put one first");
        return 0;
    }
    loader_path = strncmp(path, "sdmc:", 5) == 0 ? path + 5 : path; /* as hb:ldr wants it */
    memset(restart_arguments, 0, sizeof restart_arguments);
    *argc = 1;
    snprintf(restart_arguments + 4, sizeof restart_arguments - 4, "%s", path); /* argv[0]: libctru opens the RomFS from it */
    remove(RESTART_SETTINGS);
    snprintf(copy, sizeof copy, "%s", arguments ? arguments : "");
    settings = fopen(RESTART_SETTINGS, "w");
    for (word = strtok_r(copy, " ", &save); word; word = strtok_r(NULL, " ", &save)) {
        if (settings) fprintf(settings, "%s\n", word);
        count++;
    }
    if (settings) fclose(settings);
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
        shot(client, strtok_r(NULL, " ", &save));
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
        read_log(client, strtok_r(NULL, " ", &save));
    } else if (strcmp(command, "put") == 0) {
        char *bytes = strtok_r(NULL, " ", &save);
        if (!bytes) send_text(client, "error: put BYTES\n");
        else put(client, strtoul(bytes, NULL, 10));
    } else if (strcmp(command, "restart") == 0) {
        if (set_next_program(rest, answer, sizeof answer)) restart_wanted = 1;
        send_text(client, answer);
    } else {
        send_text(client, "error: shot, press, status, retrace, log, put, restart\n");
    }
}

/* The listening socket does not block: the thread looks ten times a second, so that it can be told to
 * stop. */
static void run(void *argument)
{
    (void)argument;
    while (!stopping) {
        int client = accept(server, NULL, NULL);
        if (client < 0) {
            svcSleepThread(100000000LL);
            continue;
        }
        fcntl(client, F_SETFL, fcntl(client, F_GETFL, 0) & ~O_NONBLOCK);
        serve_one(client);
        close(client);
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
    struct sockaddr_in address;
    s32 priority = 0x30;

    snprintf(self_path, sizeof self_path, "%s", self ? self : "");
    if (!port_setting_number("SOAL_REMOTE", 1) || !port_3ds_sockets()) return;
    remove_old_programs();
    server = socket(AF_INET, SOCK_STREAM, 0);
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_port = htons(REMOTE_PORT);
    address.sin_addr.s_addr = gethostid();
    if (server < 0 || bind(server, (struct sockaddr *)&address, sizeof address) != 0 || listen(server, 2) != 0) {
        port_log("remote: cannot listen on port %d", REMOTE_PORT);
        if (server >= 0) close(server);
        server = -1;
        return;
    }
    fcntl(server, F_SETFL, fcntl(server, F_GETFL, 0) | O_NONBLOCK);
    LightLock_Init(&lock);
    svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    thread = threadCreate(run, NULL, 0x8000, priority > 0x18 ? priority - 1 : priority, -2, false);
    if (!thread) {
        port_log("remote: no thread");
        close(server);
        server = -1;
        return;
    }
    printf("\x1b[9;0Hremote: %s:%d\n", inet_ntoa(address.sin_addr), REMOTE_PORT);
    port_log("remote: listening on %s:%d (remote.py)", inet_ntoa(address.sin_addr), REMOTE_PORT);
}

void port_3ds_remote_close(void)
{
    if (!thread) return;
    stopping = 1;
    if (R_SUCCEEDED(threadJoin(thread, 3000000000ULL))) threadFree(thread); /* else it is left as it is */
    close(server);
    thread = NULL;
    server = -1;
}
