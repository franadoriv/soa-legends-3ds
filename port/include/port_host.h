/* Host side of the PC port: code compiled normally, outside the big-endian world (docs/port.md).
 * Game memory is big-endian, so host code reads and writes it only through the helpers below. */
#ifndef PORT_HOST_H
#define PORT_HOST_H

#include <stddef.h>
#include <stdint.h>

#define GUEST_RAM_SIZE 0x01800000u /* 24 MB, the retail console */
#define GUEST_HW_SIZE 0x00010000u
#ifdef PORT_LOW_MEMORY
/* For systems that cannot map 0x80000000 (a 3DS): the RAM at 0x08000000, the hardware area at 0x0C000000,
 * no uncached mirror. A console address maps there by its low 27 bits; the build gives the DOL's symbols
 * those addresses, the loader moves the addresses the DOL's data holds (port_pointer_slots), and the SDK's
 * conversions between cached, uncached and physical addresses follow (port/include/sdk/dolphin/os.h). */
#define GUEST_RAM_BASE 0x08000000u
#define GUEST_UNCACHED_BASE GUEST_RAM_BASE
#define GUEST_HW_BASE 0x0C000000u
#define GUEST_ADDR(a) (((uint32_t)(a) & 0x07FFFFFFu) | 0x08000000u)
extern const uint32_t port_pointer_slots[];
extern const unsigned port_pointer_slot_count;
#else
#define GUEST_RAM_BASE 0x80000000u
#define GUEST_UNCACHED_BASE 0xC0000000u
#define GUEST_HW_BASE 0xCC000000u
#define GUEST_ADDR(a) ((uint32_t)(a))
#endif
/* A console address (RAM, its mirror, the hardware area) as a pointer of this program. */
#define GUEST_PTR(a) ((void *)(uintptr_t)GUEST_ADDR(a))

typedef struct PortFunctionSlot {
    uint32_t address;       /* a word of the DOL image that holds a function's address */
    void (*function)(void); /* the PC function that replaces it */
} PortFunctionSlot;
extern const PortFunctionSlot port_function_slots[];
extern const unsigned port_function_slot_count;

/* Big-endian values in the console's memory, at any address: one load or store and a byte swap. */
static inline uint16_t be16(const void *p)
{
    uint16_t v;
    __builtin_memcpy(&v, p, 2);
    return __builtin_bswap16(v);
}
static inline uint32_t be32(const void *p)
{
    uint32_t v;
    __builtin_memcpy(&v, p, 4);
    return __builtin_bswap32(v);
}
static inline void put_be16(void *p, uint16_t v)
{
    v = __builtin_bswap16(v);
    __builtin_memcpy(p, &v, 2);
}
static inline void put_be32(void *p, uint32_t v)
{
    v = __builtin_bswap32(v);
    __builtin_memcpy(p, &v, 4);
}

/* Console memory by a cached, uncached or physical address; NULL when outside RAM. */
static inline uint8_t *port_ram(uint32_t address, uint32_t size)
{
#ifdef PORT_LOW_MEMORY
    address &= 0x07FFFFFF; /* the console's forms of the address and this program's */
#else
    address &= 0x3FFFFFFF;
#endif
    if (address >= GUEST_RAM_SIZE || size > GUEST_RAM_SIZE - address) return 0;
    return (uint8_t *)(uintptr_t)(GUEST_RAM_BASE + address);
}

/* main.c */
extern uint32_t port_arena_lo, port_arena_hi;
const char *port_setting(const char *name, const char *fallback);
long port_setting_number(const char *name, long fallback);
int port_trace(const char *topic);
void port_log(const char *format, ...) __attribute__((format(printf, 1, 2)));
void port_fatal(const char *format, ...) __attribute__((format(printf, 1, 2), noreturn));
int port_stub(const char *name);

/* Time by kind of work, measured on a 3DS only (port/3ds/sys_3ds.c, read by its
 * remote.py status): the work between a push and its pop is charged to the kind pushed, the rest to the
 * game. Each thread has its own; on the drawing thread (gfx_fifo.c) "game" is the parsing and "pace" the
 * time it has nothing to do. The draws and their state come in two kinds: those the game sent to the
 * pipe and those of display lists it called (gfx.in_list). Nothing anywhere else. The kinds:
 * port_time.h. */
#include "port_time.h"
#ifdef __3DS__
void port_time_push(int kind);
void port_time_pop(void);
#else
#define port_time_push(kind) ((void)0)
#define port_time_pop() ((void)0)
#endif

/* Counts of the drawing thread's events, kept on a 3DS only (sys_3ds.c) and given by remote.py status for
 * each frame the PICA drew since the last status; the remote server reads them from its own thread, a close
 * reading. GPU_US is citro3d's GPU time from FrameEnd to queue completion, the whole frame when splitting
 * is off. CMDBUF is the command buffer's use at the frame's end in thousandths. They share one cache line
 * (32 bytes on the 3DS), which no other thread writes: a line two cores write goes back and forth between
 * them at every write. */
enum { PORT_COUNT_STATES, PORT_COUNT_DRAWS, PORT_COUNT_VERTICES, PORT_COUNT_GPU_US, PORT_COUNT_CMDBUF,
       PORT_COUNT_COMMANDS, PORT_COUNT_SPLITS, PORT_COUNT_KINDS };
#ifdef __3DS__
extern uint32_t port_counts[8];
#define port_count(kind, n) ((void)(port_counts[kind] += (uint32_t)(n)))
#else
#define port_count(kind, n) ((void)0)
#endif

/* The graphics pipe's quick way in (gfx_fifo.c, becc_rt.c): where its next byte goes, how many fit there,
 * and whether its typed way may stay open; and the game thread's counts for remote.py status, the bytes that
 * went through the byte pipe, the commands that went the typed way and the register writes dropped because
 * they changed nothing (gfx_fifo.c, SOAL_GX_SAME). Written at nearly every store to the
 * pipe, by the game's thread only: a cache line of its own, as the counts above. The counts are here, in the
 * line the pipe writes anyway: kept in lines of their own, the game's thread took about 2 ms a retrace more
 * than without them (attract demo, 2026-12-04). */
typedef struct PortWgQuick {
    uint8_t *at;
    uint32_t room;
    uint8_t typed;
    uint32_t pipe_bytes, typed_commands, dropped;
} __attribute__((aligned(32))) PortWgQuick;
extern PortWgQuick port_wg_quick;

/* A draw that host code writes whole, as the game would write it to the pipe (gfx_fifo.c; ninja_fast.c):
 * port_gx_draw_open writes the opcode and the count and gives where the `bytes` of vertices go; then
 * port_gx_draw_close hands the draw over. Nothing else may be written to the pipe in between. */
uint8_t *port_gx_draw_open(unsigned opcode, unsigned count, uint32_t bytes);
void port_gx_draw_close(void);
/* For a draw that reads one attribute by index, through a 16-bit index `at` bytes into each vertex, `bytes`
 * from array `array` at `base` with `stride` (as the registers were last written): where the caller may
 * put what the vertices read, in their order, instead of having it collected; NULL when it may not (the
 * draw does not go straight to the drawing thread, or the registers say otherwise). */
uint8_t *port_gx_draw_references(unsigned at, unsigned array, unsigned bytes, uint32_t base, uint32_t stride);
/* Instead of port_gx_draw_close, when the draw opened is not wanted after all and nothing was written to
 * the pipe since: nothing of it is handed over. */
void port_gx_draw_cancel(void);
/* Commands that host code writes whole, as the game would write them to the pipe. */
void port_gx_write(const uint8_t *bytes, uint32_t count);

/* sys_posix.c, sys_windows.c: what differs between systems */
void port_sys_map_memory(void);   /* the console's RAM, its mirror and the hardware area, at their addresses */
void port_sys_catch_faults(void); /* a fault is reported with the frame number and ends the program */
void port_sys_backtrace(void);    /* where the program is, to stderr */
double port_sys_seconds(void);    /* real time, from some fixed moment */
int port_sys_language(void);      /* the console's language as lang.c numbers them, -1 for any other */
/* Find a file of the disc under `root`, ignoring case; fills its host path, size and kind. */
int port_sys_find_file(const char *root, const char *path, char *host, size_t size, uint32_t *bytes, int *directory);
void port_sys_make_folder_for(const char *path); /* the folders a file's path names, if they are missing */
/* Another thread running `run`, on a core of its own where the system has one to give (gfx_fifo.c's
 * drawing thread); 0 where there is none. */
int port_sys_thread(void (*run)(void));
void port_sys_pause(void); /* a short wait, in a loop that waits for the other thread */
/* A thread for the sound processor's work (sound.c), on a core the system lends part of its time to (the
 * 3DS's second core); 0 where there is none. It sleeps in port_sys_sound_sleep until port_sys_sound_wake. */
int port_sys_sound_thread(void (*run)(void));
void port_sys_sound_sleep(void);
void port_sys_sound_wake(void);
/* The sound thread has mixed a list (sound.c); the game's thread, waiting for the next retrace's time (live_3ds.c),
 * waits for that too, at most `ns` nanoseconds, to deliver its interrupt meanwhile. */
void port_sys_sound_mixed(void);
void port_sys_sound_mixed_wait(uint64_t ns);
/* A thread for the disc's reads (dvd.c), which waits on the system's storage while the game goes on; 0
 * where there is none (the reads are then made in the call). It sleeps in port_sys_io_sleep until
 * port_sys_io_wake. */
int port_sys_io_thread(void (*run)(void));
void port_sys_io_sleep(void);
void port_sys_io_wake(void);
int port_sys_reader(void (*run)(void)); /* `run` once, on a thread that reads beside the game; 0 where there is none */

/* live.c, live_sdl.c, port/3ds/live_3ds.c: the port with a window, sound output and a controller */
typedef struct PortPad {
    uint16_t buttons;                    /* the bits of PADStatus.button */
    int8_t stick_x, stick_y, c_x, c_y;   /* about -100..100, up and right positive */
    int8_t look_x, look_y;               /* the C stick by degrees where c_x and c_y are all or nothing, else 0 */
    uint8_t trigger_left, trigger_right; /* 0..255 */
} PortPad;
int port_live_open(void);                /* 1 when the run is live (opens the window at the first call) */
void port_live_frame(const uint8_t *rgb); /* once per retrace: show 640x480 R G B bytes, wait for real time */
/* Asked before each of the game's frames, on a PC: 1 when the run is behind real time and catches up better without
 * drawing this one. */
int port_live_behind(void);
/* 1 while the port runs ahead of real time, drawing nothing and playing no sound: the boot before the
 * scene of SOAL_SCENE runs (debug.c). */
extern int port_fast;
void port_live_sound(const int16_t *frames, unsigned count); /* 32 kHz stereo frames, left then right */
/* How many audio blocks (160 frames, 5 ms) the speakers want now, `pending` being those due and not yet played;
 * -1 when the retraces keep the sound's time, as in a headless run (sound.c). */
int port_live_sound_blocks(unsigned pending);
void port_live_pad(PortPad *pad);        /* the controller now */
/* The stylus on the bottom screen (320x240, from its top left corner), as of the last retrace: *down is 1 while it
 * touches; *x and *y are where it touches, or last did. Always up without a bottom screen. */
void port_live_touch(int *down, int *x, int *y);
void port_live_rumble(int on);           /* the controller's motor */
void port_live_title(const char *note);  /* a note after the window's title, or none (NULL) */

/* vi.c */
extern uint32_t port_frame;

/* debug.c: optional aids, off unless a setting asks for them */
void port_debug_frame(void);             /* once per retrace */
/* debug.c: the random encounters' multipliers (SOAL_ENCOUNTERS_FIELD, SOAL_ENCOUNTERS_SKY, the menu), in
 * quarters: 0 (none) to PORT_ENCOUNTER_MOST (3.0x), 4 the game's own (1.0x). sky: the sky map (scene 99). */
#define PORT_ENCOUNTER_MOST 12
int port_encounter_quarters(int sky);
void port_encounter_set_quarters(int sky, int quarters);
const char *port_encounter_shown(int quarters); /* "0.75x" */

/* lang.c: the European disc's languages (SOAL_LANG) */
#define PORT_LANGUAGE_SYSTEM (-2)        /* a choice: the console's language */
int port_language(void);                 /* 0 English, 1 French, 2 Spanish, 3 German; -1 the American text */
int port_language_choice(void);          /* what SOAL_LANG asks: PORT_LANGUAGE_SYSTEM, -1 American, or 0 to 3 */
int port_language_resolve(int choice);   /* the language a choice gives with this pack and console */
int port_language_available(int language); /* the pack holds it */
int port_language_pack(void);            /* a pack of this program's format: 1, none: 0, another format: -1 */
const char *port_language_code(int choice);  /* SOAL_LANG's value for a choice: system, us, en, fr, es, de */
const char *port_language_shown(int choice); /* its name in the log */
int port_text_single_byte(void);         /* the text is one byte a letter (Windows-1252) */
const char *port_language_root(void);    /* the language pack's folder, or NULL */
const char *port_language_folder(void);  /* the language's own files in the pack, or NULL */
void port_language_text(void);           /* the program's own text in that language, once it is loaded */
const void *port_text(const void *text); /* a string of the program moved for its translation's length, or text */

/* os.c */
void port_os_start(void);
void port_post(void (*handler)(void)); /* queue an event the console would deliver by interrupt */
void port_post_first(void (*handler)(void)); /* the same, ahead of the events already waiting */
void port_deliver(void);               /* run the queued events, if interrupts are enabled */

/* audio.c, sound.c */
uint8_t *port_aram(uint32_t *size);    /* the audio RAM */
void port_sound_frame(void);           /* a video frame of time has passed */
void port_sound_keep(void);            /* the game's thread waits for something else: the speakers' clock goes on */
/* A command list is being mixed on the sound thread; port_sound_settle: 1 when it is done (its interrupt
 * is then first in the queue), waiting for that if asked; 0 when not yet. */
extern int port_sound_busy;
int port_sound_settle(int wait);
/* Set by the sound thread when it has mixed a list: its "done" interrupt and the next audio block are due. Places the
 * game's thread passes often (the start of a draw, of a display list called, of a Ninja model) deliver them then, if
 * the game has interrupts enabled (os.c), as the console's interrupts came during its drawing, and not only when the
 * game enables interrupts again or at the next retrace: a block waited for one of those, and the sound reached the
 * speakers in bursts with gaps between them. */
extern volatile int port_sound_ready;
void port_sound_deliver(void);
static inline void port_sound_poll(void)
{
    if (port_sound_ready) port_sound_deliver();
}
/* sound.c's count of the audio blocks (5 ms each): due by the clock, handed to the speakers, and, summed at
 * every retrace, those due and not yet handed over; the most of those at a retrace since the last look. */
enum { PORT_SOUND_DUE, PORT_SOUND_PLAYED, PORT_SOUND_BEHIND, PORT_SOUND_BEHIND_MOST, PORT_SOUND_COUNTS };
extern uint32_t port_sound_blocks[PORT_SOUND_COUNTS];

/* gfx_fifo.c */
void port_video_frame(void);           /* the same, for the video file */

/* The game's entry point (src/game/system/main.c, renamed by the build). */
void game_main(void);

#endif
