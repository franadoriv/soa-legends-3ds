/* The port's system layer for a New 3DS (libctru). It replaces port/host/sys_posix.c in the
 * program tools/build/build_arm.py --3ds builds, with the console's memory low (PORT_LOW_MEMORY):
 *
 *   - the console's RAM at 0x08000000 and its hardware area at 0x0C000000, reserved before the C library
 *     starts (libctru's __system_allocateHeaps, replaced); the C library's heap follows the RAM;
 *   - real time from the system tick; a fault is reported with its registers;
 *   - the disc's files and the DOL come from the program's RomFS (run.py packs them from the user's own
 *     disc; the 3dsx with them is the user's and stays on the user's SD card);
 *   - settings: romfs:/settings.txt, NAME=VALUE lines (the port's SOAL_* settings), then any NAME=VALUE
 *     argument; stderr goes to sdmc:/3ds/soal/log.txt;
 *   - every retrace's duration in ticks of the 268 MHz system clock is kept, and when the program ends
 *     (SOAL_FRAMES, a fatal error, a fault, SELECT+START) a report with them and the log is served on TCP port
 *     5000 until the PC reads it (run.py) or START is pressed. The PC connects to the console, so nothing
 *     on the PC has to accept a connection. */
#include <3ds.h>

#include <arpa/inet.h>
#include <dirent.h>
#include <fcntl.h>
#include <malloc.h>
#include <netinet/in.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "port_host.h"

#define TICKS_PER_SECOND 268111856.0
#define LINEAR_HEAP_SIZE 0x02000000u /* screens, the GPU's commands, vertices and textures, sound */
#define HEAP_END 0x0C000000u         /* RAM and the C library's heap, below the hardware area */
#define FOLDER "sdmc:/3ds/soal"
#define LOG_PATH FOLDER "/log.txt"
#define PORT 5000
#define SOC_SIZE 0x100000
#define MAX_RETRACES 100000

int port_main(void); /* port/host/main.c's main, renamed by the build */
void port_3ds_live_close(void); /* live_3ds.c */
void port_3ds_remote_start(const char *self); /* remote_3ds.c */
void port_3ds_remote_close(void);
int port_3ds_remote_wants_restart(void);

/* -- memory ------------------------------------------------------------------------------------------------ */

/* libctru's names (allocateHeaps.c, ctru_exit.c): what this function allocates, which the exit frees. */
u32 __ctru_heap, __ctru_heap_size, __ctru_linear_heap, __ctru_linear_heap_size;
u32 __stacksize__ = 0x100000; /* the PC's game code was written against a large stack */
extern char *fake_heap_start, *fake_heap_end;
static u32 commit_free, memory_error;

void __system_allocateHeaps(void)
{
    Handle limit = 0;
    ResourceLimitType kind = RESLIMIT_COMMIT;
    s64 most = 0, used = 0;
    u32 heap, out;

    svcGetResourceLimit(&limit, CUR_PROCESS_HANDLE);
    svcGetResourceLimitLimitValues(&most, limit, &kind, 1);
    svcGetResourceLimitCurrentValues(&used, limit, &kind, 1);
    svcCloseHandle(limit);
    commit_free = (u32)(most - used) & ~0xFFFu;
    heap = commit_free - LINEAR_HEAP_SIZE - GUEST_HW_SIZE;
    if (heap > HEAP_END - GUEST_RAM_BASE) heap = HEAP_END - GUEST_RAM_BASE;
    if (commit_free < LINEAR_HEAP_SIZE + GUEST_HW_SIZE + GUEST_RAM_SIZE + 0x400000) svcBreak(USERBREAK_PANIC);
    __ctru_heap = GUEST_RAM_BASE;
    __ctru_heap_size = heap;
    __ctru_linear_heap_size = LINEAR_HEAP_SIZE;
    if (svcControlMemory(&out, GUEST_RAM_BASE, 0, heap, MEMOP_ALLOC, MEMPERM_READ | MEMPERM_WRITE) < 0)
        memory_error |= 1;
    if (svcControlMemory(&out, GUEST_HW_BASE, 0, GUEST_HW_SIZE, MEMOP_ALLOC, MEMPERM_READ | MEMPERM_WRITE) < 0)
        memory_error |= 2;
    if (svcControlMemory(&__ctru_linear_heap, 0, 0, LINEAR_HEAP_SIZE, MEMOP_ALLOC_LINEAR,
                         MEMPERM_READ | MEMPERM_WRITE) < 0)
        memory_error |= 4;
    if (memory_error & 1) svcBreak(USERBREAK_PANIC);
    mappableInit(OS_MAP_AREA_BEGIN, OS_MAP_AREA_END);
    fake_heap_start = (char *)(GUEST_RAM_BASE + GUEST_RAM_SIZE);
    fake_heap_end = (char *)(GUEST_RAM_BASE + heap);
}

void port_sys_map_memory(void)
{
    if (memory_error) port_fatal("cannot reserve the console's memory (error bits %lx)", (unsigned long)memory_error);
    memset(GUEST_PTR(GUEST_RAM_BASE), 0, GUEST_RAM_SIZE);
    memset(GUEST_PTR(GUEST_HW_BASE), 0, GUEST_HW_SIZE);
    port_log("memory: %lu KB free at start; RAM at %08lX, heap %08lX-%08lX, hardware area at %08lX",
             (unsigned long)(commit_free >> 10), (unsigned long)GUEST_RAM_BASE, (unsigned long)fake_heap_start,
             (unsigned long)fake_heap_end, (unsigned long)GUEST_HW_BASE);
}

/* -- time ---------------------------------------------------------------------------------------------- */

double port_sys_seconds(void)
{
    return (double)svcGetSystemTick() / TICKS_PER_SECOND;
}

static u32 *retrace_ticks;
static u32 retraces;
static u64 start_tick, last_tick;

extern uint32_t gfx_pica_frames_shown; /* gfx_pica.c */

/* The counter on the bottom screen, once a second: the frames shown (the game draws one every other
 * retrace at full speed, 29.97 a second) and the retraces (59.94 at full speed). */
static void show_rates(u64 now)
{
    static u64 since;
    static u32 retraces_then, frames_then;
    u32 frames = __atomic_load_n(&gfx_pica_frames_shown, __ATOMIC_RELAXED);
    double seconds;

    if (!since) {
        since = now, retraces_then = retraces, frames_then = frames;
        return;
    }
    seconds = (double)(now - since) / TICKS_PER_SECOND;
    if (seconds < 1.0) return;
    printf("\x1b[1;1H\x1b[2K\x1b[33m%5.1f fps\x1b[0m  %5.1f retraces a second  ", (frames - frames_then) / seconds,
           (retraces - retraces_then) / seconds);
    gfxFlushBuffers(); /* the console flushes on a newline */
    since = now, retraces_then = retraces, frames_then = frames;
}

/* Once per retrace, from the copy of port/host/vi.c the build patches. */
void port_console_retrace(uint32_t count)
{
    u64 now = svcGetSystemTick();
    (void)count;
    if (retraces < MAX_RETRACES) retrace_ticks[retraces] = (u32)(now - last_tick);
    retraces++;
    last_tick = now;
    show_rates(now);
    if (retraces % 60 == 0) {
        u32 i, sum = 0;
        for (i = retraces - 60; i < retraces && i < MAX_RETRACES; i++) sum += retrace_ticks[i];
        printf("\x1b[2;0Hretrace %lu: %.1f ms each over the last 60  \n", (unsigned long)retraces,
               sum / 60.0 / TICKS_PER_SECOND * 1000.0);
        printf("elapsed %.0f s                              \n", (now - start_tick) / TICKS_PER_SECOND);
        hidScanInput();
        if (!aptMainLoop() || (hidKeysHeld() & (KEY_START | KEY_SELECT)) == (KEY_START | KEY_SELECT)) {
            port_log("stopped by SELECT and START at retrace %lu", (unsigned long)retraces);
            exit(4);
        }
    }
    if (port_3ds_remote_wants_restart()) {
        port_log("restarting, as the PC asked (remote.py), at retrace %lu", (unsigned long)retraces);
        exit(5);
    }
}

/* Time by kind of work (port_host.h's PORT_TIME_*): what runs between a push and its pop is charged to
 * the kind pushed, the rest to the game. The system tick is read twice a push; a few thousand pushes a
 * retrace cost a fraction of a millisecond. */
typedef struct TimeKeeping {
    u64 spent[PORT_TIME_KINDS], mark;
    int stack[16], depth; /* deeper pushes count, and are charged to the sixteenth */
} __attribute__((aligned(32))) TimeKeeping; /* the two threads' in cache lines of their own (port_host.h) */
static TimeKeeping game_time, drawing_time; /* the game's thread, the drawing thread (port_sys_thread) */
static _Thread_local TimeKeeping *own_time;

static int time_kind(const TimeKeeping *k, int depth)
{
    return depth == 0 ? PORT_TIME_GAME : k->stack[(depth < 16 ? depth : 16) - 1];
}

void port_time_push(int kind)
{
    TimeKeeping *k = own_time ? own_time : &game_time;
    u64 now = svcGetSystemTick();
    k->spent[time_kind(k, k->depth)] += now - k->mark;
    k->mark = now;
    if (k->depth < 16) k->stack[k->depth] = kind;
    k->depth++;
}

void port_time_pop(void)
{
    TimeKeeping *k = own_time ? own_time : &game_time;
    u64 now = svcGetSystemTick();
    if (!k->depth) return;
    k->spent[time_kind(k, k->depth)] += now - k->mark;
    k->mark = now;
    k->depth--;
}

uint32_t port_counts[8] __attribute__((aligned(32))); /* port_host.h */

/* For remote_3ds.c: the ticks spent so far in each kind of work, on the game's thread (0) or the drawing
 * thread (1); the time since the thread's last push or pop is not in them yet. */
void port_3ds_time_spent(int thread, uint64_t out[PORT_TIME_KINDS])
{
    const TimeKeeping *k = thread ? &drawing_time : &game_time;
    int i;
    for (i = 0; i < PORT_TIME_KINDS; i++) out[i] = k->spent[i];
}

/* The drawing thread (gfx_fifo.c, SOAL_GX_THREAD) on the New 3DS's third core, at the game's priority;
 * none on a 3DS, which has no third core for an application (threadCreate fails). */
static void (*thread_run)(void);

static void thread_main(void *unused)
{
    (void)unused;
    own_time = &drawing_time;
    drawing_time.mark = svcGetSystemTick();
    thread_run();
}

int port_sys_thread(void (*run)(void))
{
    s32 priority = 0x30;
    svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    thread_run = run;
    if (!threadCreate(thread_main, NULL, 0x10000, priority, 2, true)) {
        port_log("no thread on the third core: the commands are executed on the game's thread");
        return 0;
    }
    return 1;
}

void port_sys_pause(void)
{
    svcSleepThread(20000); /* 20 microseconds */
}

/* For remote_3ds.c: the retraces so far and the time one took over the last 60, in milliseconds. */
void port_3ds_timing(uint32_t *count, double *ms)
{
    u32 n = retraces, i, sum = 0;

    if (count) *count = n;
    if (!ms) return;
    for (i = n >= 60 ? n - 60 : 0; i < n && i < MAX_RETRACES; i++) sum += retrace_ticks[i];
    *ms = n ? sum / (double)(n >= 60 ? 60 : n) / TICKS_PER_SECOND * 1000.0 : 0.0;
}

/* The network, once: for the remote server from the start, and the report at the end. */
int port_3ds_sockets(void)
{
    static int state; /* 0 not tried, 1 up, -1 failed */
    u32 *buffer;

    if (state) return state > 0;
    buffer = memalign(0x1000, SOC_SIZE);
    state = buffer && socInit(buffer, SOC_SIZE) == 0 ? 1 : -1;
    if (state < 0) printf("no network\n");
    return state > 0;
}

/* -- the report ------------------------------------------------------------------------------------------ */

static char *report;
static size_t report_used, report_size;

static void say(const char *format, ...) __attribute__((format(printf, 1, 2)));
static void say(const char *format, ...)
{
    va_list arguments;
    int n;
    if (!report) return;
    va_start(arguments, format);
    n = vsnprintf(report + report_used, report_size - report_used, format, arguments);
    va_end(arguments);
    if (n > 0) report_used += (size_t)n < report_size - report_used ? (size_t)n : report_size - report_used - 1;
}

static void serve(void)
{
    struct sockaddr_in address;
    int server, client;

    if (!port_3ds_sockets()) {
        printf("no network: the log is on the SD card\n");
        return;
    }
    server = socket(AF_INET, SOCK_STREAM, 0);
    memset(&address, 0, sizeof address);
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = gethostid();
    if (server < 0 || bind(server, (struct sockaddr *)&address, sizeof address) != 0 || listen(server, 2) != 0) {
        printf("cannot listen on port %d\n", PORT);
        return;
    }
    fcntl(server, F_SETFL, fcntl(server, F_GETFL, 0) | O_NONBLOCK);
    printf("report on %s:%d; START quits\n", inet_ntoa(address.sin_addr), PORT);
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        if (port_3ds_remote_wants_restart()) break; /* a new build sent after the end (remote.py send) */
        client = accept(server, NULL, NULL);
        if (client >= 0) {
            size_t sent = 0;
            fcntl(client, F_SETFL, fcntl(client, F_GETFL, 0) & ~O_NONBLOCK);
            while (sent < report_used) {
                ssize_t n = send(client, report + sent, report_used - sent, 0);
                if (n <= 0) break;
                sent += (size_t)n;
            }
            close(client);
            printf("report sent (%lu bytes)\n", (unsigned long)sent);
        }
        gspWaitForVBlank();
    }
    close(server);
}

static void finish(void)
{
    static int done;
    u64 now = svcGetSystemTick();
    FILE *log;
    struct stat info;
    u32 i, out;

    if (done) return;
    done = 1;
    {
        struct mallinfo heap = mallinfo();
        port_log("heap at the end: %lu KB taken from the system, %lu KB in use, %lu KB free in %lu pieces",
                 (unsigned long)heap.arena / 1024, (unsigned long)heap.uordblks / 1024,
                 (unsigned long)heap.fordblks / 1024, (unsigned long)heap.ordblks);
    }
    port_3ds_live_close();
    fflush(stderr);
    fclose(stderr);
    if (port_3ds_remote_wants_restart()) { /* no report: the loader starts the program again */
        port_3ds_remote_close();
        socExit();
        svcControlMemory(&out, GUEST_HW_BASE, 0, GUEST_HW_SIZE, MEMOP_FREE, 0);
        romfsExit();
        gfxExit();
        return;
    }
    /* the whole log: a trace of the disc and of rand over a full run is a few hundred KB */
    report_size = 64 * 1024 + (size_t)(retraces < MAX_RETRACES ? retraces : MAX_RETRACES) * 16 +
                  (stat(LOG_PATH, &info) == 0 ? (size_t)info.st_size : 0);
    report = malloc(report_size);
    if (!report) {
        /* the heap may be gone with the fault: the RAM's last megabyte is not the game's (arena end) */
        report = GUEST_PTR(GUEST_RAM_BASE + GUEST_RAM_SIZE - 0x100000);
        report_size = 0x100000;
    }
    say("# soal_3ds: %lu retraces in %.1f s\n", (unsigned long)retraces, (now - start_tick) / TICKS_PER_SECOND);
    say("# retrace\tticks\n");
    for (i = 0; i < retraces && i < MAX_RETRACES; i++) say("%lu\t%lu\n", (unsigned long)i + 1, (unsigned long)retrace_ticks[i]);
    say("# log\n");
    log = fopen(LOG_PATH, "r");
    if (log) {
        report_used += fread(report + report_used, 1, report_size - report_used - 64, log);
        fclose(log);
    }
    say("# done\n");
    printf("\x1b[5;0Hfinished after %lu retraces\n", (unsigned long)retraces);
    serve(); /* the remote server still answers meanwhile: log, shot, a new build and restart */
    port_3ds_remote_close();
    socExit();
    svcControlMemory(&out, GUEST_HW_BASE, 0, GUEST_HW_SIZE, MEMOP_FREE, 0);
    romfsExit();
    gfxExit();
}

/* -- faults -------------------------------------------------------------------------------------------- */

static u8 fault_stack[0x4000] __attribute__((aligned(8)));

void port_sys_backtrace(void)
{
    unsigned long *fp = __builtin_frame_address(0);
    int i;
    for (i = 0; i < 24 && fp && (unsigned long)fp < 0x10000000ul; i++) {
        fprintf(stderr, "[port]   return %08lx\n", fp[1]);
        fp = (unsigned long *)fp[0];
    }
}

static void on_fault(ERRF_ExceptionInfo *info, CpuRegisters *registers)
{
    unsigned long *fp = (unsigned long *)registers->r[11];
    int i;
    fprintf(stderr, "[port] FATAL: exception %d at address %08lx, pc %08lx, lr %08lx, frame %u\n", (int)info->type,
            (unsigned long)info->far, (unsigned long)registers->pc, (unsigned long)registers->lr, port_frame);
    for (i = 0; i < 24 && fp && (unsigned long)fp < 0x10000000ul && ((unsigned long)fp & 3) == 0; i++) {
        fprintf(stderr, "[port]   return %08lx\n", fp[1]);
        fp = (unsigned long *)fp[0];
    }
    finish();
    exit(3);
}

void port_sys_catch_faults(void)
{
    threadOnException(on_fault, fault_stack + sizeof fault_stack, WRITE_DATA_TO_HANDLER_STACK);
}

/* -- files --------------------------------------------------------------------------------------------- */

void port_sys_make_folder_for(const char *path)
{
    char folder[1024];
    size_t i;
    for (i = 0; path[i] && i + 1 < sizeof folder; i++) {
        if (path[i] == '/' && i > 0 && path[i - 1] != ':') {
            memcpy(folder, path, i);
            folder[i] = '\0';
            mkdir(folder, 0777); /* fails when it exists, which is fine */
        }
    }
}

/* As sys_posix.c: names on the disc compare without case, so each directory on the way is searched. */
int port_sys_find_file(const char *root, const char *path, char *host, size_t size, uint32_t *bytes, int *directory)
{
    char rest[256], *token, *save = NULL;
    struct stat info;

    snprintf(host, size, "%s", root);
    snprintf(rest, sizeof rest, "%s", path);
    for (token = strtok_r(rest, "/", &save); token; token = strtok_r(NULL, "/", &save)) {
        DIR *folder = opendir(host);
        struct dirent *item;
        int found = 0;
        if (!folder) return 0;
        while ((item = readdir(folder)) != NULL) {
            if (strcasecmp(item->d_name, token) == 0) {
                strncat(host, "/", size - strlen(host) - 1);
                strncat(host, item->d_name, size - strlen(host) - 1);
                found = 1;
                break;
            }
        }
        closedir(folder);
        if (!found) return 0;
    }
    if (stat(host, &info) != 0) return 0;
    *bytes = (uint32_t)info.st_size;
    *directory = S_ISDIR(info.st_mode);
    return 1;
}

/* -- start ----------------------------------------------------------------------------------------------- */

static void set_from(const char *line)
{
    char name[64];
    const char *equals = strchr(line, '=');
    size_t length = equals ? (size_t)(equals - line) : 0;
    if (!length || length >= sizeof name || line[0] == '#') return;
    memcpy(name, line, length);
    name[length] = '\0';
    setenv(name, equals + 1, 1);
}

static void copy_file(const char *from, const char *to)
{
    static char buffer[65536];
    FILE *in = fopen(from, "rb"), *out;
    size_t got;
    if (!in) return;
    out = fopen(to, "wb");
    if (out) {
        while ((got = fread(buffer, 1, sizeof buffer, in)) > 0) fwrite(buffer, 1, got, out);
        fclose(out);
    }
    fclose(in);
}

int main(int argc, char **argv)
{
    char line[512];
    const char *card;
    FILE *settings;
    int i;

    osSetSpeedupEnable(true);
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);
    printf("\x1b[0;0Hsoal_3ds: the port; SELECT+START stops\n");
    if (romfsInit() != 0) printf("no RomFS\n");
    mkdir("sdmc:/3ds", 0777);
    mkdir(FOLDER, 0777);
    if (!freopen(LOG_PATH, "w", stderr)) printf("cannot write %s\n", LOG_PATH);
    setvbuf(stderr, NULL, _IOLBF, 1024); /* line by line: the log keeps what came before a hang */
    settings = fopen("romfs:/settings.txt", "r");
    if (settings) {
        while (fgets(line, sizeof line, settings)) {
            line[strcspn(line, "\r\n")] = '\0';
            set_from(line);
        }
        fclose(settings);
    }
    settings = fopen(FOLDER "/restart.txt", "r"); /* a restart's settings (remote_3ds.c), once */
    if (settings) {
        while (fgets(line, sizeof line, settings)) {
            line[strcspn(line, "\r\n")] = '\0';
            set_from(line);
        }
        fclose(settings);
        remove(FOLDER "/restart.txt");
    }
    for (i = 1; i < argc; i++) set_from(argv[i]);
    /* The card, only in this program's folder: a copy of the RomFS's empty card, the one the PC's runs
     * start from (run.py), for every run with SOAL_3DS_NEW_CARD=1 and otherwise when there is none. */
    card = getenv("SOAL_CARD");
    if (card && strncmp(card, FOLDER "/", strlen(FOLDER) + 1) == 0) {
        FILE *existing = fopen(card, "rb");
        if (existing) fclose(existing);
        if (port_setting_number("SOAL_3DS_NEW_CARD", 0) || !existing) {
            remove(card);
            copy_file("romfs:/card.raw", card);
        }
    }
    retrace_ticks = malloc(MAX_RETRACES * sizeof *retrace_ticks);
    if (!retrace_ticks) port_fatal("no memory for the retrace times");
    atexit(finish);
    port_3ds_remote_start(argc > 0 ? argv[0] : NULL);
    start_tick = last_tick = svcGetSystemTick();
    return port_main();
}
