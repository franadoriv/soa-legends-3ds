#ifndef SOAL_HOST_AX_H
#define SOAL_HOST_AX_H

/* What the sound processor's program does for MusyX 2.0.0: one command list in, 160 mixed stereo
 * frames out. Host code (docs/port.md, "Sound"), written for this port from what MusyX's CPU side
 * writes and reads back (extern/musyx, hw_dspctrl.c and voice.h) and from the known behaviour of the
 * SDK's AX program, whose family this one belongs to; no code of another project is in it.
 *
 * Standalone and native-endian: console addresses are integers, and all console memory is reached
 * through `ram`. It implements the 2.0.0 parameter block, not the changed 2.0.1+ mixer flags.
 * docs/port.md lists what is verified and the deliberate approximations (the resampler is linear,
 * the initial time delay is bypassed, the Pro Logic 2 path is approximate); (the decomp's port tests) ax
 * holds its tests. */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { AX_SAMPLES = 160, AX_PB_SIZE = 0xbc, AX_SPB_SIZE = 0x36 };
enum { AX_WARN_POLYPHASE = 1, AX_WARN_ITD = 2, AX_WARN_DPL2 = 4 };
enum { AX_OK = 0, AX_ERROR_ARGUMENT = 1, AX_ERROR_RAM = 2,
       AX_ERROR_LIST = 3, AX_ERROR_VOICE = 4, AX_ERROR_ARAM = 5,
       AX_ERROR_LIMIT = 6, AX_ERROR_UNSUPPORTED = 7 };

typedef struct AxHost {
    void *user;
    /* Must return a stable, contiguous region for the WHOLE requested range,
     * or NULL. May map physical, cached and uncached aliases as appropriate.
     * The callback itself must not cast an unchecked address into a pointer. */
    uint8_t *(*ram)(void *user, uint32_t address, uint32_t size);
    const uint8_t *aram;
    uint32_t aram_size;
} AxHost;

typedef struct AxState {
    /* Planar signed integer accumulators: L,R,S, AL,AR,AS, BL,BR,BS.
     * Exposed for allocation/debugging, not as console-memory structures. */
    int32_t bus[9][AX_SAMPLES];
    uint32_t pb_address;
    uint32_t frames;
    uint32_t warnings;       /* Cleared at the beginning of each run. */
    uint32_t voices;         /* Number processed by the most recent run. */
    uint32_t commands;
    uint32_t error_address;
    int error_code;
    char message[192];       /* Empty on success. No callbacks needed. */
} AxState;

void ax_init(AxState *state);
/* One synchronous 5 ms / 32 kHz frame. first_size is a BYTE count, the low
 * half of the BABE mail, not the entire mail. Returns AX_OK or an error code.
 * On failure some earlier commands/PBs may already have written memory:
 * discard the frame, fix the input, and rebuild the next list. Not reentrant
 * for one state; independent states may run on independent threads. */
int ax_run(AxState *state, const AxHost *host,
           uint32_t list_address, uint32_t first_size);
/* A measuring aid: when ax_check is set, each millisecond of a voice is also made the earlier way and compared
 * (ax_checked of them, ax_differ different). */
extern int ax_check;
extern unsigned long ax_checked, ax_differ;

#ifdef __cplusplus
}
#endif
#endif
