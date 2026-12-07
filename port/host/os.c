/* The SDK's OS services the game calls, for the PC. Host code: arguments arrive by value; anything
 * read or written in game memory goes through the big-endian helpers of port_host.h.
 * The heap (OSAlloc.c) and the arena (OSArena.c) are the SDK's own code, compiled for the port. */
#include <stdio.h>
#include <stdlib.h>

#include "port_host.h"

/* SDK globals in the DOL image. */
extern uint8_t __OSArenaLo[4], __OSArenaHi[4];

/* Time. The console counts bus clock / 4 ticks since 2000-01-01. The port's clock is virtual: it
 * advances by one video frame per retrace and by a little on every query, so a run repeats exactly
 * and a loop that waits for time to pass still ends. */
#define TICKS_PER_SECOND 40500000LL
#define TICKS_PER_FRAME (TICKS_PER_SECOND * 1001 / 60000)
static int64_t ticks = 847000000LL * TICKS_PER_SECOND; /* 2026-11-03 */
static int interrupts = 1;

void port_os_start(void)
{
    put_be32(__OSArenaLo, port_arena_lo);
    put_be32(__OSArenaHi, port_arena_hi);
}

/* Alarms: the game keeps one, periodic (system/main_play_time.c, a counter of seconds). An alarm that is due
 * fires at the next retrace. The OSAlarm record in game memory is only an identity here. */
#define ALARM_LIMIT 8
typedef void (*AlarmHandler)(void *alarm, void *context);
static struct { void *alarm; int64_t due, period; AlarmHandler handler; } alarms[ALARM_LIMIT];

void OSCreateAlarm(void *alarm) { (void)alarm; }

void OSCancelAlarm(void *alarm)
{
    int i;
    for (i = 0; i < ALARM_LIMIT; i++) {
        if (alarms[i].alarm == alarm) alarms[i].alarm = NULL;
    }
}

void OSSetPeriodicAlarm(void *alarm, int64_t start, int64_t period, AlarmHandler handler)
{
    int i;
    OSCancelAlarm(alarm);
    for (i = 0; i < ALARM_LIMIT; i++) {
        if (!alarms[i].alarm) {
            alarms[i].alarm = alarm, alarms[i].due = start, alarms[i].period = period, alarms[i].handler = handler;
            return;
        }
    }
    port_fatal("too many alarms");
}

void OSSetAlarm(void *alarm, int64_t delay, AlarmHandler handler)
{
    OSSetPeriodicAlarm(alarm, ticks + delay, 0, handler);
}

void port_time_frame(void)
{
    int i;

    ticks += TICKS_PER_FRAME;
    for (i = 0; i < ALARM_LIMIT; i++) {
        while (alarms[i].alarm && alarms[i].due <= ticks) {
            void *alarm = alarms[i].alarm;
            AlarmHandler handler = alarms[i].handler;
            if (alarms[i].period > 0) alarms[i].due += alarms[i].period;
            else alarms[i].alarm = NULL;
            handler(alarm, NULL);
        }
    }
}

void OSInit(void) {}
uint32_t OSGetPhysicalMemSize(void) { return GUEST_RAM_SIZE; }
uint32_t OSGetConsoleSimulatedMemSize(void) { return GUEST_RAM_SIZE; }

/* Events the console delivers by interrupt (an audio block finished, the sound processor is done).
 * They wait in a queue and run, in order and never nested, at the first moment the game has
 * interrupts enabled: when it enables them, or at a retrace. A handler runs with interrupts off, as
 * an interrupt handler does. While the sound thread mixes a list (sound.c), they wait for it to be done,
 * as on the console its interrupt comes long before the next one; the game's thread waits for that only
 * when many have piled up. */
#define EVENT_LIMIT 64
#define EVENTS_HELD 24
static void (*events[EVENT_LIMIT])(void);
static int event_count, delivering;

void port_post(void (*handler)(void))
{
    if (event_count == EVENT_LIMIT) port_fatal("too many pending events");
    events[event_count++] = handler;
}

/* An event that is due before those already waiting: the sound processor finishes a buffer long
 * before the next one has been played. */
void port_post_first(void (*handler)(void))
{
    int i;

    if (event_count == EVENT_LIMIT) port_fatal("too many pending events");
    for (i = event_count++; i > 0; i--) events[i] = events[i - 1];
    events[0] = handler;
}

void port_deliver(void)
{
    if (delivering || !interrupts) return;
    delivering = 1;
    while (event_count) {
        void (*handler)(void);
        int i;
        if (port_sound_busy && !port_sound_settle(event_count >= EVENTS_HELD)) break;
        handler = events[0];
        for (i = 1; i < event_count; i++) events[i - 1] = events[i];
        event_count--;
        interrupts = 0;
        handler();
        interrupts = 1;
    }
    delivering = 0;
}

/* For logs: 1 when the game's interrupts could be delivered now (enabled, none being delivered), 2 when they are
 * enabled but an interrupt is being delivered, 0 when the game has them disabled. */
int port_interrupts_state(void)
{
    return !interrupts ? 0 : delivering ? 2 : 1;
}

volatile int port_sound_ready; /* port_host.h */
int port_sound_on_thread(void); /* sound.c */

void port_sound_deliver(void)
{
    if (delivering || !interrupts || port_sound_on_thread()) return;
    port_sound_ready = 0;
    port_deliver();
}

int OSDisableInterrupts(void)
{
    int old = interrupts;
    interrupts = 0;
    return old;
}

int OSEnableInterrupts(void)
{
    int old = interrupts;
    interrupts = 1;
    port_deliver();
    return old;
}

int OSRestoreInterrupts(int level)
{
    int old = interrupts;
    interrupts = level;
    if (level) port_deliver();
    return old;
}

int64_t OSGetTime(void)
{
    ticks += 64;
    return ticks;
}

uint32_t OSGetTick(void)
{
    return (uint32_t)OSGetTime();
}

int OSGetResetButtonState(void) { return 0; }
uint32_t OSGetSoundMode(void) { return 1; } /* stereo */
void OSSetSoundMode(uint32_t mode) { (void)mode; }
uint16_t OSGetFontEncode(void) { return 0; } /* ANSI */
void *OSGetStackPointer(void) { return NULL; } /* nothing for the game's stack dump to walk */

/* The console's battery-backed settings (SRAM, 64 bytes: OSRtcPriv.h's OSSram, then OSSramEx at 0x14).
 * All zero: no clock bias, English. The memory card library reads the clock bias and the language for
 * a card's header, and keeps each slot's card ID in the second part (port/guest/card_io.c). */
static uint8_t sram[64];
void *__OSLockSram(void) { return sram; }
void *__OSLockSramEx(void) { return sram + 0x14; }
int __OSUnlockSram(int commit) { (void)commit; return 1; }
int __OSUnlockSramEx(int commit) { (void)commit; return 1; }

/* There are no threads: nothing sleeps on a queue (the card library's one wait is replaced), so there
 * is nothing to set up or to wake. Nor is there a reset to prepare for. */
void OSInitThreadQueue(void *queue) { (void)queue; }
void OSWakeupThread(void *queue) { (void)queue; }
void OSInitAlarm(void) {}
void OSRegisterResetFunction(void *info) { (void)info; }

void OSResetSystem(int reset, uint32_t code, int force_menu)
{
    port_log("OSResetSystem(%d, %u, %d): leaving", reset, code, force_menu);
    exit(0);
}

void OSFatal(uint32_t foreground, uint32_t background, const char *message)
{
    (void)foreground;
    (void)background;
    port_fatal("OSFatal: %s", message);
}

/* Cache control has nothing to do here, but data the game stores for the GPU may be a model it rewrote in
 * place (texture coordinates, morphs), whose kept meshes must be made again (ninja_native.c). */
void port_nm_dirty(const void *address, uint32_t size);
void DCFlushRange(void *address, uint32_t size) { port_nm_dirty(address, size); }
void DCInvalidateRange(void *address, uint32_t size) { port_nm_dirty(address, size); }
void DCStoreRange(void *address, uint32_t size) { port_nm_dirty(address, size); }
void DCStoreRangeNoSync(void *address, uint32_t size) { port_nm_dirty(address, size); }
void DCFlushRangeNoSync(void *address, uint32_t size) { port_nm_dirty(address, size); }
void PPCSync(void) {}

/* Runtime helper the original compiler calls for double -> unsigned int. */
uint32_t __cvt_fp2unsigned(double value)
{
    if (value < 0.0) return 0;
    if (!(value < 4294967296.0)) return 0xFFFFFFFFu; /* and not-a-number: the routine's second branch takes it */
    return (uint32_t)value;
}
