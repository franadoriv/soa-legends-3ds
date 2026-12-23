/* Video interface: the frame clock. Host code.
 *
 * A retrace is the port's frame boundary: time advances, finished disc reads report, the game's
 * retrace callbacks run and SOAL_FRAMES is checked. */
#include <stdlib.h>

#include "port_host.h"
#include "bottom_map.h"
#include "naval_battle.h"

void port_time_frame(void);
void port_dvd_pump(void);

typedef void (*RetraceCallback)(uint32_t count);

uint32_t port_frame; /* retraces so far, for diagnostics */
static uint32_t retrace_count;
static RetraceCallback pre_callback, post_callback;
static uint32_t next_frame_buffer;
static long frame_limit = -1;
static unsigned polls;

/* SOAL_POKE is a list of "retrace:ADDRESS=VALUE" separated by commas, the address and the value in
 * hexadecimal: a 32-bit word written into the console's memory when that retrace comes. A debugging
 * tool. The save test asks the game for its save screen with it, by setting the two words that the
 * script command for a save point sets (field/map_save_menu_and_ship_enemy.c, fn_80123E9C): no save point is near a new
 * game's start. */
static void poke(void)
{
    const char *at = port_setting("SOAL_POKE", "");

    while (*at) {
        char *end;
        unsigned long when = strtoul(at, &end, 10), address, value;
        uint8_t *target;
        if (*end != ':') break; /* malformed: ignore the rest */
        address = strtoul(end + 1, &end, 16);
        if (*end != '=') break;
        value = strtoul(end + 1, &end, 16);
        if (when == retrace_count) {
            target = port_ram((uint32_t)address, 4);
            if (target) put_be32(target, (uint32_t)value);
            port_log("retrace %u: %08lX = %08lX (SOAL_POKE)%s", retrace_count, address, value,
                     target ? "" : ": not an address in RAM");
        }
        at = *end == ',' ? end + 1 : end;
        if (at == end && *at) break;
    }
}

static void retrace(void)
{
    if (frame_limit < 0) frame_limit = port_setting_number("SOAL_FRAMES", 0);
    retrace_count++;
    port_frame = retrace_count;
    polls = 0;
    poke();
    port_debug_frame();
    port_naval_frame();
    port_bottom_frame();
    port_time_frame();
    port_dvd_pump();
    port_sound_frame();
    port_video_frame();
    port_deliver();
    if (pre_callback) pre_callback(retrace_count);
    if (post_callback) post_callback(retrace_count);
    if (frame_limit > 0 && retrace_count >= (uint32_t)frame_limit) {
        port_log("stopping after %u frames (SOAL_FRAMES)", retrace_count);
#ifdef __3DS__
        port_3ds_bottom_stop();
#endif
        exit(0);
    }
}

void VIInit(void) {}
uint32_t VIGetTvFormat(void) { return 0; } /* NTSC */
void VIConfigure(const void *render_mode) { (void)render_mode; }
void VIFlush(void) {}
void VISetBlack(int black) { (void)black; }
void VISetNextFrameBuffer(void *buffer) { next_frame_buffer = (uint32_t)buffer; }
void *VIGetNextFrameBuffer(void) { return (void *)next_frame_buffer; }
uint32_t VIGetNextField(void) { return retrace_count & 1; }
void VIWaitForRetrace(void) { retrace(); }

/* The game reads the count at the start of a frame and, after drawing, spins until it has changed
 * (src/game/system/main.c, fn_801DC420). On the console the retrace interrupt ends that loop; here the second
 * read since the last retrace does, which is the same order of events: one retrace during the frame,
 * then the one VIWaitForRetrace waits for. */
uint32_t VIGetRetraceCount(void)
{
    if (++polls > 1) retrace();
    return retrace_count;
}

RetraceCallback VISetPreRetraceCallback(RetraceCallback callback)
{
    RetraceCallback old = pre_callback;
    pre_callback = callback;
    return old;
}

RetraceCallback VISetPostRetraceCallback(RetraceCallback callback)
{
    RetraceCallback old = post_callback;
    post_callback = callback;
    return old;
}
