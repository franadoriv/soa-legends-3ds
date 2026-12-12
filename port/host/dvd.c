/* Disc access: files come from the user's extracted disc (SOAL_DISC). Host code.
 *
 * The game opens files by path or by entry number and reads them asynchronously, polling the command
 * block or waiting for a callback. Here a read fills the buffer at once and reports as finished at the
 * next poll or retrace, after the call that started it has returned, as on the console.
 *
 * SOAL_DVD_RATE=BYTES (a second) makes a read take the time the drive would take at that rate, counted
 * in retraces (port_frame), so that a run stays the same from one machine to the next: a read starts when
 * the one before it has ended, and is reported finished at the first poll or retrace after its end. A game
 * that waits for a read in a loop lets no retrace pass here (on the console the clock goes on meanwhile):
 * after 256 polls in one retrace with a read pending, the clock moves on to that read's end. 0: reads end
 * at once, as the port's tests have them (tools/make.py). The default, 2.5 MB a second, is between the
 * drive's inner and outer speed [I]; with reads that end at once the attract demo stops for good when a
 * character appears (docs/port.md).
 *
 * Where the system gives a thread for the reads (port_sys_io_thread: a 3DS), they are made there, in their
 * order, while the game goes on, and a read is reported finished only once it is made too; elsewhere in
 * DVDReadAsyncPrio. The last few files read stay open: on a 3DS, opening a file in one of the disc's large
 * folders made the file service walk through the folder each time. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"
#ifdef __3DS__
#include "bottom_map.h"
#endif

/* DVDCommandBlock and DVDFileInfo (dolphin/dvd.h), by offset. */
#define CB_COMMAND 0x08
#define CB_STATE 0x0C
#define CB_OFFSET 0x10
#define CB_LENGTH 0x14
#define CB_ADDR 0x18
#define CB_TRANSFERRED 0x20
#define FI_START 0x30
#define FI_LENGTH 0x34
#define FI_CALLBACK 0x38
#define STATE_END 0
#define STATE_BUSY 1

typedef void (*DVDCallback)(int32_t result, void *file_info);

typedef struct Entry {
    char guest[256]; /* normalized path from the disc root, without a leading slash */
    char host[512];
    const char *path; /* host, in memory of its own: the reader's (entries moves as it grows) */
    uint32_t size;
    int directory;
} Entry;

static Entry *entries;
static int entry_count, entry_capacity;
static char current[256]; /* current directory, normalized, "" for the root */
static void *pending[64];
static uint64_t pending_end[64]; /* in thousandths of a retrace */
static int pending_count;
static uint64_t drive_free;      /* when the drive has finished the reads queued (thousandths of a retrace) */
static long rate = -1;

static uint32_t pending_read[64]; /* the number of each pending command's read */

typedef struct Read {
    const char *path;
    void *address;
    uint32_t length, offset;
    uint32_t made_us; /* the reader's time making it (the log) */
} Read;
static Read reads[64];
static uint32_t reads_queued, reads_made; /* counts: the game's thread writes the first, the reader the second */
static int reader = -1;          /* 1: a thread makes the reads (port_sys_io_thread) */

#define OPEN_FILES 8
static FILE *open_file[OPEN_FILES]; /* the reader's */
static const char *open_path[OPEN_FILES];
static unsigned open_next;

static FILE *file_at(const char *path)
{
    unsigned i;

    for (i = 0; i < OPEN_FILES; i++) {
        if (open_file[i] && open_path[i] == path) return open_file[i];
    }
    i = open_next++ % OPEN_FILES;
    if (open_file[i]) fclose(open_file[i]);
    open_file[i] = fopen(path, "rb");
    /* Unbuffered: a read goes straight into the game's buffer in one call. Buffered, newlib (a 3DS) read a file a
     * buffer (1 KB) at a time, each a call to the file service: 1.1 MB a second from the SD card. */
    if (open_file[i]) setvbuf(open_file[i], NULL, _IONBF, 0);
    open_path[i] = open_file[i] ? path : NULL;
    return open_file[i];
}

static void make_read(const Read *r)
{
    FILE *file = file_at(r->path);
    size_t got = 0;

    if (!file) port_fatal("cannot open %s", r->path);
    if (fseek(file, (long)r->offset, SEEK_SET) == 0) got = fread(r->address, 1, r->length, file);
    if (got != r->length) memset((uint8_t *)r->address + got, 0, r->length - got);
}

/* Counts for the log (every 600 retraces): the reads asked for and their bytes, the game thread's waits for reads due
 * and not yet made (strict reads), how often the clock moved on for a game waiting in a loop; the reader's time making
 * reads, in microseconds (its own count, read by the game's thread for the log). */
static uint32_t stat_reads, stat_bytes, stat_small, stat_waits, stat_wait_us, stat_loops, stat_frame;
static uint32_t reader_us, logged_reader_us;

#ifdef __3DS__
/* The map worker is the only producer. Give the reader one file operation
 * at a time, outside the game's command ring, simulated clock and cache.
 * Every queued game read goes first. */
enum { IDLE_FREE, IDLE_QUEUED, IDLE_RUNNING };
static int idle_state;
static void (*idle_step)(void);

int port_dvd_idle_busy(void)
{
    return __atomic_load_n(&idle_state, __ATOMIC_ACQUIRE) != IDLE_FREE;
}

int port_dvd_idle_step(void (*step)(void))
{
    if (port_3ds_bottom_stopping()) return 0;
    if (__atomic_load_n(&reader, __ATOMIC_ACQUIRE) <= 0) {
        /* SOAL_IO_THREAD=0: still do this on the map worker. */
        step();
        return 1;
    }
    idle_step = step;
    __atomic_store_n(&idle_state, IDLE_QUEUED, __ATOMIC_RELEASE);
    port_sys_io_wake();
    double limit = port_sys_seconds() + 5;
    while (port_dvd_idle_busy()) {
        if (port_3ds_bottom_stopping() || port_sys_seconds() >= limit) {
            int queued = IDLE_QUEUED;
            /* If already running, the reader keeps its static buffer until
             * it publishes IDLE_FREE. No more requests can use it meanwhile. */
            __atomic_compare_exchange_n(&idle_state, &queued, IDLE_FREE, 0,
                                        __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
            return 0;
        }
        port_sys_pause();
    }
    return 1;
}

static int read_idle_step(void)
{
    int queued = IDLE_QUEUED;
    if (!__atomic_compare_exchange_n(&idle_state, &queued, IDLE_RUNNING, 0,
                                     __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return 0;
    idle_step();
    __atomic_store_n(&idle_state, IDLE_FREE, __ATOMIC_RELEASE);
    return 1;
}
#endif

static void reader_main(void)
{
    uint32_t made = 0;

    for (;;) {
        double start;
        while (made == __atomic_load_n(&reads_queued, __ATOMIC_ACQUIRE)) {
#ifdef __3DS__
            if (read_idle_step()) continue;
#endif
            port_sys_io_sleep();
        }
        start = port_sys_seconds();
        make_read(&reads[made % 64]);
        reads[made % 64].made_us = (uint32_t)((port_sys_seconds() - start) * 1e6);
        __atomic_store_n(&reader_us, reader_us + reads[made % 64].made_us, __ATOMIC_RELAXED);
        __atomic_store_n(&reads_made, ++made, __ATOMIC_RELEASE);
    }
}

int port_interrupts_state(void); /* os.c */

static int read_made(uint32_t number)
{
    return (int32_t)(__atomic_load_n(&reads_made, __ATOMIC_ACQUIRE) - number) > 0;
}

/* Until every read asked for is made (a command cancelled: its buffer is the game's again). */
static void settle_reads(void)
{
    while (reads_queued && !read_made(reads_queued - 1)) port_sys_pause();
}

static uint64_t waited;          /* time spent in loops waiting for a read (thousandths of a retrace) */
static uint32_t poll_frame;
static unsigned polls;

static uint64_t now_millis(void) { return (uint64_t)port_frame * 1000 + waited; }

static const char *disc_root(void)
{
    return port_setting("SOAL_DISC", "build/disc-extract/files");
}

static int is_sct_path(const char *path)
{
    const char *extension = strrchr(path, '.');
    return extension && tolower((unsigned char)extension[1]) == 's' &&
           tolower((unsigned char)extension[2]) == 'c' &&
           tolower((unsigned char)extension[3]) == 't' && extension[4] == '\0';
}

/* Join `path` to the current directory and resolve "." and "..". */
static void normalize(const char *path, char *out, size_t size)
{
    char joined[512], *parts[64], *at;
    int count = 0, i;

    if (path[0] == '/') snprintf(joined, sizeof joined, "%s", path);
    else snprintf(joined, sizeof joined, "%s/%s", current, path);
    for (at = joined; *at;) {
        char *token = at;
        while (*at && *at != '/') at++;
        if (*at) *at++ = '\0';
        if (*token == '\0' || strcmp(token, ".") == 0) continue;
        if (strcmp(token, "..") == 0) {
            if (count) count--;
            continue;
        }
        if (count < 64) parts[count++] = token;
    }
    out[0] = '\0';
    for (i = 0; i < count; i++) {
        if (i) strncat(out, "/", size - strlen(out) - 1);
        strncat(out, parts[i], size - strlen(out) - 1);
    }
}

/* Names on the disc compare without case. */
static int same_name(const char *a, const char *b)
{
    while (*a && tolower((unsigned char)*a) == tolower((unsigned char)*b)) a++, b++;
    return *a == *b;
}

/* SOAL_SCT_DIR/aliases.txt: lines "NEW EXISTING", disc paths; NEW is read as EXISTING (a new scene's map
 * is an existing scene's, under the name the game builds from the scene's). '#' starts a comment. */
static char alias_new[64][64], alias_old[64][64];
static int alias_count = -1;

static void load_aliases(const char *root)
{
    char path[512], line[256];
    FILE *file;

    alias_count = 0;
    snprintf(path, sizeof path, "%s/aliases.txt", root);
    file = fopen(path, "r");
    if (!file) return;
    while (fgets(line, sizeof line, file) && alias_count < 64) {
        char *hash = strchr(line, '#');
        if (hash) *hash = 0;
        if (sscanf(line, "%63s %63s", alias_new[alias_count], alias_old[alias_count]) == 2) alias_count++;
    }
    fclose(file);
    port_log("DVD: %d aliases from %s", alias_count, path);
}

/* SOAL_DVD_OPEN_TEST=1 (a measuring aid): at the first lookup, the time to open some files of folders small and large
 * (twice each), then to read 32 bytes and close them, in the log. */
static void open_test(void)
{
    static const char *const names[] = {"title/title0.mld", "title/warning.mld", "player.mld", "FontData.US",
                                        "field/HRSBin.bin", "field/a123d.mld", "field/wmaparea.BIN", "field/a299a03.mld",
                                        "sound/m04_l.dsp", "sound/tone.samp"};
    char path[512], bytes[32];
    unsigned i, round;

    for (round = 0; round < 2; round++) {
        for (i = 0; i < sizeof names / sizeof *names; i++) {
            double start = port_sys_seconds(), opened;
            FILE *file;
            snprintf(path, sizeof path, "%s/%s", disc_root(), names[i]);
            file = fopen(path, "rb");
            opened = port_sys_seconds();
            if (file) {
                setvbuf(file, NULL, _IONBF, 0);
                if (fread(bytes, 1, sizeof bytes, file) != sizeof bytes) port_log("DVD open test: short read");
                fclose(file);
            }
            port_log("DVD open test %u: %s: open %.1f ms, read and close %.1f ms%s", round, names[i],
                     (opened - start) * 1e3, (port_sys_seconds() - opened) * 1e3, file ? "" : " (not found)");
        }
    }
}

static int entry_new(const char *guest);

static int entry_for(const char *path)
{
    char guest[256];
    int i;
    static int tested;

    if (!tested++ && port_setting_number("SOAL_DVD_OPEN_TEST", 0)) open_test();
    normalize(path, guest, sizeof guest);
    for (i = 0; i < entry_count; i++) {
        if (same_name(entries[i].guest, guest)) return i;
    }
    port_time_push(PORT_TIME_FILES);
    i = entry_new(guest);
    port_time_pop();
    return i;
}

/* A file met for the first time: looked up on the host. */
static int entry_new(const char *guest)
{
    char host[512];
    uint32_t bytes;
    int i, directory;
    const char *sct_root, *target;

    sct_root = port_setting("SOAL_SCT_DIR", NULL);
    target = guest;
    if (sct_root) {
        if (alias_count < 0) load_aliases(sct_root);
        for (i = 0; i < alias_count; i++) {
            if (same_name(alias_new[i], guest)) {
                target = alias_old[i];
                port_log("DVD: alias: %s is %s", guest, target);
                break;
            }
        }
    }
    /* the project's files (SOAL_SCT_DIR): scripts, and maps with moved objects */
    if (sct_root && port_sys_find_file(sct_root, target, host, sizeof host, &bytes, &directory) && !directory) {
        port_log("DVD: %s override: %s (%u bytes)", is_sct_path(target) ? "SCT" : "project", target, bytes);
    } else if (!port_sys_find_file(disc_root(), target, host, sizeof host, &bytes, &directory)) {
        port_log("DVD: no such file: %s", guest);
        return -1;
    }
    if (entry_count == entry_capacity) {
        entry_capacity = entry_capacity ? entry_capacity * 2 : 256;
        entries = realloc(entries, (size_t)entry_capacity * sizeof *entries);
        if (!entries) port_fatal("out of memory");
    }
    snprintf(entries[entry_count].guest, sizeof entries->guest, "%s", guest);
    snprintf(entries[entry_count].host, sizeof entries->host, "%s", host);
    entries[entry_count].path = strdup(host);
    if (!entries[entry_count].path) port_fatal("out of memory");
    entries[entry_count].size = bytes;
    entries[entry_count].directory = directory;
    if (port_trace("dvd")) port_log("DVD: frame %u: %s (%u bytes)", port_frame, guest, bytes);
    return entry_count++;
}

/* SOAL_DVD_STRICT (default 1): where a thread makes the reads, a read due by the drive's time (SOAL_DVD_RATE) that
 * the thread has not made yet is waited for, so that the game sees it end at the same retrace from one run to the
 * next (else a slower run, whose retraces take longer, met its reads sooner, and the attract demo's scenes came at
 * other retraces). The wait is the game thread's io-wait. */
static int strict_reads(void)
{
    static int strict = -1;
    if (strict < 0) strict = port_setting_number("SOAL_DVD_STRICT", 1) != 0;
    return strict;
}

static void log_reads(void)
{
    uint32_t made_us = __atomic_load_n(&reader_us, __ATOMIC_RELAXED) - logged_reader_us;

    if (stat_reads) {
        port_log("DVD, retraces %u-%u: %u reads (%u KB, %u of them under 4 KB), made in %u ms (%.2f MB a second); "
                 "the game waited for %u of them, %u ms; the clock moved on for a waiting game %u times",
                 stat_frame, port_frame, stat_reads, stat_bytes >> 10, stat_small, made_us / 1000,
                 made_us ? stat_bytes / (double)made_us : 0.0, stat_waits, stat_wait_us / 1000, stat_loops);
    }
    logged_reader_us += made_us;
    stat_reads = stat_bytes = stat_small = stat_waits = stat_wait_us = stat_loops = 0;
    stat_frame = port_frame;
}

/* SOAL_DVD_LOG=1 (a measuring aid): each read in the log when it ends (where a thread makes them, with its time). */
static int log_each_read(void)
{
    static int on = -1;
    if (on < 0) on = port_setting_number("SOAL_DVD_LOG", 0) != 0;
    return on;
}

void port_dvd_pump(void)
{
    void *done[64];
    int count = 0, kept = 0, i;

    if (port_frame / 600 != stat_frame / 600) log_reads();
    if (pending_count && port_frame == poll_frame && ++polls >= 256) { /* waiting in a loop */
        uint64_t first = pending_end[0];
        for (i = 1; i < pending_count; i++) first = pending_end[i] < first ? pending_end[i] : first;
        if (first > now_millis()) waited += first - now_millis(), stat_loops++;
        polls = 0;
    } else if (port_frame != poll_frame) {
        poll_frame = port_frame, polls = 0;
    }
    /* Reads due and not yet made are waited for here, before the list is walked: the sound goes on meanwhile
     * (port_sound_keep delivers the sound's interrupts, whose handlers may ask for reads and pump again). The wait in
     * the walk below is then only for a read a handler's pump left behind. */
    for (i = 0; i < pending_count; i++) {
        if (pending_end[i] <= now_millis() && !read_made(pending_read[i]) && strict_reads()) {
            uint32_t number = pending_read[i];
            double start = port_sys_seconds(), waited_ms;
            int state = port_interrupts_state();
            port_time_push(PORT_TIME_IO_WAIT);
            while (!read_made(number)) {
                port_sound_keep();
                if (!read_made(number)) port_sys_sound_mixed_wait(1000000);
            }
            port_time_pop();
            waited_ms = (port_sys_seconds() - start) * 1e3;
            stat_waits++, stat_wait_us += (uint32_t)(waited_ms * 1e3);
            if (waited_ms > 50.0) {
                static const char *const states[3] = {"disabled", "enabled", "enabled, one being delivered"};
                port_log("DVD: the game waited %.0f ms for a read at retrace %u, its interrupts %s", waited_ms,
                         port_frame, states[state]);
            }
        }
    }
    for (i = 0; i < pending_count; i++) {
        if (pending_end[i] <= now_millis() && !read_made(pending_read[i]) && strict_reads()) {
            double start = port_sys_seconds();
            port_time_push(PORT_TIME_IO_WAIT);
            while (!read_made(pending_read[i])) port_sys_pause();
            port_time_pop();
            stat_waits++, stat_wait_us += (uint32_t)((port_sys_seconds() - start) * 1e6);
        }
        if (pending_end[i] <= now_millis() && read_made(pending_read[i])) {
            if (log_each_read()) {
                const Read *r = &reads[pending_read[i] % 64];
                size_t n = strlen(r->path);
                port_log("DVD read at retrace %u: ...%s at %u, %u bytes, made in %.1f ms", port_frame,
                         r->path + (n > 32 ? n - 32 : 0), r->offset, r->length, r->made_us / 1000.0);
            }
            done[count++] = pending[i];
        } else {
            pending[kept] = pending[i];
            pending_read[kept] = pending_read[i];
            pending_end[kept++] = pending_end[i];
        }
    }
    pending_count = kept;
    for (i = 0; i < count; i++) {
        uint8_t *info = done[i];
        DVDCallback callback = (DVDCallback)be32(info + FI_CALLBACK);
        uint32_t length = be32(info + CB_LENGTH);
        put_be32(info + CB_STATE, STATE_END);
        put_be32(info + CB_TRANSFERRED, length);
        if (callback) callback((int32_t)length, info);
    }
}

void DVDInit(void) {}
int32_t DVDGetDriveStatus(void) { port_dvd_pump(); return pending_count ? STATE_BUSY : STATE_END; }
int DVDCheckDisk(void) { return 1; }
int32_t DVDConvertPathToEntrynum(const char *path) { return entry_for(path); }

int DVDChangeDir(const char *path)
{
    int entry = entry_for(path);
    if (entry < 0 || !entries[entry].directory) return 0;
    snprintf(current, sizeof current, "%s", entries[entry].guest);
    return 1;
}

int DVDFastOpen(int32_t entry, void *file_info)
{
    uint8_t *info = file_info;
    if (entry < 0 || entry >= entry_count || entries[entry].directory) return 0;
    memset(info, 0, 0x3C);
    put_be32(info + FI_START, (uint32_t)entry); /* the port keeps the entry number where the disc offset was */
    put_be32(info + FI_LENGTH, entries[entry].size);
    return 1;
}

int DVDOpen(const char *path, void *file_info)
{
    return DVDFastOpen(entry_for(path), file_info);
}

int DVDClose(void *file_info)
{
    (void)file_info;
    return 1;
}

int DVDReadAsyncPrio(void *file_info, void *address, int32_t length, int32_t offset, DVDCallback callback,
                     int32_t priority)
{
    uint8_t *info = file_info;
    uint32_t entry = be32(info + FI_START);
    Read *r;

    (void)priority;
    if (entry >= (uint32_t)entry_count) port_fatal("DVDReadAsyncPrio: file info %p was not opened", file_info);
    if (pending_count == 64) port_dvd_pump();
    if (pending_count == 64 && reader > 0) {
        settle_reads();
        port_dvd_pump();
    }
    if (pending_count == 64) port_fatal("DVD: 64 reads waiting for the drive");
    if (reader < 0) __atomic_store_n(&reader, port_sys_io_thread(reader_main), __ATOMIC_RELEASE);
    r = &reads[reads_queued % 64]; /* free: fewer than 64 commands wait, each for one read */
    r->path = entries[entry].path;
    r->address = address;
    r->length = (uint32_t)length;
    r->offset = (uint32_t)offset;
    if (reader > 0) {
        __atomic_store_n(&reads_queued, reads_queued + 1, __ATOMIC_RELEASE);
        port_sys_io_wake();
    } else {
        make_read(r);
        reads_queued++;
        reads_made = reads_queued;
    }
    pending_read[pending_count] = reads_queued - 1;
    stat_reads++, stat_bytes += (uint32_t)length, stat_small += length < 4096;
    put_be32(info + CB_COMMAND, 1);
    put_be32(info + CB_STATE, STATE_BUSY);
    put_be32(info + CB_OFFSET, (uint32_t)offset);
    put_be32(info + CB_LENGTH, (uint32_t)length);
    put_be32(info + CB_ADDR, (uint32_t)address);
    put_be32(info + CB_TRANSFERRED, 0);
    put_be32(info + FI_CALLBACK, (uint32_t)callback);
    if (rate < 0) {
        rate = port_setting_number("SOAL_DVD_RATE", 2500000);
        if (rate > 0) port_log("DVD: reads take their time at %ld bytes a second (SOAL_DVD_RATE)", rate);
    }
    {
        /* a retrace is 1001/60000 s: bytes * 60000 / (rate * 1001) retraces */
        uint64_t start = drive_free > now_millis() ? drive_free : now_millis();
        uint64_t duration = rate > 0 ? (uint64_t)length * 60000000ull / ((uint64_t)rate * 1001) : 0;
        drive_free = start + duration;
        pending_end[pending_count] = drive_free;
    }
    pending[pending_count++] = info;
    return 1;
}

int32_t DVDGetCommandBlockStatus(const void *block)
{
    port_dvd_pump();
    return (int32_t)be32((const uint8_t *)block + CB_STATE);
}

int32_t DVDGetTransferredSize(void *file_info)
{
    port_dvd_pump();
    return (int32_t)be32((uint8_t *)file_info + CB_TRANSFERRED);
}

int32_t DVDCancel(void *block)
{
    (void)block;
    settle_reads();
    port_dvd_pump();
    return 0;
}

int DVDCancelAsync(void *block, void (*callback)(int32_t result, void *block))
{
    settle_reads();
    port_dvd_pump();
    if (callback) callback(0, block);
    return 1;
}
