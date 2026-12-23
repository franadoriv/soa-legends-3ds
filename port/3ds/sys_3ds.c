/* The port's system layer for a New 3DS (libctru). It replaces port/host/sys_posix.c in the
 * program tools/build/build_arm.py --3ds builds, with the console's memory low (PORT_LOW_MEMORY):
 *
 *   - the console's RAM at 0x08000000 and its hardware area at 0x0C000000, reserved before the C library
 *     starts (libctru's __system_allocateHeaps, replaced); the C library's heap follows the RAM;
 *   - real time from the system tick; a fault is reported with its registers;
 *   - the disc's files and the DOL come from the data title, the program's own RomFS or the SD card;
 *   - settings: romfs:/settings.txt, NAME=VALUE lines (the port's SOAL_* settings), then the player's choices from
 *     the debug menu (sdmc:/3ds/soal/choices.txt), then any NAME=VALUE argument; stderr goes to sdmc:/3ds/soal/log.txt;
 *   - the European languages from the add-on title soal-lang.cia, mounted as lang: (port/host/lang.c);
 *   - every retrace's duration in ticks of the 268 MHz system clock is kept, and when the program ends
 *     (SOAL_FRAMES, a fatal error, a fault, SELECT+START) a report with them and the log is served on TCP port
 *     5000 until the PC reads it (run.py) or START is pressed. The PC connects to the console, so nothing
 *     on the PC has to accept a connection. */
#include <3ds.h>

#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <netinet/in.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/iosupport.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include "port_host.h"
#include "bottom_map.h"
#include "data_title.h"

#define TICKS_PER_SECOND 268111856.0
#define LINEAR_HEAP_SIZE 0x02000000u /* screens, the GPU's commands, vertices and textures, sound */
#define HEAP_END 0x0C000000u         /* RAM and the C library's heap, below the hardware area */
#define FOLDER "sdmc:/3ds/soal"
#define LOG_PATH FOLDER "/log.txt"
#define PORT 5000
#define SOC_SIZE 0x100000
#define MAX_RETRACES 100000

int port_main(void); /* port/host/main.c's main, renamed by the build */
uint32_t port_card_id(int32_t channel); /* card.c */
void port_3ds_live_close(void); /* live_3ds.c */
void port_3ds_remote_start(const char *self); /* remote_3ds.c */
void port_3ds_remote_close(void);
void port_3ds_crash_report(void); /* crash_3ds.c */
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

void port_3ds_bottom_show(void); /* screens_3ds.c */
void port_3ds_text_screen(void);
void port_3ds_bottom_light_end(void);
void port_3ds_poll_apt(void);

/* Once per retrace, from the copy of port/host/vi.c the build patches. */
void port_console_retrace(uint32_t count)
{
    u64 now = svcGetSystemTick();
    (void)count;
    if (retraces < MAX_RETRACES) retrace_ticks[retraces] = (u32)(now - last_tick);
    retraces++;
    last_tick = now;
    { /* SOAL_STUCK_AT=N (a testing aid for remote_3ds.c's restart of a stuck program): the game thread stops here for
       * good at retrace N. */
        static long stuck_at = -1;
        if (stuck_at < 0) stuck_at = (long)port_setting_number("SOAL_STUCK_AT", 0);
        if (stuck_at > 0 && retraces == (u32)stuck_at) {
            port_log("stuck on purpose at retrace %lu (SOAL_STUCK_AT)", (unsigned long)retraces);
            for (;;) svcSleepThread(100000000LL);
        }
    }
    { /* SOAL_FAULT_AT=N (a testing aid for crash_3ds.c's reports): the game thread writes to address 0x10 at retrace N,
       * a data abort that on_fault reports as a fault of the game's. */
        static long fault_at = -1;
        if (fault_at < 0) fault_at = (long)port_setting_number("SOAL_FAULT_AT", 0);
        if (fault_at > 0 && retraces == (u32)fault_at) {
            port_log("a fault on purpose at retrace %lu (SOAL_FAULT_AT)", (unsigned long)retraces);
            *(volatile u32 *)0x10 = 1;
        }
    }
    if (retraces % 60 == 0) {
        port_3ds_poll_apt();
        hidScanInput();
        if ((hidKeysHeld() & (KEY_START | KEY_SELECT)) == (KEY_START | KEY_SELECT)) {
            port_log("stopped by SELECT and START at retrace %lu", (unsigned long)retraces);
            port_3ds_bottom_stop();
            exit(4);
        }
    }
    if (port_3ds_remote_wants_restart()) {
        port_log("restarting, as the PC asked (remote.py), at retrace %lu", (unsigned long)retraces);
        port_3ds_bottom_stop();
        exit(5);
    }
}

/* Time by kind of work (port_host.h's PORT_TIME_*): what runs between a push and its pop is charged to
 * the kind pushed, the rest to the game. The system tick is read twice a push; a few thousand pushes a
 * retrace cost a fraction of a millisecond. */
typedef struct TimeKeeping {
    u64 spent[PORT_TIME_KINDS], mark;
    int stack[16], depth; /* deeper pushes count, and are charged to the sixteenth */
} __attribute__((aligned(32))) TimeKeeping; /* each thread in its own cache lines (port_host.h) */
static TimeKeeping game_time, drawing_time, sound_time, bottom_time;
static _Thread_local TimeKeeping *own_time;

void port_3ds_bottom_timer(void)
{
    own_time = &bottom_time;
    bottom_time.mark = svcGetSystemTick();
}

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

/* The guest's timers (port_time.h): SOAL_GUEST_TIMES=1. Off by default: each reads the system tick, and in
 * Ninja they run a few thousand times a retrace, which cost the game's thread about 4.5 ms a retrace in the
 * heavy window 4100-4700. */
static int guest_times = -1;
static int always_open; /* the game thread's open timers of kinds timed always (PORT_TIME_DECODE: a few calls a second) */

void port_time_guest_push(int kind)
{
    if (guest_times < 0) guest_times = port_setting_number("SOAL_GUEST_TIMES", 0) != 0;
    if (guest_times) {
        port_time_push(kind);
    } else if (kind == PORT_TIME_DECODE) {
        always_open++;
        port_time_push(kind);
    }
}

void port_time_guest_pop(void)
{
    if (guest_times > 0) {
        port_time_pop();
    } else if (always_open) {
        always_open--;
        port_time_pop();
    }
}

uint32_t port_counts[8] __attribute__((aligned(32))); /* port_host.h */

/* For remote_3ds.c: the ticks spent so far in each kind of work, on the game's thread (0), the drawing
 * thread (1), sound (2) or bottom screen (3), the time since the thread's last push or pop with them: a thread
 * may go long without one. Read while the thread writes them: a close reading. */
void port_3ds_time_spent(int thread, uint64_t out[PORT_TIME_KINDS])
{
    const TimeKeeping *k = thread == 3 ? &bottom_time : thread == 2 ? &sound_time : thread ? &drawing_time : &game_time;
    u64 mark = __atomic_load_n(&k->mark, __ATOMIC_RELAXED), now = svcGetSystemTick();
    int i, depth = __atomic_load_n(&k->depth, __ATOMIC_RELAXED);
    for (i = 0; i < PORT_TIME_KINDS; i++) out[i] = k->spent[i];
    if (mark && now > mark && depth >= 0) out[time_kind(k, depth)] += now - mark;
}

/* -- the log -------------------------------------------------------------------------------------------- */

/* stderr goes to sdmc:/3ds/soal/log.txt through a ring in memory that a thread of its own writes out (device
 * "soallog:"). A write to the SD card takes milliseconds: written line by line from the thread that logged, the lines
 * of every 600 retraces (some ten at once) held the game's thread about 100 ms each time, and the sound ran dry
 * (2026-12-18). The writer runs on the game's core below the game's thread, so it writes while the game waits; a full
 * ring makes the one who logs wait for room. The end of the run (finish), a fault and a forced end empty the ring. */
#define LOG_RING (128 * 1024)
static struct {
    FILE *file;
    char ring[LOG_RING];
    size_t head, tail; /* bytes put and taken: head - tail in the ring */
    LightLock lock, out;
    LightEvent wake;
    Thread thread;
    volatile int quit, closed;
} logw;

/* Takes what the ring holds into the file (the caller holds logw.out). */
static void log_out(void)
{
    for (;;) {
        size_t tail, used, at, piece;
        LightLock_Lock(&logw.lock);
        tail = logw.tail;
        used = logw.head - tail;
        LightLock_Unlock(&logw.lock);
        if (!used) break;
        at = tail % LOG_RING;
        piece = LOG_RING - at < used ? LOG_RING - at : used;
        if (logw.file) fwrite(logw.ring + at, 1, piece, logw.file);
        LightLock_Lock(&logw.lock);
        logw.tail = tail + piece;
        LightLock_Unlock(&logw.lock);
    }
    if (logw.file) fflush(logw.file);
}

static void log_main(void *unused)
{
    (void)unused;
    while (!logw.quit) {
        LightEvent_Wait(&logw.wake);
        LightLock_Lock(&logw.out);
        log_out();
        LightLock_Unlock(&logw.out);
    }
}

static int log_open(struct _reent *r, void *file, const char *path, int flags, int mode)
{
    (void)r, (void)file, (void)path, (void)flags, (void)mode;
    return 0;
}

static int log_close(struct _reent *r, void *file)
{
    (void)r, (void)file;
    return 0;
}

static ssize_t log_write(struct _reent *r, void *file, const char *data, size_t length)
{
    size_t done = 0;
    (void)r, (void)file;
    if (logw.closed) return (ssize_t)length;
    while (done < length) {
        size_t room, n, at, piece, i;
        LightLock_Lock(&logw.lock);
        room = LOG_RING - (logw.head - logw.tail);
        n = length - done < room ? length - done : room;
        for (i = 0; i < n; i += piece) {
            at = (logw.head + i) % LOG_RING;
            piece = LOG_RING - at < n - i ? LOG_RING - at : n - i;
            memcpy(logw.ring + at, data + done + i, piece);
        }
        logw.head += n;
        LightLock_Unlock(&logw.lock);
        done += n;
        if (!logw.thread || threadGetCurrent() == logw.thread) { /* no writer, or the writer itself: written now */
            LightLock_Lock(&logw.out);
            log_out();
            LightLock_Unlock(&logw.out);
        } else {
            LightEvent_Signal(&logw.wake);
            if (done < length) svcSleepThread(1000000LL); /* full: the writer makes room */
        }
    }
    return (ssize_t)length;
}

static const devoptab_t log_device = {
    .name = "soallog",
    .structSize = sizeof(int),
    .open_r = log_open,
    .close_r = log_close,
    .write_r = log_write,
};

/* stderr to the log file (its writer on the game's core, below the game's thread). 0 when the file cannot be made. */
static int log_begin(void)
{
    s32 priority = 0x30;
    logw.file = fopen(LOG_PATH, "w");
    if (!logw.file) return 0;
    setvbuf(logw.file, NULL, _IOFBF, 16 * 1024);
    LightLock_Init(&logw.lock);
    LightLock_Init(&logw.out);
    LightEvent_Init(&logw.wake, RESET_ONESHOT);
    if (AddDevice(&log_device) < 0 || !freopen("soallog:", "w", stderr)) {
        if (!freopen(LOG_PATH, "a", stderr)) return 0; /* the old way */
        fclose(logw.file);
        logw.file = NULL;
        return 1;
    }
    svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    logw.thread = threadCreate(log_main, NULL, 0x4000, priority < 0x3F ? priority + 1 : priority, 0, false);
    return 1;
}

/* The ring written out and the file closed: the writer stopped first (waited for 2 s at most: a fault may have
 * stopped it). `wait_only`: from another thread than a stuck game thread (port_3ds_end_forced), whose locks are not
 * taken: the writer is asked to write what it holds and given 500 ms. */
static void log_end(int wait_only)
{
    if (logw.closed || !logw.file) return;
    if (wait_only) {
        int i;
        LightEvent_Signal(&logw.wake);
        for (i = 0; i < 50 && logw.head != logw.tail; i++) svcSleepThread(10000000LL);
        return;
    }
    fflush(stderr);
    if (logw.thread && threadGetCurrent() != logw.thread) {
        logw.quit = 1;
        LightEvent_Signal(&logw.wake);
        if (R_SUCCEEDED(threadJoin(logw.thread, 2000000000LL))) {
            threadFree(logw.thread);
            logw.thread = NULL;
        }
    }
    if (!logw.thread) {
        LightLock_Lock(&logw.out);
        log_out();
        LightLock_Unlock(&logw.out);
    }
    logw.closed = 1;
    fclose(logw.file);
    logw.file = NULL;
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

/* The sound thread (sound.c) on the second core, the system's: the application may use the share of its
 * time SOAL_CORE1_SHARE gives (percent, APT_SetAppCpuTimeLimit), at priority SOAL_SOUND_PRIORITY (0x18
 * the highest an application has, 0x3F the lowest). The system's own services run there: the network,
 * the GPU's commands, the files, the sound output. A share of 80, or this thread at 0x18 with 30, left
 * the network starved (2026-12-04: answers took seconds, then none came). 40 by default (2026-12-06): with 30 the
 * game thread waited for the mix in the lighter scenes (2.7 ms a retrace in 8000-8600 of the attract demo, 5.4 at the
 * title), with 50 the GPU's commands waited on that core (the heaviest scene a retrace a second slower).
 * SOAL_SOUND_CORE=2 puts it on the New 3DS's third core instead, the drawing thread's (all of it the application's),
 * a priority below that thread (SOAL_SOUND_PRIORITY too, if given): it runs while the drawing thread waits for work
 * (port_sys_pause). On a 3DS without that core, the second core as above. */
static void (*sound_run)(void);
static LightEvent sound_event, mixed_event; /* the thread's work given; a list mixed (port_sys_sound_mixed) */

static void sound_main(void *unused)
{
    (void)unused;
    own_time = &sound_time;
    sound_time.mark = svcGetSystemTick();
    sound_run();
}

int port_sys_sound_thread(void (*run)(void))
{
    long share = port_setting_number("SOAL_CORE1_SHARE", 40), priority;
    Result result;

    if (port_setting_number("SOAL_SOUND_CORE", 1) == 2) {
        s32 game = 0x30;
        svcGetThreadPriority(&game, CUR_THREAD_HANDLE);
        priority = port_setting_number("SOAL_SOUND_PRIORITY", game < 0x3F ? game + 1 : 0x3F);
        if (priority < 0x18 || priority > 0x3F) priority = 0x3F;
        LightEvent_Init(&sound_event, RESET_ONESHOT);
        LightEvent_Init(&mixed_event, RESET_ONESHOT);
        sound_run = run;
        if (threadCreate(sound_main, NULL, 0x8000, (s32)priority, 2, true)) {
            port_log("sound thread on the third core, priority 0x%lX", priority);
            return 1;
        }
        port_log("no sound thread on the third core: on the second");
    }
    if (share <= 0) return 0;
    if (share > 80) share = 80;
    result = APT_SetAppCpuTimeLimit((u32)share);
    if (R_FAILED(result) && share > 30) {
        /* more than the title's extended header allows (its low 7 bits: 30 in the usual 0x9E; tools/3ds/cia.rsf
         * gives 80) */
        port_log("APT_SetAppCpuTimeLimit(%ld): %08lX; 30 instead", share, (unsigned long)result);
        result = APT_SetAppCpuTimeLimit(30);
    }
    if (R_FAILED(result)) {
        port_log("no time on the second core (APT_SetAppCpuTimeLimit: %08lX)", (unsigned long)result);
        return 0;
    }
    LightEvent_Init(&sound_event, RESET_ONESHOT);
    LightEvent_Init(&mixed_event, RESET_ONESHOT);
    sound_run = run;
    priority = port_setting_number("SOAL_SOUND_PRIORITY", 0x3F);
    if (priority < 0x18 || priority > 0x3F) priority = 0x3F;
    if (!threadCreate(sound_main, NULL, 0x8000, (s32)priority, 1, true)) {
        port_log("no thread on the second core: the sound processor's work stays on the game's thread");
        return 0;
    }
    port_log("sound thread on the second core, %ld%% of its time, priority 0x%lX", share, priority);
    return 1;
}

void port_sys_sound_sleep(void)
{
    LightEvent_Wait(&sound_event);
}

void port_sys_sound_wake(void)
{
    LightEvent_Signal(&sound_event);
}

void port_sys_sound_mixed(void)
{
    LightEvent_Signal(&mixed_event);
}

void port_sys_sound_mixed_wait(uint64_t ns)
{
    if (sound_run) LightEvent_WaitTimeout(&mixed_event, (s64)ns);
    else svcSleepThread((s64)ns);
}

/* The disc's reads (dvd.c) on a thread of their own, on the game's core and above it in priority: it spends
 * its time waiting for the file service, and the game's thread goes on meanwhile, as the console's went
 * on while its drive read. */
static void (*io_run)(void);
static LightEvent io_event;

static void io_main(void *unused)
{
    (void)unused;
    io_run();
}

int port_sys_io_thread(void (*run)(void))
{
    s32 priority = 0x30;

    if (!port_setting_number("SOAL_IO_THREAD", 1)) return 0;
    svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    io_run = run;
    LightEvent_Init(&io_event, RESET_ONESHOT);
    if (!threadCreate(io_main, NULL, 0x8000, priority > 0x18 ? priority - 1 : priority, 0, true)) {
        port_log("no thread for the disc's reads: they are made on the game's thread");
        return 0;
    }
    return 1;
}

void port_sys_io_sleep(void)
{
    LightEvent_Wait(&io_event);
}

void port_sys_io_wake(void)
{
    LightEvent_Signal(&io_event);
}

/* Something to read once beside the game, on the drawing thread's core and below it. */
static void reader_main(void *run) { ((void (*)(void))run)(); }

int port_sys_reader(void (*run)(void))
{
    return threadCreate(reader_main, (void *)run, 0x8000, 0x3B, 2, true) || threadCreate(reader_main, (void *)run, 0x8000, 0x3B, 0, true);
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
    if (state < 0) port_log("no network");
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

/* The log's last fatal error on the end screen, so that a player sees why the program stopped: before, the screen
 * only said how many retraces had run, and a start stopped by a bad card read as a console that did not boot. */
static void show_fatal(void)
{
    static const char mark[] = "[port] FATAL: ";
    const char *last = NULL, *end;
    size_t i;

    for (i = 0; report && i + sizeof mark - 1 <= report_used; i++) {
        if ((i == 0 || report[i - 1] == '\n') && memcmp(report + i, mark, sizeof mark - 1) == 0) last = report + i;
    }
    if (!last) return;
    last += sizeof mark - 1;
    for (end = last; end < report + report_used && *end != '\n' && *end != '\0'; end++) {}
    printf("\nThe program stopped:\n%.*s\n\n", (int)(end - last), last);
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
    for (;;) {
        port_3ds_poll_apt();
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

/* HOME can take the GPU away with the drawing thread still busy. A remote restart can also find the game stuck.
 * In either case leave the heaps mapped until the process ends. Freeing them under a running thread can fault it
 * and leave svcExitProcess waiting for it forever. Only the map and log workers get a bounded wait. */
void port_3ds_end_forced(void)
{
    port_3ds_bottom_join();
    log_end(1);
    if (!aptShouldClose()) socExit(); /* only the remote server shuts down its own sockets here */
    port_3ds_end_without_cleanup();
}

/* On Close, unlike Resume, HOME keeps the GPU. Do not run finish(): it can wait for a frame that will never
 * complete, then try to put the report on screen. */
void port_3ds_poll_apt(void)
{
    if (!aptMainLoop()) {
        port_log("retrace %u: ending, as the system asks", port_frame);
        port_3ds_end_forced();
    }
}

void port_3ds_end_without_cleanup(void)
{
    bool closing = aptShouldClose();
    if (!closing) port_3ds_bottom_light_end();
    if (gspHasGpuRight()) GSPGPU_ReleaseRight();
    aptExit();
    /* aptExit defers the last message to libctru's exit callback, which svcExitProcess bypasses. */
    if (closing) APT_CloseApplication(NULL, 0, 0);
    svcExitProcess();
    for (;;) svcSleepThread(100000000LL);
}

static int data_mounted, languages_mounted;

static void close_romfs(void)
{
    if (languages_mounted) romfsUnmount("lang");
    if (data_mounted) romfsUnmount("disc");
    romfsExit();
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
    port_3ds_bottom_stop();
    port_3ds_bottom_light_end();
    {
        struct mallinfo heap = mallinfo();
        port_log("heap at the end: %lu KB taken from the system, %lu KB in use, %lu KB free in %lu pieces",
                 (unsigned long)heap.arena / 1024, (unsigned long)heap.uordblks / 1024,
                 (unsigned long)heap.fordblks / 1024, (unsigned long)heap.ordblks);
    }
    port_3ds_live_close();
    log_end(0);
    fclose(stderr);
    if (port_3ds_remote_wants_restart()) { /* no report: the loader starts the program again */
        port_3ds_remote_close();
        socExit();
        close_romfs();
        svcControlMemory(&out, GUEST_HW_BASE, 0, GUEST_HW_SIZE, MEMOP_FREE, 0);
        gfxExit();
        return;
    }
    /* the whole log: a trace of the disc and of rand over a full run is a few hundred KB */
    report_size = 64 * 1024 + (size_t)(retraces < MAX_RETRACES ? retraces : MAX_RETRACES) * 16 +
                  (stat(LOG_PATH, &info) == 0 ? (size_t)info.st_size : 0);
    report = malloc(report_size);
    if (!report) {
        /* the heap may be gone with the fault: the game is over, its RAM's last megabyte will do */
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
    port_3ds_text_screen();
    printf("\x1b[1;0Hsoal_3ds: finished after %lu retraces\n", (unsigned long)retraces);
    show_fatal();
    serve(); /* the remote server still answers meanwhile: log, shot, a new build and restart */
    port_3ds_remote_close();
    socExit();
    svcControlMemory(&out, GUEST_HW_BASE, 0, GUEST_HW_SIZE, MEMOP_FREE, 0);
    close_romfs();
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
/* The names in each folder the disc's files were looked for in, read once: the disc's folders hold up to
 * some 1,900 files, and reading one through the system's file service for every file the game opened took
 * a tenth of the game's thread in the throne room of the attract demo (2026-12-04). Sorted without case.
 * On the SD card the file service's own listing gives each entry's size and kind too: a stat() opens the file,
 * and opening a file makes the file service read its folder from the start up to it (FAT), some 0.18 ms an
 * entry: up to 340 ms in the disc's largest folders (2026-12-06). */
typedef struct FolderEntry {
    char *name;
    uint32_t bytes;
    int kind; /* 0: unknown (stat), 1: a file, 2: a folder */
} FolderEntry;

typedef struct Folder {
    char *path;
    FolderEntry *entries;
    int count;
    int missing; /* no such folder (asked again: the file service's answer costs) */
} Folder;

static Folder *folders;
static int folder_count, folder_capacity;

static int compare_entries(const void *a, const void *b)
{
    return strcasecmp(((const FolderEntry *)a)->name, ((const FolderEntry *)b)->name);
}

static void folder_add(Folder *f, int *capacity, const char *name, uint32_t bytes, int kind)
{
    if (f->count == *capacity) {
        *capacity = *capacity ? *capacity * 2 : 64;
        f->entries = realloc(f->entries, (size_t)*capacity * sizeof *f->entries);
        if (!f->entries) port_fatal("out of memory for the disc's folders");
    }
    f->entries[f->count].name = strdup(name);
    if (!f->entries[f->count].name) port_fatal("out of memory for the disc's folders");
    f->entries[f->count].bytes = bytes;
    f->entries[f->count++].kind = kind;
}

/* An SD card folder through the file service: 1, or 0 if it cannot be read so. */
static int folder_read_sd(Folder *f, int *capacity, const char *path)
{
    static FS_DirectoryEntry items[32];
    FS_Archive archive;
    Handle dir;
    u32 got, i;
    int ok = 1;

    if (strncmp(path, "sdmc:/", 6) != 0) return 0;
    if (R_FAILED(FSUSER_OpenArchive(&archive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, "")))) return 0;
    if (R_FAILED(FSUSER_OpenDirectory(&dir, archive, fsMakePath(PATH_ASCII, path + 5)))) {
        FSUSER_CloseArchive(archive);
        return 0;
    }
    for (;;) {
        if (R_FAILED(FSDIR_Read(dir, &got, sizeof items / sizeof *items, items))) {
            ok = 0;
            break;
        }
        if (!got) break;
        for (i = 0; i < got; i++) {
            char name[256];
            size_t n;
            for (n = 0; n < sizeof name - 1 && items[i].name[n]; n++) {
                name[n] = items[i].name[n] < 0x80 ? (char)items[i].name[n] : '?'; /* the disc's names are ASCII */
            }
            name[n] = '\0';
            folder_add(f, capacity, name, (uint32_t)items[i].fileSize,
                       items[i].attributes & FS_ATTRIBUTE_DIRECTORY ? 2 : 1);
        }
    }
    FSDIR_Close(dir);
    FSUSER_CloseArchive(archive);
    return ok;
}

static const Folder *folder_named(const char *path)
{
    Folder *f;
    int i, capacity = 0;

    for (i = 0; i < folder_count; i++) {
        if (strcmp(folders[i].path, path) == 0) return folders[i].missing ? NULL : &folders[i];
    }
    if (folder_count == folder_capacity) {
        folder_capacity = folder_capacity ? folder_capacity * 2 : 32;
        folders = realloc(folders, (size_t)folder_capacity * sizeof *folders);
        if (!folders) port_fatal("out of memory for the disc's folders");
    }
    f = &folders[folder_count];
    f->entries = NULL;
    f->count = 0;
    f->missing = 0;
    f->path = strdup(path);
    if (!f->path) port_fatal("out of memory for the disc's folders");
    folder_count++;
    if (!folder_read_sd(f, &capacity, path)) {
        DIR *dir;
        struct dirent *item;
        char open_path[512];
        size_t n = strlen(path);
        for (i = 0; i < f->count; i++) free(f->entries[i].name);
        f->count = 0;
        /* A mount's root ("lang:") opens only as "lang:/" in libctru's RomFS. */
        snprintf(open_path, sizeof open_path, "%s%s", path, n && path[n - 1] == ':' ? "/" : "");
        dir = opendir(open_path);
        if (!dir) {
            free(f->entries);
            f->entries = NULL;
            f->missing = 1;
            return NULL;
        }
        while ((item = readdir(dir)) != NULL) folder_add(f, &capacity, item->d_name, 0, 0);
        closedir(dir);
    }
    qsort(f->entries, (size_t)f->count, sizeof *f->entries, compare_entries);
    return f;
}

/* The disc's large folders split (SOAL_DISC_SPLIT, below): ROOT-split/FOLDER/NN/NAME, FOLDER in lower case, NN the
 * name's bucket. Opening a file makes the file service read its folder from the start up to it: a folder of 1,900
 * files took up to 340 ms an open, one of 30 a few ms. */
#define SPLIT_BUCKETS 64
#define SPLIT_LARGE 128 /* a folder of more entries is split */

unsigned port_3ds_split_bucket(const char *name)
{
    uint32_t hash = 2166136261u; /* FNV-1a, without case */
    for (; *name; name++) hash = (hash ^ (uint8_t)tolower((unsigned char)*name)) * 16777619u;
    return hash % SPLIT_BUCKETS;
}

/* 1: found in its bucket; 0: its folder is not split; -1: its folder is split and the file is not in its bucket. The
 * last is final: the split moves only files, the disc's split folders (battle, bchara, beff, field, sound) hold no
 * folders, and their plain folders, emptied, are slow to read: a FAT folder keeps its deleted entries, and reading
 * field/ walked about 1,900 of them, 0.39 s on the game's thread (the sound ran dry) at each new missing name's
 * first lookup. */
static int split_find(const char *root, const char *path, char *host, size_t size, uint32_t *bytes, int *directory)
{
    char folder[512];
    const char *name = strrchr(path, '/');
    const Folder *f;
    const FolderEntry *found;
    FolderEntry key;
    size_t n, i;

    if (!name || name == path || !name[1] || strncmp(root, "sdmc:/", 6) != 0) return 0;
    n = (size_t)snprintf(folder, sizeof folder, "%s-split/", root);
    for (i = 0; path + i < name && n < sizeof folder - 4; i++) folder[n++] = (char)tolower((unsigned char)path[i]);
    folder[n] = '\0';
    if (!folder_named(folder)) return 0;
    snprintf(folder + n, sizeof folder - n, "/%02u", port_3ds_split_bucket(name + 1));
    f = folder_named(folder);
    if (!f) return -1;
    key.name = (char *)(name + 1);
    found = bsearch(&key, f->entries, (size_t)f->count, sizeof *f->entries, compare_entries);
    if (!found || found->kind != 1) return -1;
    snprintf(host, size, "%s/%s", folder, found->name);
    *bytes = found->bytes;
    *directory = 0;
    return 1;
}

int port_sys_find_file(const char *root, const char *path, char *host, size_t size, uint32_t *bytes, int *directory)
{
    char rest[256], *token, *save = NULL;
    const FolderEntry *found = NULL;
    struct stat info;

    int split = split_find(root, path, host, size, bytes, directory);

    if (split) return split > 0;
    snprintf(host, size, "%s", root);
    snprintf(rest, sizeof rest, "%s", path);
    for (token = strtok_r(rest, "/", &save); token; token = strtok_r(NULL, "/", &save)) {
        const Folder *folder = folder_named(host);
        FolderEntry key;
        if (!folder) return 0;
        key.name = token;
        found = bsearch(&key, folder->entries, (size_t)folder->count, sizeof *folder->entries, compare_entries);
        if (!found) return 0;
        strncat(host, "/", size - strlen(host) - 1);
        strncat(host, found->name, size - strlen(host) - 1);
    }
    if (found && found->kind) {
        *bytes = found->kind == 1 ? found->bytes : 0;
        *directory = found->kind == 2;
        return 1;
    }
    if (stat(host, &info) != 0) return 0;
    *bytes = (uint32_t)info.st_size;
    *directory = S_ISDIR(info.st_mode);
    return 1;
}

/* A folder's entries, read now (not kept): 1, or 0 if it cannot be read through the file service. */
static int folder_list(const char *path, Folder *f)
{
    int capacity = 0, i;

    f->entries = NULL;
    f->count = 0;
    if (folder_read_sd(f, &capacity, path)) return 1;
    for (i = 0; i < f->count; i++) free(f->entries[i].name);
    free(f->entries);
    f->entries = NULL;
    f->count = 0;
    return 0;
}

static void folder_free(Folder *f)
{
    int i;
    for (i = 0; i < f->count; i++) free(f->entries[i].name);
    free(f->entries);
    f->entries = NULL;
    f->count = 0;
}

static void split_progress(const char *what, int moved, int failed, double start)
{
    port_log("disc %s: %d files moved, %d failed, %.0f s", what, moved, failed, port_sys_seconds() - start);
    port_3ds_text_screen(); /* minutes of work before the game starts: shown */
    printf("\x1b[2;0Hdisc %s: %d files, %.0f s   ", what, moved + failed, port_sys_seconds() - start);
}

/* SOAL_DISC_SPLIT=1: each folder of the disc (SOAL_DISC, on the SD card) of more than SPLIT_LARGE entries has its
 * files moved into ROOT-split (split_find), once, before the game starts; -1 moves them back. A run stopped half way
 * leaves both trees, which split_find and the plain lookup read together: the next run goes on. Each move looks the
 * file up in its old folder: 5,538 files in 30 minutes (2026-12-06). */
static void disc_split(const char *root, int join)
{
    char from[512], to[512], split[512], lower[256];
    Folder top, inner, bucket;
    int i, j, k, moved = 0, failed = 0;
    double start = port_sys_seconds();
    const char *what = join ? "join" : "split";

    snprintf(split, sizeof split, "%s-split", root);
    if (!folder_list(join ? split : root, &top)) {
        port_log("disc %s: cannot read %s", what, join ? split : root);
        return;
    }
    port_log("disc %s: %s, %d entries", what, join ? split : root, top.count);
    for (i = 0; i < top.count; i++) {
        size_t n;
        if (top.entries[i].kind != 2) continue;
        for (n = 0; top.entries[i].name[n] && n < sizeof lower - 1; n++) {
            lower[n] = (char)tolower((unsigned char)top.entries[i].name[n]);
        }
        lower[n] = '\0';
        if (!join) {
            uint64_t made = 0;
            snprintf(from, sizeof from, "%s/%s", root, top.entries[i].name);
            if (!folder_list(from, &inner)) continue;
            if (inner.count > SPLIT_LARGE) {
                port_log("disc split: %s, %d entries", top.entries[i].name, inner.count);
                mkdir(split, 0777);
                snprintf(to, sizeof to, "%s/%s", split, lower);
                mkdir(to, 0777);
                for (j = 0; j < inner.count; j++) {
                    unsigned b = port_3ds_split_bucket(inner.entries[j].name);
                    if (inner.entries[j].kind != 1) continue;
                    if (!(made >> b & 1)) {
                        snprintf(to, sizeof to, "%s/%s/%02u", split, lower, b);
                        mkdir(to, 0777);
                        made |= 1ull << b;
                    }
                    snprintf(from, sizeof from, "%s/%s/%s", root, top.entries[i].name, inner.entries[j].name);
                    snprintf(to, sizeof to, "%s/%s/%02u/%s", split, lower, b, inner.entries[j].name);
                    if (rename(from, to) == 0) moved++;
                    else failed++;
                    if ((moved + failed) % 100 == 0) split_progress(what, moved, failed, start);
                }
            }
            folder_free(&inner);
        } else {
            /* back into the plain folder of that name (any case), made if missing */
            Folder plain;
            const char *name = top.entries[i].name;
            if (folder_list(root, &plain)) {
                for (j = 0; j < plain.count; j++) {
                    if (plain.entries[j].kind == 2 && strcasecmp(plain.entries[j].name, top.entries[i].name) == 0) {
                        snprintf(lower, sizeof lower, "%s", plain.entries[j].name);
                        name = lower;
                        break;
                    }
                }
                folder_free(&plain);
            }
            snprintf(to, sizeof to, "%s/%s", root, name);
            mkdir(to, 0777);
            snprintf(from, sizeof from, "%s/%s", split, top.entries[i].name);
            if (!folder_list(from, &inner)) continue;
            for (j = 0; j < inner.count; j++) {
                char folder[512];
                if (inner.entries[j].kind != 2) continue;
                snprintf(folder, sizeof folder, "%s/%s/%s", split, top.entries[i].name, inner.entries[j].name);
                if (!folder_list(folder, &bucket)) continue;
                for (k = 0; k < bucket.count; k++) {
                    if (bucket.entries[k].kind != 1) continue;
                    snprintf(from, sizeof from, "%s/%s", folder, bucket.entries[k].name);
                    snprintf(to, sizeof to, "%s/%s/%s", root, name, bucket.entries[k].name);
                    if (rename(from, to) == 0) moved++;
                    else failed++;
                    if ((moved + failed) % 100 == 0) split_progress(what, moved, failed, start);
                }
                folder_free(&bucket);
                rmdir(folder);
            }
            folder_free(&inner);
            snprintf(from, sizeof from, "%s/%s", split, top.entries[i].name);
            rmdir(from);
        }
    }
    folder_free(&top);
    if (join) rmdir(split);
    split_progress(join ? "join done" : "split done", moved, failed, start);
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

#define CHOICES FOLDER "/choices.txt"

/* The player's choices from the debug menu (live_3ds.c), kept for later starts: NAME=VALUE lines in CHOICES, read
 * after the RomFS's settings. This one's value replaced or added; written whole, then put in the old one's place. */
int port_3ds_keep_choice(const char *name, const char *value)
{
    char lines[16][128], line[128];
    size_t length = strlen(name);
    int count = 0, found = 0, i, whole;
    FILE *file = fopen(CHOICES, "r");

    if (file) {
        while (count < 16 && fgets(line, sizeof line, file)) {
            line[strcspn(line, "\r\n")] = '\0';
            if (!line[0]) continue;
            if (!strncmp(line, name, length) && line[length] == '=') {
                if (found) continue;
                snprintf(lines[count++], sizeof lines[0], "%s=%s", name, value);
                found = 1;
            } else {
                snprintf(lines[count++], sizeof lines[0], "%s", line);
            }
        }
        fclose(file);
    }
    if (!found && count < 16) snprintf(lines[count++], sizeof lines[0], "%s=%s", name, value);
    file = fopen(CHOICES ".new", "w");
    whole = file != NULL;
    for (i = 0; whole && i < count; i++) whole = fprintf(file, "%s\n", lines[i]) > 0;
    if (file && fclose(file) != 0) whole = 0;
    if (whole) {
        remove(CHOICES); /* the SD card's rename does not replace a file */
        whole = rename(CHOICES ".new", CHOICES) == 0;
    }
    if (!whole) {
        port_log("cannot keep %s=%s in %s: %s", name, value, CHOICES, strerror(errno));
        remove(CHOICES ".new");
    }
    return whole;
}

/* The console's language as lang.c numbers the European disc's: 1 French, 2 Spanish, 3 German; -1 for any other
 * (English included: the American text is the game's own). */
int port_sys_language(void)
{
    static int language = -3;
    if (language == -3) {
        u8 system = 0xFF;
        language = -1;
        if (R_SUCCEEDED(cfguInit())) {
            if (R_SUCCEEDED(CFGU_GetSystemLanguage(&system))) {
                language = system == CFG_LANGUAGE_FR ? 1 : system == CFG_LANGUAGE_ES ? 2 : system == CFG_LANGUAGE_DE ? 3 : -1;
            }
            cfguExit();
        }
        port_log("the console's language: %u (%s)", system, language < 0 ? "no translation of its own" :
                 port_language_shown(language));
    }
    return language;
}

static int drawable(unsigned code)
{
    extern unsigned port_font_row(unsigned code, int row);
    int row;

    if (code == ' ') return 1;
    if (code < 0x20 || code > 0xFF) return 0;
    for (row = 0; row < 12; row++)
        if (port_font_row(code, row)) return 1;
    return 0;
}

/* The name in the console's own settings, for the naval battles; empty when it has letters the port's do not (font_port.c:
 * Latin ones, whose codes are the same in UTF-16 and in the European text). */
void port_sys_owner(char *name, unsigned size)
{
    struct { u16 name[11]; u16 zero; u32 checked; } user; /* configuration block 0x000A0000: UTF-16 */
    unsigned i;

    if (!size) return;
    name[0] = 0;
    if (R_FAILED(cfguInit())) return;
    memset(&user, 0, sizeof user);
    if (R_SUCCEEDED(CFGU_GetConfigInfoBlk2(sizeof user, 0x000A0000, &user))) {
        for (i = 0; i < 10 && i + 1 < size && drawable(user.name[i]); i++) name[i] = (char)user.name[i];
        name[i < 10 && user.name[i] ? 0 : i] = 0;
    }
    cfguExit();
}

/* The languages (soal-lang.cia: an add-on title of its own, the data title's ID with SOAL_LANG_VARIATION), mounted as
 * lang: when the settings look for them there (cia.py). Without them, the American text: no error. */
static void mount_languages(void)
{
    const u64 title = 0x0004008C00000000ULL | ((u64)SOAL_UNIQUE_ID << 8) | SOAL_LANG_VARIATION;
    Result rc = romfsMountFromTitle(title, MEDIATYPE_SD, "lang");
    languages_mounted = R_SUCCEEDED(rc);
    if (languages_mounted) {
        port_log("languages: soal-lang.cia mounted as lang: (title %016llX)", (unsigned long long)title);
    } else {
        port_log("languages: soal-lang.cia is not installed (title %016llX: %08lX)", (unsigned long long)title,
                 (unsigned long)rc);
    }
}

/* A copy made whole or not at all: written to TO.new and renamed when every byte is there, else removed. The copy
 * straight to TO that came before left a card cut short on a full SD card, and every start after it stopped (GitHub
 * issues #2 and #3; card.c now makes such a card again). */
static int copy_file(const char *from, const char *to)
{
    static char buffer[65536];
    char temporary[512];
    FILE *in = fopen(from, "rb"), *out;
    size_t got;
    int whole;

    if (!in) return 0;
    snprintf(temporary, sizeof temporary, "%s.new", to);
    remove(temporary);
    out = fopen(temporary, "wb");
    whole = out != NULL;
    while (whole && (got = fread(buffer, 1, sizeof buffer, in)) > 0) whole = fwrite(buffer, 1, got, out) == got;
    whole = whole && !ferror(in);
    if (out && fclose(out) != 0) whole = 0;
    fclose(in);
    if (whole && rename(temporary, to) != 0) whole = 0;
    if (!whole) {
        port_log("cannot copy %s to %s: %s", from, to, strerror(errno));
        remove(temporary);
    }
    return whole;
}

/* Keep the program's RomFS mounted for its pictures, card and symbols. Check the disc before
 * opening the player's card or starting any threads, so a missing install can exit normally. */
static int mount_disc(void)
{
    const u64 title = 0x0004008C00000000ULL | ((u64)SOAL_UNIQUE_ID << 8);
    static const char expected[] = SOAL_DATA_VERSION " " SOAL_DISC_ID "\n";
    char stamp[sizeof expected];
    Result rc = romfsMountFromTitle(title, MEDIATYPE_SD, "disc");
    data_mounted = R_SUCCEEDED(rc);
    if (data_mounted) {
        FILE *file = fopen("disc:/stamp", "rb");
        if (file) {
            size_t n = fread(stamp, 1, sizeof stamp, file);
            int valid = n == sizeof expected - 1 && !ferror(file) && !memcmp(stamp, expected, n);
            fclose(file);
            if (valid) return 1;
        }
    }
    port_3ds_text_screen();
    if (data_mounted) {
        printf("Game data is out of date or invalid.\n");
    } else {
        printf("Game data missing or unreadable.\nError %08lX\n", (unsigned long)rc);
    }
    printf("\nInstall soal-data.cia from this\nrelease and start the game again.\n"
           "Required format " SOAL_DATA_VERSION " (" SOAL_DISC_ID ")\n\nPress START to exit.\n");
    for (;;) {
        port_3ds_poll_apt();
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gspWaitForVBlank();
    }
    return 0;
}

int main(int argc, char **argv)
{
    char line[512];
    const char *card;
    FILE *settings;
    int i;

    osSetSpeedupEnable(true);
    gfxInitDefault();
    port_3ds_bottom_show();
    if (romfsInit() != 0) {
        port_3ds_text_screen();
        printf("no RomFS\n");
    }
    mkdir("sdmc:/3ds", 0777);
    mkdir(FOLDER, 0777);
    remove(FOLDER "/log-before.txt"); /* the log of the run before: what it said last, if it took the console down */
    rename(LOG_PATH, FOLDER "/log-before.txt");
    if (!log_begin()) {
        port_3ds_text_screen();
        printf("cannot write %s\n", LOG_PATH);
    }
    setvbuf(stderr, NULL, _IOLBF, 1024); /* line by line into the ring: its writer keeps the file up to date */
    {
        /* The program is built to load words from any address (tools/build/clang_arm.py, -munaligned-access): a
         * word read at an odd address must give the four bytes there. */
        static const uint8_t bytes[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        const uint8_t *volatile at = bytes + 1;
        uint32_t word;
        __asm__ volatile("ldr %0, [%1]" : "=r"(word) : "r"(at));
        if (word != 0x05040302u) port_log("FATAL: a word read at an odd address gave %08lX", (unsigned long)word);
    }
    settings = fopen("romfs:/settings.txt", "r");
    if (settings) {
        while (fgets(line, sizeof line, settings)) {
            line[strcspn(line, "\r\n")] = '\0';
            set_from(line);
        }
        fclose(settings);
    }
    settings = fopen(CHOICES, "r"); /* the player's choices (the debug menu) */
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
    if ((!strncmp(port_setting("SOAL_DISC", ""), "disc:/", 6) ||
         !strncmp(port_setting("SOAL_DOL", ""), "disc:/", 6)) && !mount_disc()) {
        close_romfs();
        gfxExit();
        return 1;
    }
    if (!strncmp(port_setting("SOAL_LANG_DIR", ""), "lang:", 5)) mount_languages();
    /* The card, only in this program's folder: a copy of the RomFS's empty card, the one the PC's runs
     * start from (run.py), for every run with SOAL_3DS_NEW_CARD=1 and otherwise when there is none. A player's card is
     * never removed here. If the copy fails, card.c makes the card (or says why it cannot). */
    card = getenv("SOAL_CARD");
    if (card && strncmp(card, FOLDER "/", strlen(FOLDER) + 1) == 0) {
        struct stat info;
        if (port_setting_number("SOAL_3DS_NEW_CARD", 0)) {
            remove(card);
            copy_file("romfs:/card.raw", card);
        } else if (stat(card, &info) != 0) {
            copy_file("romfs:/card.raw", card);
        }
    }
    retrace_ticks = malloc(MAX_RETRACES * sizeof *retrace_ticks);
    if (!retrace_ticks) port_fatal("no memory for the retrace times");
    atexit(finish);
    port_3ds_crash_report(); /* crash_3ds.c: the run before's fatal error, if SOAL_CRASH_DSN */
    port_3ds_bottom_start();
    port_3ds_remote_start(argc > 0 ? argv[0] : NULL);
    if (port_setting_number("SOAL_DISC_SPLIT", 0)) {
        const char *root = port_setting("SOAL_DISC", "");
        if (strncmp(root, "sdmc:/", 6) == 0) disc_split(root, port_setting_number("SOAL_DISC_SPLIT", 0) < 0);
        port_3ds_bottom_show(); /* the picture again if the split showed its progress */
    }
    /* The card's image read now (card.c, at its first use): reading 2 MB from the SD card takes about half a second,
     * which on the game's thread, at the title, was half a second of silence. */
    port_card_id(0);
    start_tick = last_tick = svcGetSystemTick();
    int result = port_main();
    port_3ds_bottom_stop();
    return result;
}
