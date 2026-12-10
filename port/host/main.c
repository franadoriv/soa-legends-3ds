/* PC entry point: builds the console's memory, loads the user's DOL into it and starts the game.
 *
 * Settings come from the environment (docs/port.md):
 *   SOAL_DOL        the executable from the user's disc (default orig/GEAE8P/sys/main.dol)
 *   SOAL_DISC       the extracted disc files (default build/disc-extract/files)
 *   SOAL_FRAMES     stop after this many frames (default: run until the game ends)
 *   SOAL_STUBS      1 logs every call of a function that has no PC code, 2 stops at the first
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"

uint32_t port_arena_lo, port_arena_hi;

const char *port_setting(const char *name, const char *fallback)
{
    const char *value = getenv(name);
    return value && *value ? value : fallback;
}

long port_setting_number(const char *name, long fallback)
{
    const char *value = getenv(name);
    return value && *value ? strtol(value, NULL, 0) : fallback;
}

/* SOAL_TRACE is a list of topics ("dvd,gx"); a host file asks whether its topic is on. */
int port_trace(const char *topic)
{
    /* Asked for every vertex: the answers are kept by the topic's address (the callers pass literals),
     * in a table indexed by that address. */
    static const char *list, *topics[64];
    static int read, answers[64];
    const char *found;
    size_t length;
    unsigned slot = ((uintptr_t)topic >> 2 ^ (uintptr_t)topic >> 8) & 63;
    int on = 0;

    if (!read) { /* look the setting up once */
        list = getenv("SOAL_TRACE");
        read = 1;
    }
    if (!list) return 0;
    if (topics[slot] == topic) return answers[slot];
    length = strlen(topic);
    for (found = strstr(list, topic); found; found = strstr(found + 1, topic)) {
        if ((found == list || found[-1] == ',') && (found[length] == '\0' || found[length] == ',')) {
            on = 1;
            break;
        }
    }
    topics[slot] = topic, answers[slot] = on;
    return on;
}

void port_log(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    fputs("[port] ", stderr);
    vfprintf(stderr, format, arguments);
    fputc('\n', stderr);
    va_end(arguments);
}

void port_fatal(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    fputs("[port] FATAL: ", stderr);
    vfprintf(stderr, format, arguments);
    fputc('\n', stderr);
    va_end(arguments);
    port_sys_backtrace();
    exit(2);
}

/* Functions of the original program that have no PC code yet (build/port/gen/stubs.c). */
int port_stub(const char *name)
{
    static const char *seen[4096];
    static int seen_count, mode = -1;
    int i;

    if (mode < 0) mode = (int)port_setting_number("SOAL_STUBS", 0);
    for (i = 0; i < seen_count; i++) {
        if (seen[i] == name) break;
    }
    if (i == seen_count) {
        if (seen_count < 4096) seen[seen_count++] = name;
        port_log("stub: %s", name);
    } else if (mode >= 1) {
        port_log("stub: %s", name);
    }
    if (mode >= 2) port_fatal("stopped at stub %s (SOAL_STUBS=2)", name);
    return 0;
}

#define DISC_FST_MAX 0x20D1Au /* this release's FST, 134,426 bytes */

/* The first 32 bytes of the disc (game code, maker, disc and version numbers, the audio streaming
 * settings, the disc's magic word), which the console's boot code copies to the start of RAM. The
 * memory card library takes the game code and the maker from there for the files it creates, and the
 * game looks for its saves by them. From the extracted disc (sys/boot.bin beside the files, or beside
 * the DOL); without it, the six characters every copy of this release has, and zeros. Returns the
 * FST's largest size (boot.bin at 0x42C): the console's loader puts the FST at the end of RAM and the
 * arena ends where it starts. */
static uint32_t load_disc_header(const char *dol_path)
{
    char path[1024];
    const char *slash = strrchr(dol_path, '/');
    uint8_t fst[4];
    FILE *file;

    snprintf(path, sizeof path, "%s/../sys/boot.bin", port_setting("SOAL_DISC", "build/disc-extract/files"));
    file = fopen(path, "rb");
    if (!file && slash) {
        snprintf(path, sizeof path, "%.*s/boot.bin", (int)(slash - dol_path), dol_path);
        file = fopen(path, "rb");
    }
    if (file && fread(GUEST_PTR(0x80000000), 1, 0x20, file) == 0x20) {
        uint32_t size = DISC_FST_MAX;
        if (fseek(file, 0x42C, SEEK_SET) == 0 && fread(fst, 1, 4, file) == 4) size = be32(fst);
        fclose(file);
        return size;
    }
    if (file) fclose(file);
    memset(GUEST_PTR(0x80000000), 0, 0x20);
    memcpy(GUEST_PTR(0x80000000), "GEAE8P", 6);
    put_be32(GUEST_PTR(0x8000001C), 0xC2339F3D);
    port_log("no disc header (%s): using the game code alone", path);
    return DISC_FST_MAX;
}

static void load_dol(const char *path)
{
    FILE *file = fopen(path, "rb");
    uint8_t header[0x100];
    uint32_t end = 0, fst_max;
    int i;

    if (!file) port_fatal("cannot open %s (set SOAL_DOL to the main.dol of your own disc)", path);
    if (fread(header, 1, sizeof header, file) != sizeof header) port_fatal("%s: short header", path);
    for (i = 0; i < 18; i++) { /* 7 text sections, then 11 data sections */
        uint32_t offset = be32(header + i * 4), address = be32(header + 0x48 + i * 4);
        uint32_t size = be32(header + 0x90 + i * 4);
        if (size == 0) continue;
        if (address < 0x80000000u || address + size > 0x80000000u + GUEST_RAM_SIZE)
            port_fatal("%s: section %d outside RAM", path, i);
        if (fseek(file, offset, SEEK_SET) != 0 || fread(GUEST_PTR(address), 1, size, file) != size)
            port_fatal("%s: cannot read section %d", path, i);
        if (address + size > end) end = address + size;
    }
    fclose(file);
    {
        uint32_t bss = be32(header + 0xD8), bss_size = be32(header + 0xDC);
        if (bss + bss_size > end) end = bss + bss_size;
    }
    /* What the boot code leaves in low memory, and the arena: after the program and its stack, up to
     * where the console's loader puts the FST (its largest size below the end of RAM, 32-byte aligned).
     * The game's general heap runs to the arena's end: the port first ended it a megabyte below RAM's
     * end, which gave the game ~870 KB less than the console does. Nothing of the port's lives there. */
    fst_max = load_disc_header(path);
    if (fst_max == 0 || fst_max > 0x100000) fst_max = DISC_FST_MAX;
    put_be32(GUEST_PTR(0x80000028), GUEST_RAM_SIZE); /* physical memory size */
    put_be32(GUEST_PTR(0x800000F0), GUEST_RAM_SIZE); /* simulated memory size */
    put_be32(GUEST_PTR(0x800000F8), 162000000);       /* bus clock */
    put_be32(GUEST_PTR(0x800000FC), 486000000);       /* core clock */
    port_arena_lo = GUEST_ADDR((end + 0x10000 + 0x1F) & ~0x1Fu);
    port_arena_hi = (GUEST_RAM_BASE + GUEST_RAM_SIZE - fst_max) & ~0x1Fu;
#ifdef PORT_LOW_MEMORY
    for (i = 0; i < (int)port_pointer_slot_count; i++) {
        uint8_t *word = GUEST_PTR(port_pointer_slots[i]);
        uint32_t value = be32(word);
        if (value >= 0x80000000u) put_be32(word, GUEST_ADDR(value));
    }
#endif
    for (i = 0; i < (int)port_function_slot_count; i++) {
        put_be32(GUEST_PTR(port_function_slots[i].address), (uint32_t)port_function_slots[i].function);
    }
    port_log("loaded %s: image ends at %08X, arena %08X-%08X, %u function words patched", path, end,
             port_arena_lo, port_arena_hi, port_function_slot_count);
}

int main(void)
{
    port_sys_catch_faults();
    setvbuf(stdout, NULL, _IOLBF, BUFSIZ); /* a size of 0 is an error to Microsoft's C library */
    port_sys_map_memory(); /* before anything else can take those addresses */
    load_dol(port_setting("SOAL_DOL", "orig/GEAE8P/sys/main.dol"));
    port_os_start();
    game_main();
    port_log("the game returned from main");
    return 0;
}
