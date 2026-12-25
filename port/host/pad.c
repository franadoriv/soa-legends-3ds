/* Controllers. Host code.
 *
 * Port 1 holds a standard controller: live, the keyboard and an XInput controller (live.c); in any
 * run, the buttons a script presses (SOAL_PAD, docs/port.md). The other ports are empty. */
#include <stdlib.h>
#include <string.h>

#include "port_host.h"
#include "port_cheats.h"
#include "port_first_person.h"

#define PAD_STATUS_SIZE 12
#define PAD_ERR_NO_CONTROLLER (-1)

int PADInit(void) { return 1; }
int PADReset(uint32_t mask) { (void)mask; return 1; }
int PADRecalibrate(uint32_t mask) { (void)mask; return 1; }
/* The rumble motor: 0 stops it, 1 runs it, 2 stops it hard. The game pulses it frame by frame. */
void PADControlMotor(int channel, uint32_t command)
{
    if (channel == 0) port_live_rumble(command == 1);
}

/* Scripted input: SOAL_PAD is a list of "first[-last][/period]:BUTTON[+BUTTON...]" separated by
 * commas, in retraces, for example "900-904:START,1200-1203:A". With a period the buttons are pressed
 * again and again from first to last: held for the first five retraces of every period
 * ("3000-9000/40:A" taps A every 40 retraces). Buttons: A B X Y Z L R START UP DOWN LEFT RIGHT (the
 * pad; L and R pull their triggers fully), STICK_UP STICK_DOWN STICK_LEFT STICK_RIGHT and C_UP C_DOWN C_LEFT
 * C_RIGHT (the C stick, as remote.py's press names it). Returns what is held at this retrace. */
static uint32_t scripted_buttons(void)
{
    static const struct { const char *name; uint32_t bit; } buttons[] = {
        {"LEFT", 0x0001}, {"RIGHT", 0x0002}, {"DOWN", 0x0004}, {"UP", 0x0008}, {"Z", 0x0010}, {"R", 0x0020},
        {"L", 0x0040}, {"A", 0x0100}, {"B", 0x0200}, {"X", 0x0400}, {"Y", 0x0800}, {"START", 0x1000},
        /* The main stick pushed fully one way; not button bits (see PADRead). */
        {"STICK_LEFT", 0x2000}, {"STICK_RIGHT", 0x4000}, {"STICK_DOWN", 0x8000}, {"STICK_UP", 0x0080},
        /* The C stick pushed fully one way. */
        {"C_LEFT", 0x10000}, {"C_RIGHT", 0x20000}, {"C_DOWN", 0x40000}, {"C_UP", 0x80000}};
    const char *at = port_setting("SOAL_PAD", "");
    uint32_t held = 0;

    while (*at) {
        char *end;
        unsigned long first = strtoul(at, &end, 10), last = first, period = 0;
        int now;
        if (*end == '-') last = strtoul(end + 1, &end, 10);
        if (*end == '/') period = strtoul(end + 1, &end, 10);
        if (*end != ':') break; /* malformed: ignore the rest */
        now = port_frame >= first && port_frame <= last && (period == 0 || (port_frame - first) % period < 5);
        at = end + 1;
        while (*at && *at != ',') {
            size_t length = strcspn(at, "+,"), i;
            for (i = 0; i < sizeof buttons / sizeof buttons[0]; i++) {
                if (now && strlen(buttons[i].name) == length && strncmp(buttons[i].name, at, length) == 0) {
                    held |= buttons[i].bit;
                }
            }
            at += length;
            if (*at == '+') at++;
        }
        if (*at == ',') at++;
    }
    return held;
}

/* PADStatus: u16 button; s8 stickX, stickY, substickX, substickY; u8 triggerL, triggerR, analogA,
 * analogB; s8 err. Returns the mask of controllers that support the motor. */
uint32_t PADRead(void *status)
{
    uint8_t *pads = status;
    int channel;

    uint32_t held = scripted_buttons();
    PortPad pad;

    port_live_pad(&pad); /* nothing held in a headless run */
    port_cheats_frame(); /* SOAL_GIFTS, a testing aid */
    memset(pads, 0, 4 * PAD_STATUS_SIZE);
    put_be16(pads, (held & 0x1F7F) | pad.buttons);
    pads[2] = (uint8_t)(held & 0x2000 ? -80 : held & 0x4000 ? 80 : pad.stick_x); /* stick X */
    pads[3] = (uint8_t)(held & 0x8000 ? -80 : held & 0x0080 ? 80 : pad.stick_y); /* stick Y, up is positive */
    pads[4] = (uint8_t)(held & 0x10000 ? -80 : held & 0x20000 ? 80 : pad.c_x);
    pads[5] = (uint8_t)(held & 0x40000 ? -80 : held & 0x80000 ? 80 : pad.c_y);
    port_look_set(held & 0x10000 ? -100 : held & 0x20000 ? 100 : pad.look_x ? pad.look_x : pad.c_x,
                  held & 0x40000 ? -100 : held & 0x80000 ? 100 : pad.look_y ? pad.look_y : pad.c_y);
    pads[6] = held & 0x0040 ? 255 : pad.trigger_left;
    pads[7] = held & 0x0020 ? 255 : pad.trigger_right;
    for (channel = 1; channel < 4; channel++) {
        pads[channel * PAD_STATUS_SIZE + 10] = (uint8_t)PAD_ERR_NO_CONTROLLER;
    }
    /* A standard controller has the motor. The game asks about rumble before a new game, and
     * rumbles at all, only if this says so (system/pad.c). */
    return 0x80000000u;
}

